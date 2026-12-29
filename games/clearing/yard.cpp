#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
#include "yard.hpp"
#include <algorithm>
#include <bit>
#include <fstream>
#include <stdexcept>

namespace clearing::inspection {
using spatial::Vec;
namespace {
void check(bool ok) {
    if(!ok) throw std::runtime_error("Invalid stove edit data");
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
Library::Library(const Assets &a):source(a) {
    auto &w=a.words;
    slots=w[4]*w[5]*w[6];
    directory=w[7]+256;
    fingerprint=checksum(w);
    packed.assign(w.begin(),w.begin()+directory+slots);
    for(unsigned k=0;k<slots;++k) if(auto b=base(k)) {
        full.insert(k);
        packed[directory+k]=unsigned(packed.size());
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
Blocks Library::expand(const Damage &d) const {
    Blocks result;
    for(auto &[k,m]:d) {
        auto b=base(k);
        auto &cells=result[b];
        for(unsigned i=0;i<4096;++i)
            if(!(m[i/32]&(1u<<(i%32)))) cells[i]=source.words[b+i];
    }
    return result;
}
std::set<unsigned> Library::affected(const Damage &d) const {
    std::set<unsigned> out;
    for(auto &[k,m]:d) {
        out.insert(k);
        for(int j=0;j<128;++j) for(unsigned bits=m[j];bits;bits&=bits-1) {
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
// Marked entries lead to a shared block offset followed by 4096 removal bits.
Words Library::overlay(const Damage &d,unsigned offset) const {
    Words out(packed.begin()+directory,packed.begin()+directory+slots);
    for(auto &[k,m]:d) {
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
                if(b && w[b+i]) d[k][i/32]|=1u<<(i%32);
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
            Vec q=p-Vec{c[0]+.5,c[1]+.5,c[2]+.5};
            double lo=t,hi=next;
            auto j=first+1;
            auto get=[&]{return double(std::bit_cast<float>(w[j++]));};
            for(unsigned a=0;a<w[first];++a) {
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
    Words out{0x01445259u,fingerprint,id,unsigned(d.size())};
    for(auto &[k,m]:d) {
        out.push_back(k);
        out.insert(out.end(),m.begin(),m.end());
    }
    out.push_back(checksum(out));
    return out;
}
Damage Library::decode(unsigned id,const Words &w) const {
    check(w.size()>=5 && w[0]==0x01445259u && w[1]==fingerprint && w[2]==id &&
          w[3]<=full.size() && w.size()==5+129*w[3]);
    Damage d;
    for(size_t j=4;j<w.size()-1;j+=129) {
        unsigned k=w[j];
        check(full.contains(k) && !d.contains(k));
        auto &mask=d[k];
        std::copy_n(w.begin()+j+1,128,mask.begin());
        check(mask!=Mask{});
        for(int i=0;i<4096;++i)
            if(mask[i/32]&(1u<<(i%32))) check(source.words[base(k)+i]!=0);
    }
    check(encode(id,d)==w);
    return d;
}
Damage Store::load(const Library &lib,unsigned id) {
    auto path=directory/(std::to_string(id)+".yard");
    if(!std::filesystem::exists(path)) {
        footprint.at(id)=0;
        return {};
    }
    std::ifstream f(path,std::ios::binary|std::ios::ate);
    auto bytes=std::streamoff(f.tellg());
    check(bytes>=20 && bytes%4==0 && size_t(bytes)<=4*(5+129*lib.full.size()));
    Words w(size_t(bytes)/4);
    check(bool(f.seekg(0).read(reinterpret_cast<char*>(w.data()),bytes)));
    reads+=bytes;
    auto d=lib.decode(id,w);
    footprint.at(id)=d.empty()?0:lib.slots+129*d.size();
    return d;
}
void Store::save(const Library &lib,unsigned id,const Damage &d,size_t capacityWords) {
    auto staged=footprint;
    staged.at(id)=d.empty()?0:lib.slots+129*d.size();
    for(size_t n:staged) {
        if(n>capacityWords) throw std::length_error("Save budget full - restore a stove first");
        capacityWords-=n;
    }
    auto w=lib.encode(id,d);
    std::filesystem::create_directories(directory);
    auto path=directory/(std::to_string(id)+".yard");
    auto temp=path;
    temp+=".tmp";
    std::ofstream out(temp,std::ios::binary|std::ios::trunc);
    out.write(reinterpret_cast<const char*>(w.data()),w.size()*4);
    out.close();
    if(!out) throw std::runtime_error("Cannot write stove edit");
#ifdef _WIN32
    if(!MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
        throw std::runtime_error("Cannot replace stove edit");
#else
    std::filesystem::rename(temp,path);
#endif
    footprint=staged;
    writes+=w.size()*4;
}

// Index values are absolute word addresses. A full grid vertex uses two
// words. Anything off-grid or with a non-axis normal escapes to six floats.
Stream::Stream(const preview::Indexed &mesh,unsigned offset) {
    std::vector<unsigned> addresses;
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
                if(axis<6 || std::abs(v.normal[a])!=1) grid=false;
                axis=2*a+int(v.normal[a]<0);
            }
        }
        if(grid && axis<6) {
            words.push_back(pos|(axis<<27));
            ++exact;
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
    Stream stream(m,start);
    common=reserve(unsigned(stream.words.size()));
    check(common.first==start);
    for(auto &[_,r]:shared) r.first+=start;
    writes.emplace(start,std::move(stream.words));
}
void Pages::update(const Library &lib,Path path,unsigned id,const Damage &damage) {
    if(damage.empty()) return evict(id);
    auto &c=copies[id];
    Damage delta;
    for(auto &[k,m]:damage) {
        Mask diff=m;
        if(auto it=c.damage.find(k);it!=c.damage.end())
            for(int i=0;i<128;++i) diff[i]^=it->second[i];
        if(diff!=Mask{}) delta[k]=diff;
    }
    for(auto &[k,m]:c.damage) if(!damage.contains(k)) delta[k]=m;
    if(delta.empty()) return;
    release(c.volume);
    c.volume=reserve(lib.slots+unsigned(damage.size())*129);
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
        Stream stream(m,0);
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
