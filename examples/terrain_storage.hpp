#pragma once
// R-C1. Fully known, aligned 8^3 windows only. Zero denotes air.
#include "geology.hpp"
#include <bit>

namespace terrain_trial {
using namespace spatial;
using records::valid;
using Id=std::uint16_t;
using Cells=std::array<Id,512>;
using Mask=std::array<std::uint64_t,8>;
inline size_t occupied(const Mask &m) {
    size_t n=0;
    for(auto bits:m) n+=std::popcount(bits);
    return n;
}
inline Mask intersect(Mask a,const Mask &b) {
    for(int z=0;z<8;++z) a[z]&=b[z];
    return a;
}
// Neighbour fill restricted to this window. No inference about paths
// continuing through another page or an unavailable interval.
inline Mask connected(const Mask &support,int seed) {
    Mask seen{};
    seen[seed/64]=(1ull<<(seed%64))&support[seed/64];
    for(;;) {
        auto next=seen;
        for(int z=0;z<8;++z) {
            auto b=seen[z];
            auto adjacent=((b>>1)&0x7f7f7f7f7f7f7f7full)|((b<<1)&0xfefefefefefefefeull)|
                          (b>>8)|(b<<8);
            if(z) adjacent|=seen[z-1];
            if(z<7) adjacent|=seen[z+1];
            next[z]|=support[z]&adjacent;
        }
        if(next==seen) return seen;
        seen=next;
    }
}
// First occupied offset on each +x row. A miss contributes eight.
inline size_t rowHits(const Mask &m) {
    size_t sum=0;
    for(auto z:m) for(int i=0;i<8;++i)
        sum+=std::countr_zero(std::uint8_t(z>>(8*i)));
    return sum;
}
inline size_t rowHits(const auto &page) {
    size_t sum=0;
    for(int row=0;row<512;row+=8) {
        int x=0;
        while(x<8 && !page.at(row+x)) ++x;
        sum+=x;
    }
    return sum;
}
inline Cells window(const Geology &g,int x,int y,int z) {
    std::array<Rock,512> raw;
    g.fill(x,y,z,8,8,8,raw);
    Cells c;
    for(int i=0;i<512;++i) {
        valid(raw[i]!=Rock::unknown);
        c[i]=Id(raw[i]);
    }
    return c;
}
inline Mask occupancy(const auto &page) {
    Mask mask{};
    for(int i=0;i<512;++i) mask[i/64]|=std::uint64_t(page.at(i)!=0)<<(i%64);
    return mask;
}
inline Cells unpack(const auto &page) {
    Cells raw;
    for(int i=0;i<512;++i) raw[i]=page.at(i);
    return raw;
}

// Native narrow control. Bitwise nonzero and carve in 16-cell words.
struct Nibbles {
    std::array<std::uint64_t,32> data{};
    explicit Nibbles(const Cells &c) {
        for(int i=0;i<512;++i) set(i,c[i]);
    }
    Id at(int i) const {return (data[i/16]>>(4*(i%16)))&15;}
    void set(int i,Id id) {
        valid(id<16);
        auto &v=data[i/16];
        auto shift=4*(i%16);
        v=(v&~(15ull<<shift))|(std::uint64_t(id)<<shift);
    }
    static std::uint64_t spread(unsigned bits) {
        std::uint64_t x=bits&65535;
        x=(x|(x<<24))&0x000000ff000000ffull;
        x=(x|(x<<12))&0x000f000f000f000full;
        x=(x|(x<<6)) &0x0303030303030303ull;
        return (x|(x<<3))&0x1111111111111111ull;
    }
    size_t overlap(const Mask &m) const {
        size_t count=0;
        for(int i=0;i<32;++i) {
            auto v=data[i]|(data[i]>>2);
            count+=std::popcount((v|(v>>1))&spread(unsigned(m[i/4]>>(16*(i%4)))));
        }
        return count;
    }
    void carve(const Mask &m) {
        for(int i=0;i<32;++i) data[i]&=~(15*spread(unsigned(m[i/4]>>(16*(i%4)))));
    }
};
// Control for the incremental benefit of retaining occupancy independently
// of how the host indexes materials in a bounded display window.
struct Masked {
    Nibbles values;
    Mask bits;
    explicit Masked(const Cells &raw):values(raw),bits(occupancy(raw)) {}
    Id at(int i) const {return values.at(i);}
    const Mask &mask() const {return bits;}
    size_t overlap(const Mask &m) const {return occupied(intersect(bits,m));}
    void set(int i,Id id) {
        values.set(i,id);
        auto b=1ull<<(i%64);
        auto &word=bits[i/64];
        word=id?word|b:word&~b;
    }
    void carve(const Mask &m) {
        values.carve(m);
        for(int z=0;z<8;++z) bits[z]&=~m[z];
    }
};
template<class T> struct Dense {
    std::array<T,512> data{};
    explicit Dense(const Cells &c) {
        for(int i=0;i<512;++i) set(i,c[i]);
    }
    Id at(int i) const {return data[i];}
    void set(int i,Id id) {valid(id<=std::numeric_limits<T>::max());data[i]=T(id);}
    size_t overlap(const Mask &m) const {
        size_t n=0;
        for(int i=0;i<512;++i) n+=(data[i]!=0)&(m[i/64]>>(i%64));
        return n;
    }
    void carve(const Mask &m) {
        for(int i=0;i<512;++i) if(m[i/64]>>(i%64)&1) data[i]=0;
    }
};

// Compact only while the material range warrants it. No per-cell store
// survives a transition back to a constant. Counts support in-class edits.
class Mixed {
    struct Kind {Id id,count;};
    std::vector<Kind> palette;
    std::vector<Mask> planes;
    std::vector<Id> direct;
    size_t code(int i) const {
        size_t c=0;
        for(size_t p=1;p<planes.size();++p)
            c|=((planes[p][i/64]>>(i%64))&1)<<(p-1);
        return c;
    }
    size_t lookup(Id id) const {
        size_t k=0;
        while(k<palette.size() && palette[k].id!=id) ++k;
        return k;
    }
    void write(int i,bool present,size_t c) {
        auto bit=1ull<<(i%64);
        for(size_t p=0;p<planes.size();++p) {
            auto &word=planes[p][i/64];
            bool value=p?(c>>(p-1))&1:present;
            word=value?word|bit:word&~bit;
        }
    }
public:
    explicit Mixed(const Cells &raw) {
        if(std::all_of(raw.begin(),raw.end(),[&](Id r){return r==raw.front();})) {
            palette.push_back({raw.front(),512});
            return;
        }
        std::array<std::uint8_t,512> codes{};
        for(int i=0;i<512;++i) if(raw[i]) {
            size_t k=lookup(raw[i]);
            if(k==16) {
                std::vector<Kind>{}.swap(palette);
                direct.assign(raw.begin(),raw.end());
                return;
            }
            if(k==palette.size()) palette.push_back({raw[i],0});
            ++palette[k].count;
            codes[i]=std::uint8_t(k);
        }
        planes.resize(1+std::bit_width(palette.size()-1));
        for(int i=0;i<512;++i) if(raw[i]) write(i,true,codes[i]);
    }
    Id at(int i) const {
        if(!direct.empty()) return direct[i];
        if(planes.empty()) return palette.front().id;
        return (planes[0][i/64]>>(i%64))&1?palette[code(i)].id:0;
    }
    Mask mask() const {
        if(!planes.empty()) return planes[0];
        if(!direct.empty()) return occupancy(*this);
        Mask m;
        m.fill(palette.front().id?~0ull:0);
        return m;
    }
    size_t overlap(const Mask &m) const {return occupied(intersect(mask(),m));}
    void set(int i,Id id) {
        auto old=at(i);
        if(old==id) return;
        auto from=lookup(old),to=lookup(id);
        if(!planes.empty() && (!old || palette[from].count>1) &&
           (!id || (to<palette.size() && palette[to].count<511))) {
            if(old) --palette[from].count;
            if(id) ++palette[to].count;
            write(i,id!=0,id?to:0);
        } else {
            auto raw=unpack(*this);
            raw[i]=id;
            *this=Mixed(raw);
        }
    }
    void carve(const Mask &cut) {
        if(planes.empty()) {
            if(!direct.empty()) {
                auto raw=unpack(*this);
                for(int i=0;i<512;++i) if(cut[i/64]>>(i%64)&1) raw[i]=0;
                *this=Mixed(raw);
                return;
            }
            if(!palette.front().id) return;
            planes.push_back(mask());
        }
        for(int z=0;z<8;++z) {
            for(auto bits=planes[0][z]&cut[z];bits;bits&=bits-1)
                --palette[code(64*z+std::countr_zero(bits))].count;
            for(auto &plane:planes) plane[z]&=~cut[z];
        }
        if(std::any_of(palette.begin(),palette.end(),[](Kind k){return !k.count || k.count==512;}))
            *this=Mixed(unpack(*this));
    }
    size_t buffers() const {return !!palette.capacity()+!!planes.capacity()+!!direct.capacity();}
    size_t bytes() const {
        return sizeof(*this)+palette.capacity()*sizeof(Kind)+planes.capacity()*sizeof(Mask)+
               direct.capacity()*sizeof(Id);
    }
    size_t layers() const {return planes.size();}
    size_t kinds() const {return palette.size();}
    // Canonical restart image. Rebuild counters and storage class on load.
    save::Bytes save() const {
        records::Writer w;
        w.put(unsigned(palette.size()));
        w.put(unsigned(planes.size()));
        for(auto k:palette) w.put(k.id);
        for(auto &m:planes) for(auto v:m) w.wide(v);
        for(size_t i=0;i<direct.size();i+=2) w.put(direct[i]|(unsigned(direct[i+1])<<16));
        records::seal(w);
        return std::move(w.data);
    }
    static Mixed load(records::View bytes) {
        auto reader=records::openChecked(bytes);
        unsigned n=reader.get(),layers=reader.get();
        valid(n<=16 && layers<=5 && (n || !layers));
        Cells raw{};
        if(!n) {
            for(size_t i=0;i<raw.size();i+=2) {
                auto pair=reader.get();
                raw[i]=Id(pair);raw[i+1]=Id(pair>>16);
            }
        } else {
            std::array<Id,16> ids{};
            for(unsigned i=0;i<n;++i) {
                auto id=reader.get();
                valid(id<=65535 && (id || !layers));
                ids[i]=Id(id);
            }
            std::array<Mask,5> bits;
            for(unsigned i=0;i<layers;++i) for(auto &v:bits[i]) v=reader.wide();
            for(unsigned p=1;p<layers;++p) for(int z=0;z<8;++z)
                valid(!(bits[p][z]&~bits[0][z]));
            for(int i=0;i<512;++i) if(!layers || (bits[0][i/64]>>(i%64)&1)) {
                unsigned k=0;
                for(unsigned p=1;p<layers;++p) k|=unsigned((bits[p][i/64]>>(i%64))&1)<<(p-1);
                valid(k<n);
                raw[i]=ids[k];
            }
        }
        valid(reader.rest.empty());
        Mixed out(raw);
        // Repacking may renumber the palette after an in-place substitution.
        valid(out.kinds()==n && out.layers()==layers);
        return out;
    }
};
} // namespace terrain_trial
