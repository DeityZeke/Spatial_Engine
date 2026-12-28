#pragma once
#include "terrain_storage.hpp"

// R-C3. Flat opaque cube faces only. Shaped cells and any cube faces
// against them need a separate geometric test and are excluded here.
namespace terrain_trial {
constexpr Id shaped=65535;
struct Tile {
    Cells cells;
    std::array<Mask,6> border{}; // side-neighbour blockers, in owner coordinates
    static constexpr int stride[]{1,8,64};
    static constexpr int step(int d) {return (d%2?1:-1)*stride[d/2];}
    static bool edge(int i,int d) {return i/stride[d/2]%8==(d%2?7:0);}
    static Tile read(auto sample) {
        Tile t{};
        for(int i=0;i<512;++i) {
            std::array<int,3> p{i%8,i/8%8,i/64};
            t.cells[i]=sample(p[0],p[1],p[2]);
            valid(t.cells[i]<16384 || t.cells[i]==shaped);
            for(int d=0;d<6;++d) if(edge(i,d)) {
                auto q=p;
                q[d/2]+=d%2?1:-1;
                if(sample(q[0],q[1],q[2])) t.border[d][i/64]|=1ull<<(i%64);
            }
        }
        return t;
    }
    bool visible(int i,int d) const {
        if(!cells[i] || cells[i]==shaped) return false;
        if(edge(i,d)) return !(border[d][i/64]>>(i%64)&1);
        return !cells[i+step(d)];
    }
};
inline Tile tile(const Geology &g,int x,int y,int z) {
    std::array<Rock,1000> raw;
    g.fill(x-1,y-1,z-1,10,10,10,raw);
    return Tile::read([&](int i,int j,int k) {
        auto r=raw[(i+1)+10*((j+1)+10*(k+1))];
        valid(r!=Rock::unknown);
        return Id(r);
    });
}

// Compact quad. Two in-plane coordinates, two lengths, owner slice,
// orientation (all 3 bits each), then 14 bits of material.
struct Quad {
    std::uint32_t bits;
    Quad(unsigned u,unsigned v,unsigned w,unsigned h,unsigned s,unsigned d,Id id)
        :bits(u|(v<<3)|((w-1)<<6)|((h-1)<<9)|(s<<12)|(d<<15)|(unsigned(id)<<18)) {}
    int u() const {return bits&7;}
    int v() const {return (bits>>3)&7;}
    int w() const {return ((bits>>6)&7)+1;}
    int h() const {return ((bits>>9)&7)+1;}
    int s() const {return (bits>>12)&7;}
    int d() const {return (bits>>15)&7;}
    Id id() const {return Id(bits>>18);}
};
enum class Method { scalar, masks, runs, greedy };
struct Mesh {
    std::array<std::vector<Quad>,48> slices;
    size_t count() const {
        size_t n=0;
        for(auto &r:slices) n+=r.size();
        return n;
    }
    size_t bytes() const {
        size_t n=sizeof(*this);
        for(auto &r:slices) n+=r.capacity()*sizeof(Quad);
        return n;
    }
    size_t buffers() const {
        size_t n=0;
        for(auto &r:slices) n+=r.capacity()!=0;
        return n;
    }
    // A cut wholly inside this tile changes only the owner and adjacent
    // opposite face on each axis. Update both tiles for an external seam.
    static std::uint64_t affected(int i) {
        std::uint64_t bits=0;
        for(int d=0;d<6;++d) {
            int s=i/Tile::stride[d/2]%8;
            bits|=1ull<<(8*d+s);
            if(!Tile::edge(i,d)) bits|=1ull<<(8*(d^1)+s+(d%2?1:-1));
        }
        return bits;
    }
    void rebuild(const Tile &t,Method method,std::uint64_t dirty=~0ull) {
        Mask full{},cubes{};
        if(method!=Method::scalar) {
            for(int i=0;i<512;++i) {
                auto id=t.cells[i];
                full[i/64]|=std::uint64_t(id!=0)<<(i%64);
                cubes[i/64]|=std::uint64_t(id && id!=shaped)<<(i%64);
            }
        }
        for(int d=0;d<6;++d) {
            const int axis=d/2;
            const int ds=Tile::stride[axis],du=Tile::stride[(axis+1)%3],dv=Tile::stride[(axis+2)%3];
            auto changed=unsigned(dirty>>(8*d))&255;
            if(!changed) continue;
            for(int s=0;s<8;++s) if(changed>>s&1) slices[8*d+s].clear();
            if(method==Method::scalar) {
                for(int s=0;s<8;++s) if(changed>>s&1)
                    for(int v=0;v<8;++v) for(int u=0;u<8;++u) {
                        int i=s*ds+u*du+v*dv;
                        if(t.visible(i,d)) slices[8*d+s].emplace_back(u,v,1,1,s,d,t.cells[i]);
                    }
                continue;
            }
            Mask exposed{}; // repack x-fastest volume into contiguous slices
            for(int z=0;z<8;++z) {
                auto b=full[z],blocked=t.border[d][z];
                switch(d) {
                case 0: blocked|=(b<<1)&0xfefefefefefefefeull;break;
                case 1: blocked|=(b>>1)&0x7f7f7f7f7f7f7f7full;break;
                case 2: blocked|=b<<8;break;
                case 3: blocked|=b>>8;break;
                case 4: if(z) blocked|=full[z-1];break;
                case 5: if(z<7) blocked|=full[z+1];break;
                }
                for(auto bits=cubes[z]&~blocked;bits;bits&=bits-1) {
                    int i=64*z+std::countr_zero(bits);
                    exposed[i/ds%8]|=1ull<<(i/du%8+8*(i/dv%8));
                }
            }
            for(int s=0;s<8;++s) if(changed>>s&1) {
                auto &remaining=exposed[s];
                while(remaining) {
                    int at=std::countr_zero(remaining),u=at%8,v=at/8;
                    int i=s*ds+u*du+v*dv;
                    auto id=t.cells[i];
                    int w=1,h=1;
                    if(method==Method::runs || method==Method::greedy)
                        while(u+w<8 && (remaining>>(at+w)&1) && t.cells[i+w*du]==id) ++w;
                    auto row=((1ull<<w)-1)<<at;
                    remaining^=row;
                    if(method==Method::greedy) {
                        while(v+h<8 && (remaining&(row<<8))==(row<<8)) {
                            int k=0;
                            while(k<w && t.cells[i+h*dv+k*du]==id) ++k;
                            if(k<w) break;
                            row<<=8;
                            remaining^=row;
                            ++h;
                        }
                    }
                    slices[8*d+s].emplace_back(u,v,w,h,s,d,id);
                }
            }
        }
    }
};
// Expand the compact result into oriented, material-labelled unit faces.
// Check overlap as well as omission. Independent of mask discovery.
inline void verify(const Tile &t,const Mesh &m) {
    std::array<Cells,6> painted{};
    for(auto &slice:m.slices) for(auto q:slice) {
        valid(q.d()<6 && q.u()+q.w()<=8 && q.v()+q.h()<=8 && q.id());
        for(int x=q.u();x<q.u()+q.w();++x) for(int y=q.v();y<q.v()+q.h();++y) {
            int i=q.d()<2?q.s()+8*x+64*y:q.d()<4?y+8*q.s()+64*x:x+8*y+64*q.s();
            auto &face=painted[q.d()][i];
            valid(!face);
            face=q.id();
        }
    }
    for(int d=0;d<6;++d) for(int i=0;i<512;++i)
        valid(painted[d][i]==(t.visible(i,d)?t.cells[i]:0));
}
} // namespace terrain_trial
