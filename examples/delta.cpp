#include "wash_detail.hpp"

namespace formations {
using namespace spatial;
using records::valid;
namespace {
constexpr double density=1000.;
constexpr int col(int x){return (x-Landscape::x0)/Landscape::pitch;}
constexpr int row(int z){return (z-Landscape::z0)/Landscape::pitch;}
}

double Delta::height(const Landscape &land,int i,int j) const {
    return land.height(i,j)-(lowered && i==col(bankX) && j==row(center)?cutHeight:0.);
}
void Delta::measure(const Landscape &land,bool initial) {
    records::Writer w;
    for(int z=z0;z<=z1;z+=pitch)for(int x=x0;x<=x2;x+=pitch) {
        if(x<x1 && std::abs(z-center)>pitch)continue;
        auto p=land.station(col(x),row(z));
        w.put(uint16_t(p.elevation)|(unsigned(p.cover)<<16));
        // No lower opening through the outer banks or around the
        // surveyed contacts between the channel and the two basins.
        if(z==z0 || z==z1 || x==x2 || (x<=x1 && std::abs(z-center)==pitch) ||
           (x==x1 && z!=center) || (x==bankX && z!=center))
            valid(land.height(col(x),row(z))>=ceiling);
        if((x==bankX || x==bankX-pitch) && (z==center || z==center-pitch))
            valid(p.cover==Rock::soil);
    }
    auto key=records::checksum(w.data);
    if(initial) {
        stamp=key;
        for(unsigned i=0;i<=rows;++i) {
            int x=x0+pitch*i;
            for(int j=0;j<3;++j)
                faces[i][j]=land.height(col(x),row(center+(j-1)*pitch));
            valid(faces[i][1]<ceiling && (!i || faces[i][1]<faces[i-1][1]));
            if(i) {
                cells[i-1]=wash::measure(land,x-pitch,center-pitch,x,center+pitch,ceiling);
                stage[i-1]=bottom(i-1);
                valid(stage[i-1]==faces[i][1]);
            }
        }
    } else valid(key==stamp);
    cells[bowl]=wash::measure(land,x1,z0,bankX,z1,ceiling,this);
    cells[plain]=wash::measure(land,bankX,z0,x2,z1,ceiling,this);
    // Six incident triangles, each contributing area*drop/3. The
    // unique low station on the divide gives two triangular apertures.
    parcel=Geology::inventory(Rock::soil,soil());
    Vec low{double(bankX),height(land,col(bankX),row(center)),double(center)};
    std::array<SpaceFace,2> gaps;
    for(int sign:{-1,1}) {
        double high=land.height(col(bankX),row(center)+sign);
        valid(high>=ceiling && low.y<ceiling);
        Vec edge{low.x,ceiling,center+sign*pitch*(ceiling-low.y)/(high-low.y)};
        gaps[sign>0]={Vec{-double(sign),0,0},{low,edge,Vec{low.x,ceiling,low.z}}};
    }
    auto opening=SpaceFlow::make(gaps);
    valid(opening.has_value());
    pass=std::move(*opening);
    for(unsigned i:{bowl,plain}) {
        valid(kg(i)<=capacity(i)*density && bottom(i)<sill());
        stage[i]=cells[i].level(kg(i)/density);
    }
}
Liquid Delta::total() const {
    Liquid sum;
    for(auto v:water)sum.add(v);
    return sum;
}
size_t Delta::storageBytes() const {
    size_t bytes=sizeof(*this)+pass.storageBytes()-sizeof(pass);
    for(auto &v:cells)bytes+=v.storageBytes()-sizeof(v);
    return bytes;
}

bool DryFork::bank(const Landscape &land,bool undo) {
    if(!route || route->lowered!=undo)return false;
    auto trial=*route;
    trial.lowered=!undo;
    try {trial.measure(land,false);}
    catch(const std::invalid_argument &){return false;}
    route=std::move(trial);
    return true;
}
bool DryFork::backfill() {
    if(!route || !s.supply.kg)return false;
    auto &d=*route;
    auto &v=d.water[Delta::bowl];
    double q=std::min({s.supply.kg,600.*density,d.capacity(Delta::bowl)*density-v.kg});
    if(q<=0)return false;
    v.add(s.supply.take(q));
    if(!s.supply.kg)s.feed=0;
    d.stage[Delta::bowl]=d.cells[Delta::bowl].level(v.kg/density);
    s.side=d.total();
    return true;
}
bool DryFork::withdrawFrom(unsigned pool) {
    if(!route || !route->kg(pool))return false;
    auto &d=*route;
    auto &v=d.water[pool];
    s.supply.add(v.take(std::min(v.kg,200.*density)));
    d.stage[pool]=d.cells[pool].level(v.kg/density);
    s.side=d.total();
    return true;
}

void DryFork::advanceRefined() {
    valid(route.has_value() && s.ticks<UINT64_MAX);
    ++s.ticks;
    double gateFlow{},outflow{},diversion{},entry{},spill{};
    for(int j=0;j<2;++j) {
        s.diversion=s.outflow=s.flux=0.;
        connectedStep(true,.5*dt);
        gateFlow+=s.flux;outflow+=s.outflow;diversion+=s.diversion;
        entry+=route->entry;spill+=route->over;
    }
    s.flux=.5*gateFlow;s.outflow=.5*outflow;s.diversion=.5*diversion;
    route->entry=.5*entry;route->over=.5*spill;
}

// Resolve all demands from the same state. A finite owner can export
// at most its pre-step water and import at most its pre-step headroom.
// Axial velocities act in the receiving channel's frame. The main
// junction mixes the transverse stream and receives no axial thrust.
void DryFork::connectedStep(bool moving,double seconds) {
    auto &d=*route;
    d.over=d.entry=0;
    if(!s.feed && !s.side.kg && !stored())return;
    bool back=s.feed<0;
    if(s.feed) {
        unsigned i=back?rows-1:0;
        auto q=std::min({s.supply.kg,rate*seconds*density,volumes[i].capacity()*density-water[i].kg});
        if(q>0) {
            water[i].add(s.supply.take(q));
            stage[i]=volumes[i].level(water[i].kg/density);
        }
        if(!s.supply.kg)s.feed=0;
    }
    constexpr unsigned pond=rows+Delta::bowl,plain=rows+Delta::plain,end=rows+Delta::count;
    struct Node {
        Liquid left{},incoming{};
        double y{},u{},send{},space{},demand{},in{},force{};
    };
    struct Edge {unsigned a,b;shallow::Flux flow;double *receipt;bool turn;};
    std::array<Node,end+1> n{};
    std::array<Edge,end+2> links;
    unsigned count=0;
    for(unsigned i=0;i<end;++i) {
        bool main=i<rows;
        unsigned k=main?i:i-rows;
        auto &v=n[i];
        auto &support=main?volumes[k]:d.cells[k];
        v.y=main?stage[k]:d.stage[k];
        v.left=main?water[k]:d.water[k];
        v.space=std::max(0.,support.capacity()*density-v.left.kg);
        v.send=v.left.kg;
        if(i>=pond || !v.send)continue;
        if(moving)v.u=main?velocity(k):d.speed(k);
        double drop=(main?(k?bottom(k-1):upstream):d.faces[k][1])-support.bottom();
        double wave=std::abs(v.u)+std::sqrt(shallow::g*(v.y-support.bottom()+2.*drop));
        if(v.send>=.001)v.send*=std::min(1.,wave*seconds/pitch);
        else if(k && n[i-1].y>(main?bottom(k-1):d.bottom(k-1)) && !(i==gate && s.closed))v.send=0.;
    }
    n[end].space=supplyKg;
    auto link=[&](unsigned a,unsigned b,shallow::Flux f,double *receipt=nullptr,bool turn=false) {
        double kg=f.q*seconds*density;
        n[kg>=0?a:b].demand+=std::abs(kg);
        n[kg>=0?b:a].in+=std::abs(kg);
        links[count++]={a,b,f,receipt,turn};
    };
    if(n[0].y>upstream)
        n[0].force=wash::crossSection(faces[rows],upstream,n[0].y,0.,n[0].u,true,false).main.right;
    n[end].y=bottom(rows-1);
    for(unsigned j=0;j<rows;++j) {
        unsigned k=j+1<rows?j+1:end;
        if(!n[j].left.kg && !n[k].left.kg)continue;
        unsigned width=j==gate-2?(Delta::x0-x0)/pitch+1:faces[j].size();
        auto f=wash::crossSection(std::span(faces[j]).first(width),n[j].y,n[k].y,n[j].u,n[k].u,
                                   k==gate?s.closed:k==end && back,false);
        link(j,k,f.main,k==gate?&s.flux:k==end?&s.outflow:nullptr);
    }
    // The branch mouth crosses exactly two adjacent main sections.
    for(unsigned j=0;j<2;++j) {
        unsigned i=gate-2+j;
        auto mouth=std::span(d.faces[0]).subspan(j,2);
        link(i,rows,wash::crossSection(mouth,n[i].y,n[rows].y,0.,n[rows].u,!s.branch,false).main,
             &s.diversion,true);
    }
    for(unsigned j=0;j<Delta::rows;++j) {
        unsigned i=rows+j;
        if(!n[i].left.kg && !n[i+1].left.kg)continue;
        auto f=wash::crossSection(d.faces[j+1],n[i].y,n[i+1].y,n[i].u,n[i+1].u,false,false);
        // The pool cannot export the fraction below the channel sill.
        if(i+1==pond && f.main.q<0)
            f.main.q=std::max(f.main.q,-std::max(0.,n[pond].left.kg/density-d.capacity(Delta::bowl,d.faces.back()[1]))/seconds);
        link(i,i+1,f.main,i+1==pond?&d.entry:nullptr);
    }
    if(n[pond].y>d.sill() || n[plain].y>d.sill()) {
        auto a=n[pond].left,b=n[plain].left;
        double q=d.pass.advance(d.cells[Delta::bowl],d.cells[Delta::plain],a,b,seconds);
        link(pond,plain,{q/seconds,0.,0.},&d.over);
    }
    for(unsigned i=0;i<count;++i) {
        auto [a,b,f,receipt,turn]=links[i];
        double fraction=1.;
        if(f.q) {
            auto &from=n[f.q>0?a:b],&to=n[f.q>0?b:a];
            double requested=std::abs(f.q)*seconds*density;
            double allowed=std::min(requested,to.space*(requested/to.in));
            // A single demand can use the donor's exact remainder.
            // Multiplying demand by send/demand here can leave one
            // ulp with zero wetted area, blocking every row below it.
            auto kg=std::min({from.left.kg,allowed,from.send*(requested/from.demand)});
            auto parcel=from.left.take(kg);
            fraction=parcel.kg/requested;
            to.incoming.add(parcel);
            if(receipt)*receipt+=std::copysign(parcel.kg/(density*seconds),f.q);
            if(turn && f.q>0)n[a].force-=parcel.kg*n[a].u/(density*seconds);
        }
        if(!turn)n[a].force-=fraction*f.left;
        n[b].force+=fraction*f.right;
    }
    s.exit.add(n[end].incoming);
    for(unsigned i=0;i<end;++i) {
        bool main=i<rows;
        unsigned k=main?i:i-rows;
        auto &v=n[i];
        auto &liquid=main?water[k]:d.water[k];
        if(!liquid.kg && !v.incoming.kg)continue;
        liquid=v.left;
        liquid.add(v.incoming);
        auto &curve=main?volumes[k]:d.cells[k];
        auto &surface=main?stage[k]:d.stage[k];
        surface=curve.level(liquid.kg/density);
        if(i>=pond)continue;
        auto &p=main?momentum[k]:d.momentum[k];
        if(!moving || liquid.kg<.001){p=0.;continue;}
        double u=(p+seconds*density*v.force)/liquid.kg;
        double drag=.024*seconds/std::max(.002,surface-curve.bottom());
        p=liquid.kg*u/(1.+drag*std::abs(u));
    }
    // This value is an observer-compatible summary only. A connected
    // checkpoint stores the underlying parcels instead of this total.
    s.side=d.total();
}
} // namespace formations
