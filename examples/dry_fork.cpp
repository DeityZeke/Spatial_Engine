#include "dry_fork.hpp"
#include "wash_detail.hpp"

namespace formations {
using namespace spatial;
namespace {
constexpr double density=1000.;
constexpr int i0=(DryFork::x0-Landscape::x0)/Landscape::pitch,j0=(DryFork::z0-Landscape::z0)/Landscape::pitch;
using records::valid;
constexpr double bankLimit=2.25;

}

DryFork::DryFork(const Landscape &land,bool connected) {
    if(connected)route.emplace().measure(land,true);
    records::Writer w;
    w.put(1);
    for(unsigned j=0;j<=rows;++j)for(unsigned i=0;i<=width;++i) {
        auto &p=land.station(i0+i,j0+j);
        w.put(uint16_t(p.elevation)|(unsigned(p.cover)<<16));
    }
    stamp=records::checksum(w.data);
    for(unsigned i=0;i<=width;++i)faces[rows][i]=land.height(i0+i,j0);
    upstream=*std::min_element(faces[rows].begin(),faces[rows].end());
    for(unsigned j=0;j<rows;++j) {
        auto &a=faces[j];
        for(unsigned i=0;i<=width;++i)a[i]=land.height(i0+i,j0+j+1);
        // At the bifurcation x=876 bounds the main volume. The east
        // channel owns everything beyond the common face.
        if(connected && j==gate-2)
            for(unsigned i=(Delta::x0-x0)/pitch+1;i<=width;++i)a[i]=1000.;
        auto low=*std::min_element(a.begin(),a.end());
        auto top=low+bankLimit;
        valid(a.front()>top && a.back()>top && land.height(i0,j0+j)>top &&
              ((connected && j==gate-1) || land.height(i0+width,j0+j)>top));
        unsigned n=0;
        for(unsigned i=0;i<=width;++i)if(a[i]==low) {mid[j]+=x0+pitch*i;++n;}
        mid[j]/=n;
        int edge=connected && (j==gate-2 || j==gate-1)?Delta::x0:x1;
        volumes[j]=wash::measure(land,x0,z0+int(j)*pitch,edge,z0+int(j+1)*pitch,top);
        valid(bottom(j)==low && (j?bottom(j-1):upstream)>low);
        stage[j]=low;
    }
}
double DryFork::area(unsigned row,double y) const {
    double sum=0;
    auto &a=faces.at(row);
    unsigned last=route && row==gate-2?(Delta::x0-x0)/pitch:width;
    for(unsigned i=0;i<last;++i) {
        double lo=std::min(a[i],a[i+1]),hi=std::max(a[i],a[i+1]);
        if(y>=hi)sum+=pitch*(y-.5*(hi+lo));
        else if(y>lo)sum+=.5*pitch*(y-lo)*(y-lo)/(hi-lo);
    }
    return sum;
}
size_t DryFork::storageBytes() const {
    auto size=sizeof(*this)+(route?route->storageBytes()-sizeof(Delta):0);
    for(auto &v:volumes)size+=v.storageBytes()-sizeof(v);
    return size;
}
double DryFork::stored() const {
    double kg=0;
    for(auto p:water)kg+=p.kg;
    return kg;
}
bool DryFork::release(bool reverse) {
    if(!s.supply.kg)return false;
    s.feed=reverse?-1:1;
    return true;
}
void DryFork::recover() {
    s.feed=0;
    for(unsigned i=0;i<rows;++i) {
        s.supply.add(water[i]);water[i]={};
        momentum[i]=0;stage[i]=bottom(i);
    }
    s.supply.add(s.exit);s.exit={};
    if(route) {
        route->water={};route->momentum={};
        route->entry=route->over=0;
        for(unsigned i=0;i<Delta::count;++i)route->stage[i]=route->bottom(i);
    }
    s.supply.add(s.side);s.side={};
    s.flux=s.outflow=s.diversion=0;
}
void DryFork::advance() {step(true);}
void DryFork::advanceWithoutMomentum() {step(false);}
void DryFork::step(bool moving) {
    valid(s.ticks<UINT64_MAX);
    ++s.ticks;
    s.flux=s.diversion=s.outflow=0;
    if(route) {connectedStep(moving,dt);return;}
    if(!s.feed && !stored())return;
    bool backfeed=s.feed<0;
    if(s.feed) {
        unsigned i=s.feed>0?0:rows-1;
        auto q=std::min({s.supply.kg,rate*dt*density,capacity(i,ceiling(i))*density-water[i].kg});
        if(q>0) {
            water[i].add(s.supply.take(q));
            stage[i]=volumes[i].level(water[i].kg/density);
        }
        if(!s.supply.kg)s.feed=0;
    }
    // Old-state finite volumes. No same-step relay of incoming water.
    auto left=water;
    std::array<Liquid,rows> incoming{};
    std::array<double,rows> force{},u{},limit{};
    for(unsigned i=0;i<rows;++i) {
        if(moving)u[i]=velocity(i);
        // A small arrival can create a thin sliver at the downstream
        // lip. Bound export by the fraction of a row that a gravity
        // wave can traverse during this step, including the bed drop.
        double slope=(i?bottom(i-1):upstream)-bottom(i);
        double wave=std::abs(u[i])+std::sqrt(shallow::g*(stage[i]-bottom(i)+2.*slope));
        // Hold a sub-millilitre precursor until the next receipt.
        // When its upstream support has dried, let the physical
        // aperture drain a last small parcel without asymptotic loss.
        bool backing=i && water[i-1].kg && !(i==gate && s.closed);
        if(backing && water[i].kg<.001)limit[i]=0.;
        else if(!backing && water[i].kg<.001)limit[i]=water[i].kg;
        else limit[i]=water[i].kg*std::min(1.,wave*dt/pitch);
    }
    using wash::crossSection;
    // Reflect at the upper end. Applied water enters with zero velocity.
    if(water[0].kg && stage[0]>upstream)
        force[0]=crossSection(faces[rows],upstream,stage[0],0.,u[0],true,false).main.right;
    for(unsigned j=0;j<rows;++j) {
        unsigned k=j+1;
        bool end=k==rows,gateFace=k==gate;
        if(!water[j].kg && (end || !water[k].kg))continue;
        bool block=gateFace?s.closed:end && backfeed;
        auto [main,take]=crossSection(faces[j],stage[j],end?bottom(j):stage[k],
                                      u[j],end?0.:u[k],block,gateFace && s.branch);
        if(take.q>0.) {
            auto part=left[j].take(std::min(take.q*dt*density,limit[j]));
            limit[j]-=part.kg;
            s.side.add(part);
            s.diversion=part.kg/(dt*density);
            force[j]-=take.left*(s.diversion/take.q);
        }
        double accepted=1.;
        if(main.q!=0.) {
            unsigned from=main.q>0?j:k,to=main.q>0?k:j;
            auto wanted=dt*density*std::abs(main.q);
            auto kg=std::min(wanted,limit[from]);
            if(!end)kg=std::min(kg,std::max(0.,volumes[to].capacity()*density-water[to].kg-incoming[to].kg));
            auto p=left[from].take(kg);
            limit[from]-=kg;
            if(end){s.exit.add(p);s.outflow=p.kg/(dt*density);}
            else incoming[to].add(p);
            accepted=kg/wanted;
            if(gateFace)s.flux=main.q*accepted;
        }
        force[j]-=accepted*main.left;
        if(!end)force[k]+=accepted*main.right;
    }
    for(unsigned i=0;i<rows;++i) {
        water[i]=left[i];water[i].add(incoming[i]);
        double kg=water[i].kg;
        stage[i]=volumes[i].level(kg/density);
        if(!moving || kg<.001){momentum[i]=0.;continue;}
        double speed=(momentum[i]+dt*density*force[i])/kg;
        // Dissipative bed drag, including the short, thin wedge at a
        // draining edge. A row cannot carry a dry residual impulse.
        double depth=stage[i]-bottom(i);
        double drag=.024*dt/std::max(.002,depth);
        speed/=1.+drag*std::abs(speed);
        momentum[i]=kg*speed;
    }
}
save::Bytes DryFork::checkpoint() const {
    records::Writer w;
    w.put(route?2:1);w.put(stamp);w.wide(s.ticks);
    w.put(unsigned(s.closed)+2*unsigned(s.branch)+4*unsigned(s.feed+1));
    auto pool=[&](Liquid v){w.real(v.kg);w.real(v.joules);};
    pool(s.supply);pool(s.exit);if(!route)pool(s.side);
    w.real(s.flux);w.real(s.outflow);w.real(s.diversion);
    for(unsigned i=0;i<rows;++i) {
        pool(water[i]);w.real(momentum[i]);
    }
    if(route) {
        w.put(route->stamp);w.put(route->lowered);
        w.real(route->entry);w.real(route->over);
        for(auto v:route->water)pool(v);
        for(double v:route->momentum)w.real(v);
    }
    records::seal(w);
    return std::move(w.data);
}
DryFork DryFork::restore(const Landscape &land,records::View bytes,bool connected) {
    auto r=records::openChecked(bytes);
    DryFork f(land,connected);
    valid(r.get()==(connected?2u:1u) && r.get()==f.stamp);
    auto &s=f.s;
    s.ticks=r.wide();
    auto mode=r.get();
    valid(mode<12 && s.ticks<UINT64_MAX);
    s.closed=mode&1;s.branch=mode&2;s.feed=int(mode>>2)-1;
    Liquid total;
    auto read=[&](Liquid &p) {
        p={r.real(),r.real()};p.validate();total.add(p);
    };
    read(s.supply);read(s.exit);if(!connected)read(s.side);
    s.flux=r.real();s.outflow=r.real();s.diversion=r.real();
    valid(s.outflow>=0 && (connected || s.diversion>=0) && (!s.feed || s.supply.kg>0.));
    for(unsigned i=0;i<rows;++i) {
        read(f.water[i]);
        f.momentum[i]=r.real();
        auto kg=f.water[i].kg;
        valid(kg<=density*f.volumes[i].capacity()+1.e-8 && std::abs(f.momentum[i])<=128*kg);
        f.stage[i]=f.volumes[i].level(kg/density);
    }
    if(connected) {
        auto &d=*f.route;
        valid(r.get()==d.stamp);
        unsigned edit=r.get();
        valid(edit<=1);
        if(edit)valid(f.bank(land,false));
        d.entry=r.real();d.over=r.real();
        for(unsigned i=0;i<Delta::count;++i) {
            read(d.water[i]);
            valid(d.kg(i)<=d.capacity(i)*density+1.e-8);
            d.stage[i]=d.cells[i].level(d.kg(i)/density);
        }
        for(unsigned i=0;i<Delta::rows;++i) {
            d.momentum[i]=r.real();
            valid(std::abs(d.momentum[i])<=128*d.kg(i));
        }
        s.side=d.total();
    }
    valid(r.rest.empty() && std::abs(total.kg-supplyKg)<1.e-5 && std::abs(total.joules-initialJ)<1.);
    return f;
}
} // namespace formations
