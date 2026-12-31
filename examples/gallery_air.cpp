#include "gallery_air.hpp"
#include "flow_projection.hpp"

namespace formations {
using namespace spatial;
using records::valid;
namespace {
constexpr int width=136,height=48,depth=224,slab=width*height;
constexpr int delta[]={1,-1,width,-width,slab,-slab};
// Discovery also looks above the sampled volume to distinguish a
// ceiling from open sky. Include the full height of each column.
auto relevantCuts(const Geology &g,Box support) {
    support.hi.y=std::numeric_limits<double>::max();
    return g.removedCells(support);
}
constexpr int wall=-3,inside=-2,sky=-1;
constexpr Gas ambient{1.,0.,AirField::oxygen,0.};
constexpr double potential[]={92.,-92.,6.};
constexpr double dt=.05;
void checkPort(GalleryAir::Port p){valid(p>=0 && p<GalleryAir::ports);}
int tile(int k,int pitch) {
    return k%width/pitch+(width/pitch)*(k/width%height/pitch+(height/pitch)*(k/slab/pitch));
}
}
GalleryAir::GalleryAir(const Geology &g,int mixingMetres)
    :revision(g.revision()),seed(g.regionSeed()),baseSeed(g.seed()),
     signature(records::checksum(g.checkpoint())),pitch(mixingMetres) {
    valid(g.organic() && seed && (pitch==8 || pitch==4));
    discover(g);
    cuts=relevantCuts(g,support);
    for(auto z:zones)state.push_back(ambient*z.volume);
    next.resize(zones.size());
    project();
}
void GalleryAir::discover(const Geology &g) {
    auto centre=g.westView(5).aim,eye=g.westView(7).eye,light=g.westView(7).aim;
    int x0=int(std::floor(centre.x))-64,z0=int(std::floor(centre.z))-depth/2;
    constexpr int y0=80;
    support={{double(x0),y0,double(z0)},{double(x0+width),y0+height,double(z0+depth)}};
    std::vector<int> id(slab*depth,wall);
    // Sky starts above the highest accepted solid, including edits.
    // Keep the skylight column up to a measured horizontal section at
    // 120 m. A blocked ceiling cannot be turned into an exterior face.
    for(int z=0;z<depth;++z)for(int x=0;x<width;++x) {
        auto column=g.column(x0+x,z0+z);
        int top=column.top;
        while(top>y0 && g.sample(column,top-1)==Rock::air)--top;
        bool shaftBox=std::hypot(x0+x+.5-light.x,z0+z+.5-light.z)<18.;
        for(int y=0;y<height;++y) {
            auto rock=g.sample(column,y0+y);
            valid(rock!=Rock::unknown);
            if(rock==Rock::air)
                id[x+y*width+z*slab]=(y0+y>=top && !(shaftBox && y0+y<120))?sky:inside;
        }
    }
    int start=int(std::floor(eye.x))-x0+(int(eye.y)-y0)*width+(int(std::floor(eye.z))-z0)*slab;
    valid(start>=0 && start<int(id.size()) && id[start]==inside);
    auto point=[&](int k){return Vec{x0+k%width+.5,y0+k/width%height+.5,z0+k/slab+.5};};
    auto neighbour=[](int k,int d) {
        if((d==1 && k%width==width-1) || (d==-1 && k%width==0) ||
           (d==width && k/width%height==height-1) || (d==-width && k/width%height==0))return -1;
        int b=k+d;
        return b<0 || b>=slab*depth?-1:b;
    };
    // Connected subcomponents inside a tile never mix through a pillar.
    // Visit the full chamber component through positive-area faces only.
    std::vector<int> pending{start},cells;
    std::map<std::pair<int,int>,int> area;
    records::Writer receipt;
    double near=1.e30,east=0.;
    for(size_t k=0;k<pending.size();++k) {
        int root=pending[k];
        if(id[root]!=inside)continue;
        int zone=int(zones.size());
        zones.push_back({point(root),0});
        cells.clear();cells.push_back(root);id[root]=zone;
        for(size_t j=0;j<cells.size();++j) {
            int a=cells[j];
            Vec p=point(a);
            receipt.put(a);receipt.put(zone);
            auto dist=length(p-(centre+Vec{0,-19,-40}));
            if(dist<near){near=dist;source=zone;zones[zone].anchor=p;}
            if(std::abs(p.z-centre.z-45)<10 && p.x-centre.x>east) {
                east=p.x-centre.x;side=zone;zones[zone].anchor=p;
            }
            for(int d:delta) {
                int b=neighbour(a,d);
                if(b<0 || id[b]==wall)continue; // finite cutoffs are sealed
                if(id[b]==sky) {
                    int port=p.z<centre.z-45?north:p.z>centre.z+45?south:shaft;
                    ++area[{zone,-1-port}];
                } else if(id[b]==inside) {
                    if(tile(a,pitch)!=tile(b,pitch))pending.push_back(b);
                    else {id[b]=zone;cells.push_back(b);}
                } else if(id[b]!=zone)++area[{id[b],zone}];
            }
        }
        zones[zone].volume=int(cells.size());
        stats.volume+=int(cells.size());
    }
    valid(east>24. && source!=side);
    faces.reserve(area.size());
    for(auto [key,count]:area) {
        auto [a,b]=key;
        faces.push_back({a,b,count,0.});
        receipt.put(a);receipt.put(unsigned(b));receipt.put(count);
    }
    stats.zones=int(zones.size());stats.interfaces=int(faces.size());
    shape=records::checksum(receipt.data);
    for(auto p:{north,south,shaft})valid(this->area(p)>0.);
}
void GalleryAir::project() {
    // TerrainAir's pressure kernel on aggregated unit faces. The exterior
    // reservoir uses one prescribed velocity potential per opening.
    int reservoir=int(zones.size());
    std::vector<projection::Edge> edges;
    std::vector<double> phi(reservoir+1),rhs(reservoir+1);
    int open=0;
    for(auto p:{north,south,shaft})open+=!sealed(p);
    stats.iterations=stats.rows=0;stats.imbalance=0.;
    for(auto &f:faces)f.rate=0.;
    cycles=1;
    if(open<=1)return;
    auto blocked=[&](const Face &f){
        return (isolated() && (f.a==side || f.b==side)) ||
               (f.b<0 && (closed&(1u<<(-1-f.b))));
    };
    for(auto e:faces)if(!blocked(e)) {
        double conductance=double(e.area)/pitch;
        edges.push_back({e.a,e.b<0?reservoir:e.b,0,conductance});
        if(e.b<0)rhs[e.a]+=potential[-1-e.b]*conductance;
    }
    projection::solve<true>(edges,phi,rhs,stats);
    std::vector<double> net(reservoir),gross(reservoir);
    for(auto &f:faces)if(!blocked(f)) {
        auto other=f.b<0?potential[-1-f.b]:phi[f.b];
        f.rate=(phi[f.a]-other)*f.area/pitch;
        net[f.a]+=f.rate;gross[f.a]+=std::abs(f.rate);
        if(f.b>=0){net[f.b]-=f.rate;gross[f.b]+=std::abs(f.rate);}
    }
    for(int i=0;i<reservoir;++i) {
        stats.imbalance=std::max(stats.imbalance,std::abs(net[i]));
        // At either extreme drive a well-mixed donor retains at least half.
        cycles=std::max(cycles,int(std::ceil(2.*dt*6.*gross[i]/zones[i].volume)));
    }
    valid(stats.imbalance<1.e-8 && cycles<=64);
}
void GalleryAir::wind(double v) {valid(std::abs(v)<=6.);speed=v;}
double GalleryAir::area(Port p) const {
    checkPort(p);
    double sum=0.;
    for(auto f:faces)if(f.b==-1-p)sum+=f.area;
    return sum;
}
double GalleryAir::flux(Port p) const {
    checkPort(p);
    double sum=0.;
    for(auto f:faces)if(f.b==-1-p)sum+=f.rate*speed;
    return sum;
}
bool GalleryAir::sealed(Port p) const {checkPort(p);return closed&(1u<<p);}
void GalleryAir::seal(Port p,bool on) {
    if(sealed(p)==on)return;
    // An ideal zero-thickness shutter closes all measured faces of one
    // exterior group. The pressure response changes across the gallery.
    auto trial=*this;
    trial.closed^=1u<<p;
    trial.project();
    *this=std::move(trial);
}
void GalleryAir::isolateBlind(bool on) {
    if(isolated()==on)return;
    auto trial=*this;
    trial.closed^=1u<<ports;
    trial.project();
    *this=std::move(trial);
}
bool GalleryAir::release(bool blind) {
    if(released)return false;
    auto &g=state[blind?side:source];
    g.smoke+=tracer;g.joules+=energy;
    released=true;
    return true;
}
void GalleryAir::advance() {
    valid(ticks!=UINT64_MAX);
    if(++ticks%3 || speed==0.)return;
    for(int i=0;i<cycles;++i) {
        next=state;
        for(auto &e:faces) {
            double q=e.rate*(speed*dt/cycles);
            if(!q)continue;
            bool outside=e.b<0;
            if(outside && q<0) {
                auto parcel=ambient*(-q);
                entering=entering+parcel;
                next[e.a]=next[e.a]+parcel;
                continue;
            }
            int a=q>0?e.a:e.b,b=q>0?e.b:e.a;
            auto parcel=state[a]*(std::abs(q)/state[a].air);
            next[a]=next[a]+parcel*(-1.);
            if(outside) {
                auto &out=leaving[-1-b];
                out=out+parcel;
            } else next[b]=next[b]+parcel;
        }
        state.swap(next);
    }
}
Gas GalleryAir::inventory() const {Gas total{};for(auto g:state)total=total+g;return total;}
Gas GalleryAir::exported() const {Gas total{};for(auto g:leaving)total=total+g;return total;}
Gas GalleryAir::exported(Port p) const {checkPort(p);return leaving[p];}
size_t GalleryAir::storageBytes() const {
    return sizeof(*this)+cuts.capacity()*sizeof(cuts.front())+zones.capacity()*sizeof(Zone)+faces.capacity()*sizeof(Face)+
           (state.capacity()+next.capacity())*sizeof(Gas);
}
bool GalleryAir::sync(const Geology &g) {
    if(!g.organic() || seed!=g.regionSeed() || baseSeed!=g.seed() || revision>g.revision())return false;
    auto nextSignature=records::checksum(g.checkpoint());
    auto edits=relevantCuts(g,support);
    if(revision==g.revision())return signature==nextSignature && edits==cuts;
    // The fixed regional recipe and exactly the same removed cells
    // yield the same inputs, even across branches or an expired journal.
    if(edits==cuts) {
        revision=g.revision();signature=nextSignature;
        return true;
    }
    // At least one input inside the footprint changed.
    // Recapture the component on a changed source. Retain the full response
    // only if the measured volume membership and all interfaces still match.
    try {
        auto fresh=*this;
        fresh.stats={};fresh.zones.clear();fresh.faces.clear();
        fresh.source=fresh.side=0;
        fresh.discover(g);
        if(shape==fresh.shape) {
            cuts=std::move(edits);
            revision=g.revision();signature=nextSignature;
            return true;
        }
        if(ticks || released)return false;
        fresh.revision=g.revision();fresh.signature=nextSignature;
        fresh.cuts=std::move(edits);
        fresh.state.clear();
        for(auto z:fresh.zones)fresh.state.push_back(ambient*z.volume);
        fresh.next.resize(fresh.zones.size());
        fresh.project();
        *this=std::move(fresh);
        return true;
    } catch(const std::invalid_argument &) {return false;}
}
save::Bytes GalleryAir::checkpoint(const Geology &g) const {
    valid(revision==g.revision() && signature==records::checksum(g.checkpoint()));
    records::Writer b;
    b.put(1);b.put(signature);b.put(pitch);b.put(shape);b.wide(revision);b.wide(ticks);
    b.real(speed);b.put(released);b.put(closed);
    auto gas=[&](Gas a){b.real(a.air);b.real(a.joules);b.real(a.oxygen);b.real(a.smoke);};
    gas(entering);for(auto a:leaving)gas(a);
    b.put(unsigned(state.size()));for(auto a:state)gas(a);
    records::seal(b);
    return std::move(b.data);
}
GalleryAir GalleryAir::restore(records::View bytes,const Geology &g) {
    auto r=records::openChecked(bytes);
    valid(r.get()==1 && r.get()==records::checksum(g.checkpoint()));
    auto pitch=r.get();valid(pitch==4 || pitch==8);
    GalleryAir x(g,int(pitch));
    valid(r.get()==x.shape && r.wide()==x.revision);
    x.ticks=r.wide();x.wind(r.real());
    auto issued=r.get();valid(issued<=1);x.released=issued;
    x.closed=r.get();valid(x.closed<(1u<<(ports+1)));
    if(x.closed)x.project();
    auto gas=[&] {
        Gas a{r.real(),r.real(),r.real(),r.real()};
        valid(a.air>=0. && a.joules>=0. && a.oxygen>=0. && a.oxygen<=a.air && a.smoke>=0.);
        return a;
    };
    x.entering=gas();for(auto &a:x.leaving)a=gas();
    valid(!x.entering.joules && !x.entering.smoke && r.get()==x.state.size());
    for(size_t i=0;i<x.state.size();++i) {
        x.state[i]=gas();
        valid(std::abs(x.state[i].air-x.zones[i].volume)<1.e-6);
    }
    auto total=x.inventory()+x.exported()+x.entering*(-1.);
    valid(r.rest.empty() && std::abs(total.air-x.stats.volume)<1.e-5 &&
          std::abs(total.oxygen-AirField::oxygen*x.stats.volume)<1.e-5 &&
          std::abs(total.smoke-issued*tracer)<1.e-6 && std::abs(total.joules-issued*energy)<1.e-4);
    return x;
}
} // namespace formations
