#pragma once
// SX1 trial. Local coordinates are in cells. No implied grid outside the box.
#include "cell_shapes.hpp"
#include <bit>
#include <limits>
#include <unordered_map>
#include <unordered_set>

namespace sxray {
using spatial::Vec;
using Point=std::array<int,3>;
using Word=std::uint64_t;
constexpr unsigned unknown=0xffffffffu;
constexpr double infinity=std::numeric_limits<double>::infinity();
inline void check(bool ok) {
    if(!ok)throw std::runtime_error("SX1 traversal invariant");
}
inline Vec vec(Point p) { return {double(p[0]),double(p[1]),double(p[2])}; }
struct Cell {
    Point p;
    unsigned value; // packed MVX word. Zero is empty, all ones is unavailable
};
struct Ray {
    Vec p,d;
    double end;
    Ray local(const spatial::Rigid &pose) const {
        return {pose.localPoint(p),pose.localDirection(d),end};
    }
};
struct Hit {
    Point p{};
    unsigned value{};
    double entry=infinity;
};
struct Work {
    size_t coarse{},fine{},masks{},exact{},rejected{};
};
struct Plane { Vec n; double h; };
using Cuts=std::vector<Plane>;

// Same cube-rotations-bfs-xyz-v1 convention as game/presentation/inspection.cpp.
// Use native double planes here, without the shader's float conversion.
inline const auto cuts=[] {
    using Basis=std::array<Vec,3>;
    std::vector<Basis> bases{{Vec{1,0,0},Vec{0,1,0},Vec{0,0,1}}};
    for(size_t i=0;i<bases.size();++i)for(int axis=0;axis<3;++axis) {
        auto next=bases[i];
        for(auto &v:next)
            v=axis==0?Vec{v.x,-v.z,v.y}:axis==1?Vec{v.z,v.y,-v.x}:Vec{-v.y,v.x,v.z};
        if(std::find(bases.begin(),bases.end(),next)==bases.end())bases.push_back(next);
    }
    check(bases.size()==24);
    std::array<Cuts,24*15> all;
    for(unsigned i=0;i<all.size();++i) {
        auto &[x,y,z]=bases[i/15];
        spatial::cellPlanes(i%15,[&](Vec n,double h){
            all[i].push_back({x*n.x+y*n.y+z*n.z,h});
        });
    }
    return all;
}();
inline const Cuts &planes(unsigned v){return cuts[(v>>20)*15+((v>>12)&255)];}

// Positive-length overlap only, including a segment lying on a cut plane.
// Grid faces parallel to the ray have unique half-open ownership.
inline bool clip(const Ray &r,Point p,int side,double &a,double &b) {
    for(int k=0;k<3;++k) {
        if(!r.d[k]) {
            if(r.p[k]<p[k] || r.p[k]>=p[k]+side)return false;
        } else {
            double l=(p[k]-r.p[k])/r.d[k],h=(p[k]+side-r.p[k])/r.d[k];
            if(l>h)std::swap(l,h);
            a=std::max(a,l);
            b=std::min(b,h);
            if(!(a<b))return false;
        }
    }
    return a<b;
}
inline bool resolve(const Ray &r,Point p,unsigned v,double a,double b,Hit &hit,Work &w) {
    if(!v)return false;
    ++w.exact;
    if(v!=unknown && ((v>>12)&255)) {
        Vec origin=r.p-(vec(p)+Vec{.5,.5,.5});
        for(auto [n,h]:planes(v)) {
            double t=h-dot(origin,n),rate=dot(r.d,n);
            if(rate<0)a=std::max(a,t/rate);
            else if(rate>0)b=std::min(b,t/rate);
            else if(t<0)b=a;
            if(!(a<b)) {++w.rejected;return false;}
        }
    }
    hit={p,v,a};
    return true;
}

// Absolute crossing times prevent drift across long sequences. At segment
// entry, compare the candidate with its actual crossing times to correct a
// rounded origin+time*direction at a face, without advancing by an epsilon.
template<int step,class Visit> bool walk(const Ray &r,double a,double b,Visit visit) {
    Point p;
    double exit[3];
    for(int k=0;k<3;++k) {
        const double d=r.d[k],o=r.p[k];
        p[k]=int(std::floor((o+a*d)/step))*step;
        if(!d){exit[k]=infinity;continue;}
        int s=d>0?step:-step;
        int front=p[k]+(d>0?step:0);
        if((front-s-o)/d>a) {p[k]-=s;front-=s;}
        if((front-o)/d<=a) {p[k]+=s;front+=s;}
        exit[k]=(front-o)/d;
    }
    for(;;) {
        double end=std::min({b,exit[0],exit[1],exit[2]});
        check(end>a);
        if(visit(p,a,end))return true;
        if(end==b)return false;
        for(int k=0;k<3;++k)if(exit[k]==end) {
            p[k]+=r.d[k]>0?step:-step;
            exit[k]=(p[k]+(r.d[k]>0?step:0)-r.p[k])/r.d[k];
        }
        a=end;
    }
}
inline unsigned offset(Point p) {return (p[0]&3)+4*(p[1]&3)+16*(p[2]&3);}
inline Point decode(Point base,unsigned i) {
    return {base[0]+int(i&3),base[1]+int((i>>2)&3),base[2]+int(i>>4)};
}
inline Word key(Point p,int shift) {
    return Word(p[0]>>shift)|(Word(p[1]>>shift)<<16)|(Word(p[2]>>shift)<<32);
}
struct Block {
    Word possible{}; // includes unknown
    std::array<unsigned,64> words{};
};
enum Mode { direct,dda,hdda,prefix,footprint,axis,paged,line,mvx16,packed,axial,tight };
inline bool alignedOnly(Mode m){return m==axis || m==line || m==axial;}

// Optional accelerators are built independently for storage and setup timing.
// Each grid owns its derived snapshot. Absence is proven by the complete input.
class Grid {
    const int side;
    const Mode mode;
    std::unordered_map<Word,Block> leaves;
    std::unordered_set<Word> layer[4];
    std::vector<unsigned> dense;
    std::vector<Block> store;
    std::vector<unsigned> chunks;
    size_t address(Point p) const {
        int n=side/16;
        return (p[0]>>4)+n*((p[1]>>4)+n*(p[2]>>4));
    }
    static unsigned local16(Point p) {return (p[0]&15)+16*(p[1]&15)+256*(p[2]&15);}
    // Breadth-local child ranges in bit order. Final ranges address the
    // payload vector instead of a child block. Unknown coverage is stored.
    struct Packed {
        Word mask{};
        unsigned base{};
        unsigned rank(unsigned i) const {
            return base+std::popcount(mask&((Word{1}<<i)-1));
        }
    };
    std::vector<Packed> nodes;
    Point low{4096,4096,4096},high{};
    int top{};
    size_t peak{};
    void pack(int shift,Point base,unsigned index) {
        if(shift==0) {
            const auto &block=leaves.at(key(base,2));
            nodes[index]={block.possible,unsigned(dense.size())};
            for(Word m=block.possible;m;m&=m-1)
                dense.push_back(block.words[std::countr_zero(m)]);
            return;
        }
        Word children=0;
        auto child=[&](unsigned i) {
            return Point{base[0]+(int(i&3)<<shift),base[1]+(int(i>>2&3)<<shift),
                         base[2]+(int(i>>4)<<shift)};
        };
        for(unsigned i=0;i<64;++i) {
            Word k=key(child(i),shift);
            if(shift==2?leaves.contains(k):layer[shift/2-2].contains(k))
                children|=Word{1}<<i;
        }
        unsigned id=unsigned(nodes.size());
        nodes[index]={children,id};
        nodes.resize(id+std::popcount(children));
        for(Word m=children;m;m&=m-1)pack(shift-2,child(std::countr_zero(m)),id++);
    }
    template<int shift> bool ranked(const Ray &r,double a,double b,Hit &hit,Work &w,
                                    unsigned index,Point base={}) const {
        const auto &node=nodes[index];
        if constexpr(shift==0)if(mode==axial) {
            // One constant stencil per axis. The set-bit order is front
            // to back only when the sign of that axis is respected.
            ++w.masks;
            constexpr Word stencil[]={15,0x1111,0x0001000100010001ULL};
            int k=r.d.x?0:r.d.y?1:2;
            Point local{};
            for(int j=0;j<3;++j)if(k!=j)local[j]=int(std::floor(r.p[j]));
            Word path=node.mask&(stencil[k]<<offset(local));
            while(path) {
                unsigned i=r.d[k]>0?std::countr_zero(path):63-std::countl_zero(path);
                Point p=decode(base,i);
                double l=a,h=b;
                if(clip(r,p,1,l,h) && resolve(r,p,dense[node.rank(i)],l,h,hit,w))return true;
                path^=Word{1}<<i;
            }
            return false;
        }
        return walk<1<<shift>(r,a,b,[&](Point p,double start,double stop) {
            if constexpr(shift==0)++w.fine;
            else ++w.coarse;
            unsigned i=offset({p[0]>>shift,p[1]>>shift,p[2]>>shift});
            if(!(node.mask&(Word{1}<<i)))return false;
            if constexpr(shift==0)return resolve(r,p,dense[node.rank(i)],start,stop,hit,w);
            else return ranked<shift-2>(r,start,stop,hit,w,node.rank(i),p);
        });
    }
    size_t linear(Point p) const {return p[0]+side*size_t(p[1]+side*p[2]);}
    size_t slot(Point p) const {
        size_t width=side/4;
        return (p[0]>>2)+width*((p[1]>>2)+width*(p[2]>>2));
    }
    const Block *lookup(Point p) const {
        if(mode==paged || mode==line) {
            unsigned id=dense[slot(p)];
            return id?&store[id-1]:nullptr;
        }
        auto i=leaves.find(key(p,2));
        return i==leaves.end()?nullptr:&i->second;
    }

    bool page(Point base,const Ray &r,double a,double b,Hit &hit,Work &w) const {
        auto leaf=lookup(base);
        if(!leaf)return false;
        auto &block=*leaf;
        if(mode!=footprint && mode!=axis && mode!=line) {
            return walk<1>(r,a,b,[&](Point p,double start,double stop) {
                ++w.fine;
                return resolve(r,p,block.words[offset(p)],start,stop,hit,w);
            });
        }
        ++w.masks;
        Word path=0;
        // A repeated axial footprint covers the full local line. Clipping
        // below discards any prefix or suffix outside the requested segment.
        if(mode==axis || mode==line) {
            constexpr Word line[]={15,0x1111,0x0001000100010001ULL};
            int k=r.d.x?0:r.d.y?1:2;
            Point local{};
            for(int j=0;j<3;++j)if(k!=j)local[j]=int(std::floor(r.p[j]));
            path=line[k]<<offset(local);
        } else {
            walk<1>(r,a,b,[&](Point p,double,double) {
                ++w.fine;
                path|=Word{1}<<offset(p);
                return false;
            });
        }
        // Bit order has no spatial priority. Clip surviving cells and
        // compare the actual entry parameters, including unknown support.
        for(Word bits=block.possible&path;bits;bits&=bits-1) {
            unsigned i=std::countr_zero(bits);
            auto p=decode(base,i);
            double l=a,h=std::min(b,hit.entry);
            if(clip(r,p,1,l,h))resolve(r,p,block.words[i],l,h,hit,w);
        }
        return hit.value!=0;
    }

    template<int shift> bool descend(const Ray &r,double a,double b,Hit &hit,Work &w) const {
        return walk<1<<shift>(r,a,b,[&](Point p,double start,double stop) {
            ++w.coarse;
            if constexpr(shift==2)return page(p,r,start,stop,hit,w);
            else {
                const auto &parent=layer[shift/2-2];
                auto it=parent.find(key(p,shift));
                if(it==parent.end())return false;
                return descend<shift-2>(r,start,stop,hit,w);
            }
        });
    }
public:
    Grid(int n,std::span<const Cell> cells,Mode m):side(n),mode(m) {
        check(side>=4 && side<=4096 && std::has_single_bit(unsigned(side)));
        if(mode==direct || mode==paged || mode==line) {
            check(side<=256); // this comparison deliberately excludes long empty spans
            dense.resize(size_t(side)*side*side/(mode==direct?1:64));
        }
        if(mode==mvx16) {
            check(side>=16 && side<=256);
            dense.resize(size_t(side)*side*side/4096);
        }
        for(auto [p,v]:cells) {
            check(v==unknown || ((v&4095) && ((v>>12)&255)<15 && (v>>20)<24));
            for(int i:p)check(i>=0 && i<side);
            if(mode==tight)for(int k=0;k<3;++k) {
                low[k]=std::min(low[k],p[k]);
                high[k]=std::max(high[k],p[k]+1);
            }
            if(mode==direct) {dense[linear(p)]=v;continue;}
            if(mode==mvx16) {
                auto &id=dense[address(p)];
                if(!id) {
                    id=unsigned(chunks.size()+1);
                    chunks.resize(chunks.size()+4096);
                }
                chunks[id-1+local16(p)]=v;
                continue;
            }
            auto &b=[&]() -> Block & {
                if(mode==paged || mode==line) {
                    auto &id=dense[slot(p)];
                    if(!id) {store.emplace_back();id=unsigned(store.size());}
                    return store[id-1];
                }
                return leaves[key(p,2)];
            }();
            b.possible|=Word{1}<<offset(p);
            b.words[offset(p)]=v;
        }
        if((mode>=prefix && mode<=axis) || mode>=packed) {
            for(auto &[k,block]:leaves) {
                Point p{int(k&65535),int(k>>16&65535),int(k>>32)};
                for(int shift=4;shift<=10 && (1<<shift)<side;shift+=2) {
                    for(int &c:p)c>>=2;
                    layer[shift/2-2].insert(key(p,0));
                }
            }
        }
        if(mode>=packed) {
            dense.reserve(cells.size());
            size_t count=1+leaves.size();
            for(auto &level:layer)count+=level.size();
            nodes.reserve(count);
            nodes.emplace_back();
            while((4<<top)<side)top+=2;
            if(!leaves.empty())pack(top,{},0);
            peak=counted();
            decltype(leaves){}.swap(leaves);
            for(auto &level:layer)std::unordered_set<Word>{}.swap(level);
        }
    }
    size_t counted() const {
        size_t n=sizeof(*this)+dense.capacity()*sizeof(unsigned)+store.capacity()*sizeof(Block);
        auto cost=[](const auto &table){
            return table.size()*sizeof(*table.begin())+table.bucket_count()*sizeof(void*);
        };
        n+=cost(leaves);
        for(auto &level:layer)n+=cost(level);
        return n+nodes.capacity()*sizeof(Packed)+chunks.capacity()*sizeof(unsigned);
    }
    size_t highWater() const {return std::max(peak,counted());}
    // Coherent orthographic sensor over exactly one aligned 4 x 4 column.
    // Shared traversal of the ranked hierarchy. Any unresolved lane stays
    // active after a cut-plane rejection, even when adjacent lanes finish.
    void packet(std::span<const Ray,16> rays,std::span<Hit,16> out,Work &w) const {
        const Ray &r=rays.front();
        check(mode==packed && (r.d.z==1 || r.d.z==-1) && r.d.x==0 && r.d.y==0 &&
              r.p.x>=0 && r.p.x<side && r.p.y>=0 && r.p.y<side &&
              r.p.z==(r.d.z>0?-1:side+1) && r.end==side+2);
        int x=int(r.p.x),y=int(r.p.y);
        check(!(x&3) && !(y&3));
        // Offsets 0..3 are exact integers. Rounding can put a lane on
        // its far boundary. Spacing below these positive integer edges
        // only grows, so test the furthest sum on each axis once.
        check(r.p.x+3<x+4 && r.p.y+3<y+4);
        for(int i=0;i<16;++i)
            check(rays[i].d==r.d && rays[i].end==r.end &&
                  rays[i].p==r.p+Vec{double(i&3),double(i>>2),0});
        std::fill(out.begin(),out.end(),Hit{});
        unsigned live=65535;
        auto visit=[&](auto &go,int shift,unsigned node,int base)->void {
            const auto &group=nodes[node];
            ++w.masks;
            int xy=offset({x>>shift,y>>shift,0});
            for(int k=0;live && k<4;++k) {
                int j=r.d.z>0?k:3-k;
                int z=base+(j<<shift);
                if(shift) {
                    ++w.coarse;
                    unsigned i=16*j+xy;
                    if(group.mask&(Word{1}<<i))go(go,shift-2,group.rank(i),z);
                } else {
                    unsigned hits=live&unsigned(group.mask>>(16*j));
                    double a=r.d.z>0?z+1:side-z;
                    for(;hits;hits&=hits-1) {
                        int i=std::countr_zero(hits);
                        unsigned v=dense[group.rank(16*j+i)];
                        if(resolve(rays[i],{x+(i&3),y+(i>>2),z},v,a,a+1,out[i],w))live^=1u<<i;
                    }
                }
            }
        };
        visit(visit,top,0,0);
    }
    Hit trace(const Ray &r,Work &w) const {
        check(std::isfinite(r.end) && r.end>=0 && std::isfinite(spatial::length(r.d)) &&
              spatial::length(r.d)>0 && spatial::length(r.p)<=1048576);
        if(alignedOnly(mode))check((r.d.x!=0)+(r.d.y!=0)+(r.d.z!=0)==1);
        double a=0,b=r.end;
        Hit hit;
        if(!clip(r,{},side,a,b))return hit;
        if(mode>=packed) {
            if(mode==tight)for(int k=0;k<3;++k) {
                if(!r.d[k]) {
                    if(r.p[k]<low[k] || r.p[k]>=high[k])return hit;
                } else {
                    double s=(low[k]-r.p[k])/r.d[k],t=(high[k]-r.p[k])/r.d[k];
                    if(s>t)std::swap(s,t);
                    a=std::max(a,s); b=std::min(b,t);
                    if(!(a<b))return hit;
                }
            }
            switch(top) {
                case 0:ranked<0>(r,a,b,hit,w,0);break;
                case 2:ranked<2>(r,a,b,hit,w,0);break;
                case 4:ranked<4>(r,a,b,hit,w,0);break;
                case 6:ranked<6>(r,a,b,hit,w,0);break;
                case 8:ranked<8>(r,a,b,hit,w,0);break;
                default:ranked<10>(r,a,b,hit,w,0);
            }
        } else if(mode==mvx16) {
            walk<16>(r,a,b,[&](Point p,double l,double h) {
                ++w.coarse;
                unsigned id=dense[address(p)];
                if(!id)return false;
                return walk<1>(r,l,h,[&](Point q,double start,double stop) {
                    ++w.fine;
                    return resolve(r,q,chunks[id-1+local16(q)],start,stop,hit,w);
                });
            });
        } else if(mode==direct || mode==dda) {
            walk<1>(r,a,b,[&](Point p,double start,double stop) {
                ++w.fine;
                unsigned value=0;
                if(mode==direct)value=dense[linear(p)];
                else if(auto it=leaves.find(key(p,2));it!=leaves.end())value=it->second.words[offset(p)];
                return resolve(r,p,value,start,stop,hit,w);
            });
        } else if(mode==hdda || mode==paged || mode==line || side<=16)descend<2>(r,a,b,hit,w);
        else if(side<=64)descend<4>(r,a,b,hit,w);
        else if(side<=256)descend<6>(r,a,b,hit,w);
        else if(side<=1024)descend<8>(r,a,b,hit,w);
        else descend<10>(r,a,b,hit,w);
        return hit;
    }
};
} // namespace sxray
