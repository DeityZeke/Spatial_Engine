#include "terrain.hpp"
#include <bit>
#include <set>

namespace clearing {
namespace {
int base(double x) {return int(std::floor(x/Terrain::tile))*Terrain::tile;}
unsigned slot(int x,int z) {
    return (unsigned(x)&127)/8+16*((unsigned(z)&127)/8);
}
unsigned address(int x,int y,int z) {
    return ((unsigned(x)&7)+8*(unsigned(z)&7))*24+unsigned(y)/8;
}
}
Terrain::Terrain():pages(slots) {
    cuts.reserve(Geology::editLimit);
}
std::vector<uint32_t> Terrain::atlas(const Geology &g) {
    records::valid(g.extent()==side && g.seed()==Geology::defaultSeed);
    std::vector<uint32_t> result(mapWords);
    for(int z=0;z<mapSize;++z) for(int x=0;x<mapSize;++x)
        result[x+z*mapSize]=std::bit_cast<uint32_t>(float(g.relief(x*mapPitch-side/2,z*mapPitch-side/2)));
    return result;
}
std::vector<unsigned> Terrain::prepare(Vec eye) {
    std::vector<unsigned> changed;
    low=int(std::floor((eye.y+32)/64))*64-height/2;
    int x0=base(eye.x)-span/2,z0=base(eye.z)-span/2;
    for(int z=z0;z<z0+span;z+=tile) for(int x=x0;x<x0+span;x+=tile) {
        unsigned id=slot(x,z);
        auto &p=pages[id];
        if(p.ready && p.x==x && p.z==z && p.low==low) continue;
        static_assert(unsigned(Rock::unknown)<16);
        std::array<Rock,tile*tile*height> material;
        ground.fill(x,low,z,tile,height,tile,material);
        for(int k=0;k<tile;++k) for(int i=0;i<tile;++i) for(int j=0;j<height;j+=8) {
            uint32_t bits=0;
            for(int b=0;b<8;++b) bits|=unsigned(material[i+tile*(j+b+height*k)])<<(4*b);
            p.words[address(i,j,k)]=bits;
        }
        p.x=x;p.z=z;p.low=low;p.ready=true;
        changed.push_back(id);
    }
    return changed;
}
Rock Terrain::resident(Cell c) const {
    auto [x,y,z]=c;
    auto &p=pages[slot(x,z)];
    if(!p.ready || p.x!=base(x) || p.z!=base(z) || y<p.low || y>=p.low+height) return Rock::unknown;
    return Rock((p.words[address(x,y-p.low,z)]>>(4*((y-p.low)&7)))&15);
}
bool Terrain::free(Vec p) const {
    return std::abs(p.x)<side/2-.25 && std::abs(p.z)<side/2-.25 &&
           p.y>=-ground.depth() && p.y<=560 &&
           ground.sample(int(std::floor(p.x)),int(std::floor(p.y)),int(std::floor(p.z)))==Rock::air;
}
void Terrain::visit(Walker &w,unsigned mark) {
    follow=false;section=false;
    switch(mark) {
    case 2:w={ground.entrance(),0,-.29};break;
    case 3:w={ground.chamber(),.56,-.16};break;
    case 4:w={ground.oreView(),0,0};break;
    case 5:w={ground.chamber(),0,0};section=true;break;
    case 6:w={{-210,415,-1060},-.09,-.41};break;
    default:w={ground.overlook(),-.143,-.154};break;
    }
}
void Terrain::toggleSection(Walker &w) {
    follow=false;
    section=!section;
    if(section) {
        w.pitch=w.yaw=0;
    } else if(!free(w.eye)) {
        w.eye.y=ground.surface(int(std::floor(w.eye.x)),int(std::floor(w.eye.z)))+2.4;
    }
}
void Terrain::move(Walker &w,double ahead,double sideward,double up,double speed) const {
    if(section) w.yaw=w.pitch=0;
    Vec delta{std::sin(w.yaw)*ahead+std::cos(w.yaw)*sideward,up,
              std::cos(w.yaw)*ahead-std::sin(w.yaw)*sideward};
    if(!follow && !section) delta=delta+(w.forward()-Vec{std::sin(w.yaw),0,std::cos(w.yaw)})*ahead;
    if(length(delta)>1.) delta=delta*(1/length(delta));
    int steps=std::max(1,int(std::ceil(speed/.23)));
    for(int i=0;i<steps;++i) {
        auto p=w.eye+delta*(speed/steps);
        if(follow) p.y=ground.surface(int(std::floor(p.x)),int(std::floor(p.z)))+2.4;
        if(section) {
            p.x=std::clamp(p.x,-1999.,1999.);p.z=std::clamp(p.z,-1999.,1999.);
            p.y=std::clamp(p.y,1.-ground.depth(),395.);
            w.eye=p;
        } else if(free(p)) w.eye=p;
    }
}
// Pick the first occupied unit cell along the crosshair ray. Half-open ties
// enter all crossing axes together. Unknown coverage ends the query.
std::optional<Terrain::Target> Terrain::target(const Walker &w) const {
    Cell cell{};
    Vec d=w.forward();
    std::array<double,3> next{};
    for(int a=0;a<3;++a) {
        cell[a]=int(std::floor(w.eye[a]));
        next[a]=std::abs(d[a])<1.e-12?1.e9:(cell[a]+(d[a]>0)-w.eye[a])/d[a];
    }
    double t=0;
    while(t<=14.) {
        Rock r=ground.sample(cell[0],cell[1],cell[2]);
        if(r==Rock::unknown) break;
        if(Geology::solid(r)) return Target{cell,r,t};
        if(section) break;
        t=std::min({next[0],next[1],next[2]});
        for(int a=0;a<3;++a) if(next[a]==t) {
            cell[a]+=d[a]>0?1:-1;
            next[a]+=1/std::abs(d[a]);
        }
    }
    return {};
}
void Terrain::invalidate(Cell c) {
    auto &p=pages[slot(c[0],c[2])];
    if(p.x==base(c[0]) && p.z==base(c[2])) p.ready=false;
}
const char *Terrain::excavate(const Walker &w) {
    if(section) return "Return to a 3D view to dig";
    auto hit=target(w);
    if(!hit) return "Aim at rock within 14 m";
    auto [x,y,z]=hit->cell;
    if(!ground.dig(x,y,z)) return "No transfer  /  check stock capacity";
    cuts.push_back(hit->cell);
    invalidate(hit->cell);
    return "Moved one cubic metre to stock";
}
const char *Terrain::replace(const Walker &w) {
    if(cuts.empty()) return "Stock is empty";
    auto c=cuts.back();
    auto [x,y,z]=c;
    if(!section && std::floor(w.eye.x)==x && std::floor(w.eye.y)==y && std::floor(w.eye.z)==z)
        return "Move outside the cut before replacing";
    if(!ground.replace(x,y,z)) return "Cannot return material";
    cuts.pop_back();
    invalidate(c);
    return "Returned last piece to its original position";
}
save::Bytes Terrain::checkpoint(const Walker &w) const {
    records::Writer out;
    out.put(0x31565253); // SRV1
    out.vec(w.eye);out.real(w.yaw);out.real(w.pitch);
    out.put(section);out.put(unsigned(cuts.size()));
    for(auto c:cuts) for(int axis:c) out.put(std::bit_cast<uint32_t>(axis));
    auto bytes=ground.checkpoint();
    out.data.insert(out.data.end(),bytes.begin(),bytes.end());
    records::seal(out);
    return std::move(out.data);
}
Terrain Terrain::restore(records::View bytes,Walker &camera) {
    auto r=records::openChecked(bytes);
    records::valid(r.get()==0x31565253);
    Walker w{r.vec(),r.real(),r.real()};
    unsigned section=r.get(),n=r.get();
    records::valid(section<=1 && n<=Geology::editLimit && std::abs(w.pitch)<=1.48 && std::abs(w.yaw)<1e8);
    Terrain result;
    result.section=section!=0;
    std::set<Cell> unique;
    for(unsigned i=0;i<n;++i) {
        Cell c;
        for(auto &v:c) v=std::bit_cast<int>(r.get());
        records::valid(unique.insert(c).second);
        result.cuts.push_back(c);
    }
    auto &g=result.ground;
    g=Geology::restore(r.rest);
    records::valid(g.seed()==Geology::defaultSeed && g.extent()==side && g.depth()==384 && g.count()==n);
    records::valid(std::abs(w.eye.x)<side/2 && std::abs(w.eye.z)<side/2 && w.eye.y>=-384 &&
                   w.eye.y<=560 && (section || result.free(w.eye)));
    for(auto [x,y,z]:result.cuts)
        records::valid(g.parcel(x,y,z)!=nullptr);
    camera=w;
    return result;
}
}
