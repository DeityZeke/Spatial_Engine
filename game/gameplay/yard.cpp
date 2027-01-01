#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
#include "yard.hpp"
#include "timber.hpp"
#include <algorithm>
#include <bit>
#include <fstream>
#include <stdexcept>

namespace clearing::inspection {
using spatial::Vec;
namespace {
void check(bool ok) {
    if(!ok) throw std::runtime_error("Invalid yard edit data");
}
unsigned checksum(const Words &w) {
    unsigned h=2166136261u;
    for(unsigned x:w) h=(h^x)*16777619u;
    return h;
}
bool removed(const Damage &d,unsigned k,int i) {
    auto it=d.find(k);
    return it!=d.end() && (it->second[i/32]&(1u<<(i%32)));
}
Vec corner(const Words &w) {
    return {double(int32_t(w[0])),double(int32_t(w[1])),double(int32_t(w[2]))};
}
}
Library::Library(const Assets &a,bool compact):source(a),compact(compact) {
    auto &w=a.words;
    slots=w[4]*w[5]*w[6];
    directory=w[7]+256;
    fingerprint=checksum(w);
    packed.assign(w.begin(),w.begin()+directory+slots);
    for(unsigned k=0;k<slots;++k) if(auto b=base(k)) {
        full.insert(k);
        packed[directory+k]=unsigned(packed.size());
        if(compact) {
            // Plain material indices occupy a nibble. Shaped cells and
            // larger indices escape to their original, exact source word.
            auto first=w.begin()+b;
            if(*first<16 && std::all_of(first,first+4096,[&](unsigned v){return v==*first;})) {
                packed[directory+k]=0x20000000|*first;
                continue;
            }
            unsigned start=unsigned(packed.size());
            packed.resize(start+704);
            unsigned count=0;
            for(unsigned group=0;group<128;++group) {
                packed[start+640+group/2]|=count<<(16*(group%2));
                for(unsigned j=0;j<32;++j) {
                    unsigned index=group*32+j,v=w[b+index];
                    if(v<16)packed[start+index/8]|=v<<(4*(index%8));
                    else {
                        packed[start+512+group]|=1u<<j;
                        packed.push_back(v);
                        ++count;
                    }
                }
            }
            if(704+count<(w[8]?4096u:2048u)) {
                packed[directory+k]=0x10000000|start;
                continue;
            }
            packed.resize(start);
        }
        if(w[8]) {
            packed.insert(packed.end(),w.begin()+b,w.begin()+b+4096);
            continue;
        }
        auto encode=[](unsigned x) {
            unsigned p=(x&31)|(((x>>12)&15)<<5)|((x>>20)<<9);
            check(p<65536 && x==((p&31)|((p>>5&15)<<12)|((p>>9)<<20)));
            return p;
        };
        for(unsigned i=0;i<4096;i+=2) packed.push_back(encode(w[b+i])|(encode(w[b+i+1])<<16));
    }
}
unsigned Library::packedCell(unsigned slot,unsigned i) const {
    check(slot<slots && i<4096);
    auto at=packed.at(directory+slot);
    if(!at)return 0;
    if(at>>29)return at&15;
    if(at>>28) {
        at&=0xfffffff;
        unsigned g=i/32,m=packed.at(at+512+g),bit=1u<<(i%32);
        if(!(m&bit))return packed.at(at+i/8)>>(4*(i%8))&15;
        unsigned before=packed.at(at+640+g/2)>>(16*(g%2))&65535;
        return packed.at(at+704+before+std::popcount(m&(bit-1)));
    }
    if(packed[8])return packed.at(at+i);
    unsigned v=packed.at(at+i/2)>>(16*(i%2))&65535;
    return (v&31)|((v>>5&15)<<12)|((v>>9)<<20);
}
namespace {
constexpr unsigned maxCutsPerCell=12;
using Clips=std::vector<Slope>;
void appendClips(Words &out,const Words &w,unsigned value,const Clips &clips) {
    unsigned at=planes(w,value),n=w[at];
    out.push_back(n+unsigned(clips.size()));
    out.insert(out.end(),w.begin()+at+1,w.begin()+at+1+n*4);
    for(auto &c:clips)for(float f:c)out.push_back(std::bit_cast<uint32_t>(f));
}
double volume(const Words &w,unsigned value,const Clips &clips) {
    if(clips.empty())return cellVolume(w,planes(w,value));
    Words shape;
    appendClips(shape,w,value,clips);
    return cellVolume(shape,0);
}
unsigned clippedCell(Words &out,unsigned offset,const Words &w,unsigned value,const Clips &clips) {
    size_t addr=offset+out.size();
    check(addr<(1u<<25) && (value&4095)<=31);
    appendClips(out,w,value,clips);
    return carved|(unsigned(addr)<<5)|(value&31);
}
} // namespace

Damage difference(const Damage &before,const Damage &after) {
    Damage delta;
    auto compare=[&](const Mask &a,const Mask &b,unsigned key) {
        for(auto &[i,c]:a.clips) {
            auto it=b.clips.find(i);
            if(it==b.clips.end() || it->second!=c)delta[key][i/32]|=1u<<(i%32);
        }
    };
    const Mask empty;
    for(auto &[k,m]:after) {
        auto it=before.find(k);
        const Mask &old=it==before.end()?empty:it->second;
        for(int i=0;i<128;++i)if(auto diff=m[i]^old[i])delta[k][i]=diff;
        compare(m,old,k);
        compare(old,m,k);
    }
    for(auto &[k,m]:before)if(!after.contains(k)) {
        delta[k].bits=m.bits;
        compare(m,empty,k);
    }
    return delta;
}

Damage Library::scoop(const Damage &old,Vec point,int radius,bool cove) const {
    check(radius>0 && radius<=20 && source.words[8]);
    const auto &w=source.words;
    double pitch=w[3];
    Vec p=point*pitch-corner(w);
    int r=radius+1,span=cove?radius:0;
    for(int a=0;a<3;++a)check(std::isfinite(p[a]) && p[a]>=-1 && p[a]<=16*w[a+4]+1);
    Damage result=old;
    for(int z=int(p.z)-r;z<=int(p.z)+r;++z)
    for(int y=int(p.y)-r-span;y<=int(p.y)+r+span;++y)
    for(int x=int(p.x)-r;x<=int(p.x)+r;++x) {
        if(unsigned(x)>=16*w[4] || unsigned(y)>=16*w[5] || unsigned(z)>=16*w[6])continue;
        Vec v=Vec{x+.5,y+.5,z+.5}-p;
        v.y-=std::clamp(v.y,-double(span),double(span));
        double distance=std::sqrt(dot(v,v));
        if(distance>=radius+.867)continue;
        unsigned k=x/16+w[4]*(y/16+w[5]*(z/16)),b=base(k);
        unsigned i=x%16+16*(y%16+16*(z%16));
        if(!b || !w[b+i] || removed(old,k,i))continue;
        // One supporting tangent per intersected cell. The retained side
        // lies outside the brush, even when the old surface was sloped.
        if(distance>radius-.867) {
            Vec n=v*(-1/distance);
            double h=distance-radius;
            double half=.5*(std::abs(n.x)+std::abs(n.y)+std::abs(n.z));
            if(h>=half-1e-6)continue;
            if(h> -half+1e-6) {
                Clips clips;
                if(auto it=old.find(k);it!=old.end() && it->second.clips.contains(i))
                    clips=it->second.clips.at(i);
                Slope cut{float(n.x),float(n.y),float(n.z),float(h)};
                if(std::find(clips.begin(),clips.end(),cut)!=clips.end())continue;
                double before=volume(w,w[b+i],clips);
                clips.push_back(cut);
                double left=volume(w,w[b+i],clips);
                if(left>=before-1e-9)continue;
                if(left>1e-9) {
                    if(clips.size()>maxCutsPerCell)throw std::length_error("Too many cuts in a cell");
                    result[k].clips[i]=std::move(clips);
                    continue;
                }
            }
        }
        auto &block=result[k];
        block[i/32]|=1u<<(i%32);
        block.clips.erase(i);
    }
    return result;
}

double Library::removedVolume(const Damage &d) const {
    auto &w=source.words;
    double cells=0;
    for(auto &[k,m]:d) {
        auto b=base(k);
        for(unsigned j=0;j<128;++j)for(unsigned bits=m[j];bits;bits&=bits-1) {
            auto v=w[b+j*32+std::countr_zero(bits)];
            cells+=cellVolume(w,planes(w,v));
        }
        for(auto &[i,c]:m.clips)cells+=volume(w,w[b+i],{})-volume(w,w[b+i],c);
    }
    double pitch=1./w[3];
    return cells*pitch*pitch*pitch;
}

Blocks Library::expand(const Damage &d) const {
    Blocks result;
    for(auto &[k,m]:d) {
        auto b=base(k);
        auto &cells=result[b];
        for(unsigned i=0;i<4096;++i)
            if(!(m[i/32]&(1u<<(i%32)))) cells[i]=source.words[b+i];
        for(auto &[i,c]:m.clips)cells[i]=clippedCell(result.planes,0,source.words,cells[i],c);
    }
    return result;
}
std::set<unsigned> Library::affected(const Damage &d) const {
    std::set<unsigned> out;
    for(auto &[k,m]:d) {
        out.insert(k);
        auto bitsHere=m.bits;
        for(auto &[i,c]:m.clips)bitsHere[i/32]|=1u<<(i%32);
        for(int j=0;j<128;++j) for(unsigned bits=bitsHere[j];bits;bits&=bits-1) {
            int i=32*j+std::countr_zero(bits);
            unsigned stride=1;
            for(int a=0;a<3;++a,i/=16) {
                unsigned n=source.words[4+a], c=k/stride%n;
                if(i%16==0 && c && base(k-stride)) out.insert(k-stride);
                if(i%16==15 && c+1<n && base(k+stride)) out.insert(k+stride);
                stride*=n;
            }
        }
    }
    return out;
}
// A private directory refers back to the shared palette and packed blocks.
// A partial edit owns a private cell block and its local plane records.
size_t Library::overlaySize(const Damage &d) const {
    if(d.empty())return 0;
    size_t n=slots;
    auto &w=source.words;
    for(auto &[k,m]:d) {
        n+=m.clips.empty()?129:4096;
        for(auto &[i,c]:m.clips)n+=1+4*(w[planes(w,w[base(k)+i])]+c.size());
    }
    return n;
}
Words Library::overlay(const Damage &d,unsigned offset) const {
    // Staged uploads can outlive a single edit. Size the full private
    // image once, before appending blocks and their variable plane lists.
    Words out;
    out.reserve(overlaySize(d));
    out.insert(out.end(),packed.begin()+directory,packed.begin()+directory+slots);
    for(auto &[k,m]:d) {
        if(!m.clips.empty()) {
            unsigned start=unsigned(out.size()),b=base(k);
            out[k]=carved|(offset+start);
            out.resize(start+4096);
            for(unsigned i=0;i<4096;++i)if(!(m[i/32]&(1u<<(i%32))))out[start+i]=source.words[b+i];
            for(auto &[i,c]:m.clips)out[start+i]=clippedCell(out,offset,source.words,source.words[b+i],c);
            continue;
        }
        out[k]=0x80000000u|(offset+unsigned(out.size()));
        out.push_back(packed[directory+k]);
        out.insert(out.end(),m.begin(),m.end());
    }
    return out;
}
Damage Library::cut(const Damage &old,Vec point,int radius) const {
    check(radius>0 && radius<=20);
    auto d=old;
    auto &w=source.words;
    auto p=point*128-corner(w);
    for(int z=int(p.z)-radius;z<=int(p.z)+radius;++z)
        for(int y=int(p.y)-radius;y<=int(p.y)+radius;++y)
            for(int x=int(p.x)-radius;x<=int(p.x)+radius;++x) {
                if(unsigned(x)>=16*w[4] || unsigned(y)>=16*w[5] || unsigned(z)>=16*w[6]) continue;
                Vec v=Vec{x+.5,y+.5,z+.5}-p;
                if(dot(v,v)>radius*radius) continue;
                unsigned k=x/16+w[4]*(y/16+w[5]*(z/16)), b=base(k);
                int i=x%16+16*(y%16+16*(z%16));
                if(b && w[b+i]) {
                    auto &m=d[k];
                    m[i/32]|=1u<<(i%32);
                    m.clips.erase(i);
                }
            }
    return d;
}
// Ray distance in metres. Clip the cell interval against the same oriented
// shape planes as the viewer so that a cut can pass through a missing corner.
std::optional<Vec> Library::pick(const Damage &d,Vec eye,Vec dir,double &limit) const {
    auto &w=source.words;
    Vec p=eye*128-corner(w), v=dir*128;
    double t=0,stop=limit;
    for(int a=0;a<3;++a) {
        double hi=16*w[4+a];
        if(std::abs(v[a])<1e-10) {
            if(p[a]<0 || p[a]>=hi) return {};
            continue;
        }
        double x=-p[a]/v[a],y=(hi-p[a])/v[a];
        t=std::max(t,std::min(x,y));
        stop=std::min(stop,std::max(x,y));
    }
    while(t<stop) {
        int c[3];
        double next=stop;
        for(int a=0;a<3;++a) {
            c[a]=int(std::floor(p[a]+v[a]*(t+1e-10)));
            if(unsigned(c[a])>=16*w[4+a]) return {};
            if(std::abs(v[a])>1e-10)
                next=std::min(next,(c[a]+int(v[a]>0)-p[a])/v[a]);
        }
        unsigned k=c[0]/16+w[4]*(c[1]/16+w[5]*(c[2]/16)), b=base(k);
        int i=c[0]%16+16*(c[1]%16+16*(c[2]%16));
        if(b && w[b+i] && !removed(d,k,i)) {
            unsigned value=w[b+i], first=planes(w,value);
            Words local;
            if(auto it=d.find(k);it!=d.end() && it->second.clips.contains(i)) {
                appendClips(local,w,value,it->second.clips.at(i));
                first=0;
            }
            auto &bounds=local.empty()?w:local;
            Vec q=p-Vec{c[0]+.5,c[1]+.5,c[2]+.5};
            double lo=t,hi=next;
            auto j=first+1;
            auto get=[&]{return double(std::bit_cast<float>(bounds[j++]));};
            for(unsigned a=0;a<bounds[first];++a) {
                Vec n{get(),get(),get()};
                double gap=get()-dot(q,n), rate=dot(v,n);
                if(std::abs(rate)<1e-10) { if(gap<0) hi=lo; }
                else if(rate>0) hi=std::min(hi,gap/rate);
                else lo=std::max(lo,gap/rate);
                if(hi<=lo) break;
            }
            if(lo<hi) {
                limit=lo;
                return eye+dir*lo;
            }
        }
        if(next<=t) break;
        t=next;
    }
    return {};
}

Words Library::encode(unsigned id,const Damage &d) const {
    bool shaped=std::any_of(d.begin(),d.end(),[](auto &entry){return !entry.second.clips.empty();});
    Words out{shaped?0x02445259u:0x01445259u,fingerprint,id,unsigned(d.size())};
    for(auto &[k,m]:d) {
        out.push_back(k);
        out.insert(out.end(),m.begin(),m.end());
        if(shaped) {
            out.push_back(unsigned(m.clips.size()));
            for(auto &[i,c]:m.clips) {
                out.push_back(i|(unsigned(c.size())<<12));
                for(auto &s:c)for(float v:s)out.push_back(std::bit_cast<unsigned>(v));
            }
        }
    }
    out.push_back(checksum(out));
    return out;
}
Damage Library::decode(unsigned id,const Words &w) const {
    check(w.size()>=5 && w[1]==fingerprint && w[2]==id && w[3]<=full.size());
    const bool shaped=w[0]==0x02445259u;
    check(shaped?source.words[8]!=0:w[0]==0x01445259u && w.size()==5+129*w[3]);
    Damage d;
    size_t j=4;
    for(unsigned part=0;part<w[3];++part) {
        check(j+129<w.size());
        unsigned k=w[j++];
        check(full.contains(k) && !d.contains(k));
        auto &mask=d[k];
        std::copy_n(w.begin()+j,128,mask.begin());
        j+=128;
        if(shaped) {
            check(j<w.size()-1);
            auto count=w[j++];
            check(count<=4096);
            for(unsigned r=0;r<count;++r) {
                check(j<w.size()-1);
                unsigned key=w[j++],i=key&4095,n=key>>12;
                auto value=source.words[base(k)+i];
                check(n && n<=maxCutsPerCell && j+4*n<w.size() && !mask.clips.contains(i));
                check(value && (value&4095)<=31 && !(mask[i/32]&(1u<<(i%32))));
                auto &c=mask.clips[i];
                for(unsigned a=0;a<n;++a) {
                    Slope plane;
                    for(float &v:plane)v=std::bit_cast<float>(w[j++]);
                    check(validSlope(plane) && std::find(c.begin(),c.end(),plane)==c.end());
                    c.push_back(plane);
                }
                auto left=volume(source.words,value,c);
                check(left>1e-9 && left<volume(source.words,value,{})-1e-9);
            }
        }
        check(mask!=Mask{});
        for(int i=0;i<4096;++i)
            if(mask[i/32]&(1u<<(i%32))) check(source.words[base(k)+i]!=0);
    }
    check(j==w.size()-1 && encode(id,d)==w);
    return d;
}
namespace {
// Version 3 binds a single timber definition and one measured packet to
// the previous geometry record. Its colour variations have no mass effect.
constexpr unsigned timberRecord=0x03445259u;
constexpr spatial::Revision lastRevision=UINT64_MAX>>8;
constexpr double packetVolume=Timber::pieceKg/Timber::density;
spatial::Inventory inventory(double m3) {
    double kg=m3*Timber::density,capacity=kg*Timber::specificHeat;
    return {m3,kg,capacity,capacity*Timber::initialC};
}
spatial::SolidOwner makePacket(spatial::DomainId key) {
    // A formed portion of the stock in a local frame. A box is appropriate
    // for the packed wood, never as an estimate of the shape of the cut.
    spatial::ThermalMaterial m{{{},{Timber::length,Timber::width,Timber::width/4}},
                                Timber::density,Timber::specificHeat,.13,Timber::initialC};
    auto packet=std::make_shared<const spatial::MaterialAssembly>(spatial::SolidGeometry::boxes,
        key,spatial::Rigid{},std::vector{m},0.);
    auto q=packet->solid().inventory();
    check(q.volume==packetVolume && q.mass==Timber::pieceKg && q.energy==inventory(packetVolume).energy);
    return packet;
}
void checkCarve(const Damage &old,const Damage &next) {
    // Reject moving a hole or returning only a portion while carving.
    // Keeping every earlier plane guarantees no regrowth within a cell.
    for(auto &[k,a]:old) {
        check(next.contains(k));
        auto &b=next.at(k);
        for(unsigned i=0;i<a.bits.size();++i)check(!(a[i]&~b[i]));
        for(auto &[i,clips]:a.clips) {
            if(b[i/32]&(1u<<(i%32)))continue;
            check(b.clips.contains(i));
            auto &v=b.clips.at(i);
            check(v.size()>=clips.size() && std::equal(clips.begin(),clips.end(),v.begin()));
        }
    }
}
} // namespace
void Store::trackTimber(const Library &lib) {
    check(balances.empty() && lib.source.words[10]);
    auto &w=lib.source.words;
    double cells=0;
    for(unsigned k:lib.full) {
        auto base=lib.base(k);
        for(unsigned i=0;i<4096;++i)if(auto v=w[base+i]) {
            check(materialIndex(v)>=1 && materialIndex(v)<=8);
            cells+=v<16?1.:cellVolume(w,planes(w,v));
        }
    }
    double pitch=1./w[3];
    whole=cells*pitch*pitch*pitch;
    timberSource=lib.fingerprint;
    balances.resize(footprint.size());
    for(auto &entry:balances)entry.stock.retained=inventory(whole);
}
Store::Receipt Store::receipt(const Library &lib,unsigned id,const Damage &d,spatial::Revision rev,
                              spatial::DomainId packet,unsigned geometry) const {
    check(lib.fingerprint==timberSource && rev<=lastRevision);
    double removed=lib.removedVolume(d);
    check(removed>=0 && removed<=whole && (d.empty() || rev));
    TimberBalance stock{rev,inventory(whole-removed),inventory(removed),{}};
    if(packet) {
        check((packet&255)==id+1 && (packet>>8)>0 && (packet>>8)<=rev);
        if(removed<packetVolume)throw std::runtime_error("Need 375 g of shavings to pack");
        auto &prior=balances.at(id).stock.packet;
        stock.packet=prior && prior->highWater()==packet?prior:makePacket(packet);
        stock.pooled=inventory(removed-packetVolume);
    }
    return {std::move(stock),geometry,true};
}
Damage Store::load(const Library &lib,unsigned id) {
    auto path=directory/(std::to_string(id)+".yard");
    if(memory?!memory->contains(id):!std::filesystem::exists(path)) {
        if(!balances.empty()) {
            auto &entry=balances.at(id);
            check(!entry.stock.revision);
            entry=receipt(lib,id,{},0,0,lib.encode(id,{}).back());
        }
        footprint.at(id)=0;
        return {};
    }
    Words w;
    if(memory)w=memory->at(id);
    else {
        std::ifstream f(path,std::ios::binary|std::ios::ate);
        auto bytes=std::streamoff(f.tellg());
        size_t limit=lib.source.words[8]?yardWords(true):5+129*lib.full.size();
        check(bytes>=20 && bytes%4==0 && size_t(bytes)<=4*limit);
        w.resize(size_t(bytes)/4);
        check(bool(f.seekg(0).read(reinterpret_cast<char*>(w.data()),bytes)));
    }
    reads+=w.size()*4;
    if(!balances.empty()) {
        auto &entry=balances.at(id);
        auto owned=w.front()==timberRecord;
        uint64_t revision=0,packet=0;
        double saved=0;
        if(owned) {
            check(w.size()>=13);
            unsigned sum=w.back();
            w.pop_back();
            check(checksum(w)==sum);
            auto wide=[&](unsigned i){return w[i]|(uint64_t(w[i+1])<<32);};
            revision=wide(1);
            packet=wide(3);
            saved=std::bit_cast<double>(wide(5));
            check(revision && std::isfinite(saved));
            w.erase(w.begin(),w.begin()+7);
        }
        auto d=lib.decode(id,w);
        // Prior saves held only the geometric receipt. Attribute its
        // missing support once to this placement on import.
        if(!owned && !d.empty())revision=1;
        auto next=receipt(lib,id,d,revision,packet,w.back());
        check(!owned || saved==next.stock.pooled.volume);
        check(!entry.loaded || (entry.stock.revision==revision && entry.geometry==w.back() &&
              bool(entry.stock.packet)==bool(packet) && (!packet || entry.stock.packet->highWater()==packet)));
        footprint.at(id)=lib.overlaySize(d);
        entry=std::move(next);
        return d;
    }
    auto d=lib.decode(id,w);
    footprint.at(id)=lib.overlaySize(d);
    return d;
}
void Store::save(const Library &lib,unsigned id,const Damage &d,size_t capacityWords) {
    check(balances.empty());
    replace(lib,id,d,capacityWords,lib.encode(id,d));
}
void Store::transfer(const Library &lib,unsigned id,spatial::Revision expected,WoodEdit op,
                     const Damage &before,const Damage &after,size_t capacityWords) {
    auto &entry=balances.at(id);
    auto &prior=entry.stock;
    check(entry.loaded && expected==prior.revision && expected<lastRevision &&
          lib.fingerprint==timberSource && entry.geometry==lib.encode(id,before).back());
    auto rev=expected+1;
    spatial::DomainId packet=prior.packet?prior.packet->highWater():0;
    if(op==WoodEdit::togglePacket) {
        check(before==after);
        packet=packet?0:(rev<<8)|(id+1);
    } else if(op==WoodEdit::returnAll) {
        check(after.empty());
        if(packet)throw std::runtime_error("Unpack this tree's wood with Y before returning it");
        if(before.empty())return;
    } else {
        check(op==WoodEdit::carve);
        if(before==after)return;
        checkCarve(before,after);
    }
    auto geometry=lib.encode(id,after);
    check(lib.decode(id,geometry)==after);
    auto next=receipt(lib,id,after,rev,packet,geometry.back());
    if(op==WoodEdit::carve)check(next.stock.pooled.volume>prior.pooled.volume);
    Words w{timberRecord};
    auto put=[&](uint64_t u){w.push_back(unsigned(u));w.push_back(unsigned(u>>32));};
    put(rev);
    put(packet);
    put(std::bit_cast<uint64_t>(next.stock.pooled.volume));
    w.insert(w.end(),geometry.begin(),geometry.end());
    w.push_back(checksum(w));
    replace(lib,id,after,capacityWords,w);
    entry=std::move(next);
}
void Store::replace(const Library &lib,unsigned id,const Damage &d,size_t capacityWords,const Words &w) {
    auto staged=footprint;
    staged.at(id)=lib.overlaySize(d);
    for(size_t n:staged) {
        if(n>capacityWords) throw std::length_error("Save budget full - restore an object first");
        capacityWords-=n;
    }
    if(lib.source.words[8])check(w.size()<=yardWords(true));
    if(memory) {
        memory->insert_or_assign(id,w);
        footprint=staged;
        writes+=w.size()*4;
        return;
    }
    std::filesystem::create_directories(directory);
    auto path=directory/(std::to_string(id)+".yard");
    auto temp=path;
    temp+=".tmp";
    std::ofstream out(temp,std::ios::binary|std::ios::trunc);
    out.write(reinterpret_cast<const char*>(w.data()),w.size()*4);
    out.close();
    if(!out) throw std::runtime_error("Cannot write yard edit");
#ifdef _WIN32
    if(!MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
        throw std::runtime_error("Cannot replace yard edit");
#else
    std::filesystem::rename(temp,path);
#endif
    footprint=staged;
    writes+=w.size()*4;
}

// Index values are absolute word addresses. A full grid vertex uses two
// words. Other positions stay full precision with optional shared face data.
Stream::Stream(const preview::Indexed &mesh,unsigned offset,bool compact) {
    std::vector<unsigned> addresses;
    unsigned lastFace=0;
    words.resize(mesh.indices.size());
    for(auto &v:mesh.vertices) {
        addresses.push_back(offset+unsigned(words.size()));
        unsigned pos=0,axis=6;
        bool grid=true;
        for(int a=0;a<3;++a) {
            float scaled=v.point[a]*128;
            if(scaled< -256 || scaled>255 || scaled!=std::floor(scaled)) grid=false;
            else pos|=unsigned(int(scaled)+256)<<(9*a);
            if(v.normal[a]!=0) {
                if(axis!=6 || std::abs(v.normal[a])!=1) { grid=false;axis=7; }
                else axis=2*a+int(v.normal[a]<0);
            }
        }
        if(grid && axis<6) {
            words.push_back(pos|(axis<<27));
            ++exact;
        } else if(compact) {
            // Keep every float position. Axis faces fit their normal and
            // colour in the tag. Other vertices refer back to the latest
            // matching normal+colour, relative to the vertex for relocation.
            unsigned tag;
            if(axis<6 && v.color<(1u<<25))tag=0xc0000000u|(axis<<25)|v.color;
            else {
                unsigned face[]={std::bit_cast<unsigned>(v.normal[0]),std::bit_cast<unsigned>(v.normal[1]),
                                 std::bit_cast<unsigned>(v.normal[2]),v.color};
                if(!lastFace || !std::equal(face,face+4,words.begin()+lastFace)) {
                    lastFace=unsigned(words.size());
                    words.insert(words.end(),face,face+4);
                    addresses.back()+=4;
                }
                tag=0xa0000000u|unsigned(words.size()-lastFace);
            }
            words.push_back(tag);
            for(float x:v.point)words.push_back(std::bit_cast<unsigned>(x));
            ++floating;
            continue;
        } else {
            words.push_back(0x80000000u);
            for(float x:v.point) words.push_back(std::bit_cast<unsigned>(x));
            for(float x:v.normal) words.push_back(std::bit_cast<unsigned>(x));
            ++floating;
        }
        words.push_back(v.color);
    }
    for(size_t i=0;i<mesh.indices.size();++i) words[i]=addresses.at(mesh.indices[i]);
}
size_t Pages::live() const {
    size_t n=0;
    for(auto [_,size]:allocated) n+=size;
    return n*4;
}
Segment Pages::reserve(unsigned n) {
    if(!n) return {};
    unsigned at=start;
    for(auto [base,size]:allocated) {
        if(base-at>=n) break;
        at=base+size;
    }
    if(at>limit || n>limit-at) throw std::length_error("Yard full - try Native or restore an edit");
    allocated[at]=n;
    return {at,n};
}
void Pages::release(Segment s) {
    if(!s.count) return;
    check(allocated.at(s.first)==s.count);
    allocated.erase(s.first);
    writes.erase(s.first);
}
void Pages::evict(unsigned id) {
    if(!copies.contains(id)) return;
    auto &c=copies.at(id);
    release(c.volume);
    for(auto &[_,p]:c.patches) release(p.storage);
    copies.erase(id);
}
void Pages::mesh(const Library &lib,Path path) {
    shared.clear();
    if(!rasterized(path)) return;
    auto m=stoveSurface(lib.source,path,{},lib.full,shared);
    Stream stream(m,start,lib.compact);
    common=reserve(unsigned(stream.words.size()));
    check(common.first==start);
    for(auto &[_,r]:shared) r.first+=start;
    writes.emplace(start,std::move(stream.words));
}
void Pages::update(const Library &lib,Path path,unsigned id,const Damage &damage) {
    if(damage.empty()) return evict(id);
    auto &c=copies[id];
    Damage delta=difference(c.damage,damage);
    if(delta.empty()) return;
    release(c.volume);
    c.volume=reserve(unsigned(lib.overlaySize(damage)));
    writes[c.volume.first]=lib.overlay(damage,c.volume.first);
    c.damage=damage;
    if(!rasterized(path)) return;
    auto dirty=lib.affected(delta);
    for(auto k:dirty) {
        release(c.patches[k].storage);
        c.patches.erase(k);
    }
    auto required=lib.affected(damage);
    auto scratch=lib.expand(damage);
    for(auto k:dirty) if(required.contains(k)) {
        Ranges ranges;
        auto m=stoveSurface(lib.source,path,scratch,{k},ranges);
        Stream stream(m,0,lib.compact);
        auto s=reserve(unsigned(stream.words.size()));
        c.patches[k]={s,{s.first,unsigned(m.indices.size())}};
        if(!s.count) continue;
        for(size_t i=0;i<m.indices.size();++i) stream.words[i]+=s.first;
        writes[s.first]=std::move(stream.words);
    }
}
// Coalesce consecutive shared runs. A fully removed block still suppresses
// the source indices even though the replacement has no draw of its own.
void Pages::draw(unsigned id,unsigned placement,std::vector<preview::IndexRange> &out) const {
    if(shared.empty()) return;
    auto add=[&](unsigned first,unsigned count){
        if(count) out.push_back({first,count,placement});
    };
    unsigned first=common.first;
    if(auto it=copies.find(id);it!=copies.end()) {
        for(auto &[k,p]:it->second.patches) {
            auto r=shared.at(k);
            add(first,r.first-first);
            add(p.draw.first,p.draw.count);
            first=r.first+r.count;
        }
    }
    auto last=shared.rbegin()->second;
    add(first,last.first+last.count-first);
}
} // namespace clearing::inspection
