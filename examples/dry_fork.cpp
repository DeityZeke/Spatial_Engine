#include "dry_fork.hpp"
#include "channel_flux.hpp"

namespace formations {
using namespace spatial;
namespace {
constexpr double density=1000.;
constexpr int i0=(DryFork::x0-Landscape::x0)/Landscape::pitch,j0=(DryFork::z0-Landscape::z0)/Landscape::pitch;
using records::valid;
constexpr double bankLimit=2.25;

// Integrate the exact free space above each triangle. The minimum bed
// on a row is at its exit. Reject a disconnected wet pocket rather
// than applying a single stage to hydraulically isolated depressions.
CapacityCurve measure(const Landscape &land,int row,double top) {
    std::vector<SpaceRegion> parts;
    auto point=[&](int i,int j) {
        return Vec{double(Landscape::x0+i*Landscape::pitch),land.height(i,j),
                   double(Landscape::z0+j*Landscape::pitch)};
    };
    for(int i=i0;i<i0+(DryFork::x1-DryFork::x0)/Landscape::pitch;++i) {
        int j=j0+row;
        auto a=point(i,j),b=point(i+1,j),c=point(i+1,j+1),d=point(i,j+1);
        auto low=std::min({a.y,b.y,c.y,d.y});
        if(low>=top)continue;
        SpaceRegion part{{{a.x,low-1.,a.z},{c.x,top,c.z}},{},SpaceStatus::known,{},{}};
        for(bool lower:{true,false}) {
            auto prism=ConvexSpace::box(part.region);
            valid(prism.clip(lower?Vec{-1,0,1}:Vec{1,0,-1},a));
            auto normal=cross((lower?b:d)-a,c-a);
            if(normal.y<0)normal=normal*(-1.);
            auto air=prism;
            if(air.clip(normal*(-1.),a))part.free.push_back(std::move(air));
            valid(prism.clip(normal,a));
            part.solids.push_back({std::move(prism),1});
        }
        parts.push_back(std::move(part));
    }
    auto v=CapacityCurve::make(parts);
    if(!v)throw std::invalid_argument("Dry Fork needs a connected cross section");
    return std::move(*v);
}
}

DryFork::DryFork(const Landscape &land) {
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
        auto low=*std::min_element(a.begin(),a.end());
        auto top=low+bankLimit;
        valid(a.front()>top && a.back()>top && land.height(i0,j0+j)>top && land.height(i0+width,j0+j)>top);
        unsigned n=0;
        for(unsigned i=0;i<=width;++i)if(a[i]==low) {mid[j]+=x0+pitch*i;++n;}
        mid[j]/=n;
        volumes[j]=measure(land,j,top);
        valid(bottom(j)==low && (j?bottom(j-1):upstream)>low);
        stage[j]=low;
    }
}
double DryFork::area(unsigned row,double y) const {
    double sum=0;
    auto &a=faces.at(row);
    for(unsigned i=0;i<width;++i) {
        double lo=std::min(a[i],a[i+1]),hi=std::max(a[i],a[i+1]);
        if(y>=hi)sum+=pitch*(y-.5*(hi+lo));
        else if(y>lo)sum+=.5*pitch*(y-lo)*(y-lo)/(hi-lo);
    }
    return sum;
}
size_t DryFork::storageBytes() const {
    auto size=sizeof(*this);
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
    s.supply.add(s.side);s.side={};
    s.flux=s.outflow=s.diversion=0;
}
void DryFork::advance() {step(true);}
void DryFork::advanceWithoutMomentum() {step(false);}
void DryFork::step(bool moving) {
    valid(s.ticks<UINT64_MAX);
    ++s.ticks;
    s.flux=s.diversion=s.outflow=0;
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
    struct Pair {shallow::Flux main{},take{};};
    auto crossSection=[&](const auto &a,double low,double high,double vlo,double vhi,bool block,bool gateFace) {
        Pair sum;
        auto &[main,take]=sum;
        for(unsigned i=0;i<width;++i) {
            double l=std::min(a[i],a[i+1]),h=std::max(a[i],a[i+1]);
            if(l>=std::max(low,high))continue;
            bool port=gateFace && s.branch && x0+pitch*i==860;
            // Split an inclined segment at the two shorelines. Integrate
            // normal shallow-water flux at both Gauss points per wet span.
            auto sample=[&](double bed,double w) {
                double da=std::max(0.,low-bed),db=std::max(0.,high-bed);
                double ua=da?vlo:0.,ub=db?vhi:0.;
                auto f=shallow::interfaceFlux(da,db,ua,ub,0.,block || port?0.:1.);
                if(port) {
                    auto split=shallow::interfaceFlux(da,0.,ua,0.,0.,1.);
                    take.q+=w*split.q;
                    take.left+=w*split.left;
                    f.left=0.;
                }
                main.q+=w*f.q;
                main.left+=w*f.left;
                main.right+=w*f.right;
            };
            if(l==h)sample(l,pitch);
            else {
                double y=l;
                for(double top:{std::min(low,high),std::max(low,high)}) {
                    double z=std::min(top,h);
                    if(z<=y)continue;
                    double m=.5*(y+z),r=.5*(z-y),w=r*pitch/(h-l);
                    sample(m-.5773502691896258*r,w);sample(m+.5773502691896258*r,w);
                    y=z;
                }
            }
        }
        return sum;
    };
    // Reflect at the upper end. Applied water enters with zero velocity.
    if(water[0].kg && stage[0]>upstream)
        force[0]=crossSection(faces[rows],upstream,stage[0],0.,u[0],true,false).main.right;
    for(unsigned j=0;j<rows;++j) {
        unsigned k=j+1;
        bool end=k==rows,gateFace=k==gate;
        if(!water[j].kg && (end || !water[k].kg))continue;
        bool block=gateFace?s.closed:end && backfeed;
        auto [main,take]=crossSection(faces[j],stage[j],end?bottom(j):stage[k],
                                      u[j],end?0.:u[k],block,gateFace);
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
    w.put(1);w.put(stamp);w.wide(s.ticks);
    w.put(unsigned(s.closed)+2*unsigned(s.branch)+4*unsigned(s.feed+1));
    auto pool=[&](Liquid v){w.real(v.kg);w.real(v.joules);};
    pool(s.supply);pool(s.exit);pool(s.side);
    w.real(s.flux);w.real(s.outflow);w.real(s.diversion);
    for(unsigned i=0;i<rows;++i) {
        pool(water[i]);w.real(momentum[i]);
    }
    records::seal(w);
    return std::move(w.data);
}
DryFork DryFork::restore(const Landscape &land,records::View bytes) {
    auto r=records::openChecked(bytes);
    DryFork f(land);
    valid(r.get()==1 && r.get()==f.stamp);
    auto &s=f.s;
    s.ticks=r.wide();
    auto mode=r.get();
    valid(mode<12 && s.ticks<UINT64_MAX);
    s.closed=mode&1;s.branch=mode&2;s.feed=int(mode>>2)-1;
    Liquid total;
    auto read=[&](Liquid &p) {
        p={r.real(),r.real()};p.validate();total.add(p);
    };
    read(s.supply);read(s.exit);read(s.side);
    s.flux=r.real();s.outflow=r.real();s.diversion=r.real();
    valid(s.outflow>=0 && s.diversion>=0 && (!s.feed || s.supply.kg>0.));
    for(unsigned i=0;i<rows;++i) {
        read(f.water[i]);
        f.momentum[i]=r.real();
        auto kg=f.water[i].kg;
        valid(kg<=density*f.volumes[i].capacity()+1.e-8 && std::abs(f.momentum[i])<=128*kg);
        f.stage[i]=f.volumes[i].level(kg/density);
    }
    valid(r.rest.empty() && std::abs(total.kg-supplyKg)<1.e-5 && std::abs(total.joules-initialJ)<1.);
    return f;
}
} // namespace formations
