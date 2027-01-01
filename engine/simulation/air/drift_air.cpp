#include "drift_air.hpp"
#include "property.hpp"

namespace spatial {
namespace {
constexpr size_t budget=262144;
void require(bool ok) {
    if(!ok) throw std::invalid_argument("Invalid drift air input");
}
void valid(Box box,Box world) {
    for(int i=0;i<3;++i) require(box.lo[i]>=world.lo[i] && box.hi[i]<=world.hi[i] &&
                                 box.hi[i]>box.lo[i]);
    require(volume(box)>0);
}
Vec edge(Vec point,int axis,double x) {
    if(axis==0) point.x=x;
    if(axis==1) point.y=x;
    if(axis==2) point.z=x;
    return point;
}
Box cell(const std::array<int,3> &k) {
    Vec lo{k[0]*.5,k[1]*.5,k[2]*.5};
    return {lo,lo+Vec{.5,.5,.5}};
}
SharedAir::Policy receiver(SharedAir::Resolution movement,bool timings) {
    SharedAir::Policy p;
    p.movement=movement;
    p.timings=timings;
    p.pitch=.5;
    p.persistent=true;
    p.limited=true;
    return p;
}
// Half-metre rasterization by volume. Assign roundoff to the largest
// contribution so an almost empty last slice never goes negative.
void raster(Box b,double grams,std::vector<SharedAir::Deposit> &out) {
    double size=volume(b),sum=0;
    size_t largest=out.size();
    for(int x=int(2*b.lo.x);x<2*b.hi.x;++x)
        for(int y=int(2*b.lo.y);y<2*b.hi.y;++y)
            for(int z=int(2*b.lo.z);z<2*b.hi.z;++z) {
                if(out.size()>=budget) throw std::length_error("Drift air handoff budget");
                Box tile=cell({x,y,z});
                double amount=grams*(volume(intersection(b,tile))/size);
                if(out.size()!=largest && amount>out[largest].amount.smoke) largest=out.size();
                out.push_back({tile.lo+Vec{.25,.25,.25},{amount,0}});
                sum+=amount;
            }
    require(largest<out.size());
    out[largest].amount.smoke+=grams-sum;
    require(out[largest].amount.smoke>=0);
}
}
DriftAir::DriftAir(int width,int height,Box world,SharedAir::Resolution movement,bool timings):
    grid(width,height,world,{},receiver(movement,timings)) {}

Box DriftAir::Parcel::bounds() const {
    Vec shift{offset,0,0};
    return {origin.lo+shift,origin.hi+shift};
}
void DriftAir::Parcel::translate(double dx) {
    // Keep displacement separate from the world position and compensate
    // the running sum across long sequences of fractional steps.
    if(dx==0) return;
    double delta=dx-correction;
    double next=offset+delta;
    correction=(next-offset)-delta;
    offset=next;
}
DriftAir::Parcel DriftAir::Parcel::clipped(Box b,double mass) const {
    // Keep unchanged faces anchored to their original coordinates. Resetting
    // displacement on every cut can strand a thin tail at an exact crossing.
    auto current=bounds();
    b.lo.x=b.lo.x==current.lo.x?origin.lo.x:b.lo.x-offset;
    b.hi.x=b.hi.x==current.hi.x?origin.hi.x:b.hi.x-offset;
    require(volume(b)>0);
    return {b,mass,offset,correction};
}
void DriftAir::release(Box b,double grams) {
    valid(b,grid.world);
    require(grams>0 && std::isfinite(grams/volume(b)));
    if(parcels.size()>=budget) throw std::length_error("Drift air support budget");
    parcels.push_back({b,grams});
}

double DriftAir::resolve(std::span<const Box> projections,std::vector<Deposit> &out) {
    double total=0;
    for(auto region:projections) {
        // Cutting the six faces in turn produces disjoint residual slabs.
        // No subdivision occurs on the long, uninterrupted part of a path.
        size_t n=staged.size();
        for(size_t i=0;i<n;++i) {
            auto p=staged[i];
            if(!p.grams) continue;
            auto box=p.bounds(),hit=intersection(box,region);
            if(volume(hit)==0) continue;
            staged[i].grams=0;
            auto split=[&](int d,double cut,bool lower) {
                double l=box.lo[d],h=box.hi[d];
                if(cut<=l || cut>=h) return;
                Box slab=box;
                if(lower) {
                    slab.hi=edge(slab.hi,d,cut);
                    box.lo=edge(box.lo,d,cut);
                } else {
                    slab.lo=edge(slab.lo,d,cut);
                    box.hi=edge(box.hi,d,cut);
                }
                double mass=p.grams*((lower?cut-l:h-cut)/(h-l));
                p.grams-=mass;
                if(staged.size()>=budget) throw std::length_error("Drift air split budget");
                staged.push_back(p.clipped(slab,mass));
            };
            for(int d=0;d<3;++d) {
                split(d,hit.lo[d],true);
                split(d,hit.hi[d],false);
            }
            raster(hit,p.grams,out);
            total+=p.grams;
        }
        std::erase_if(staged,[](auto &p){return p.grams==0;});
    }
    return total;
}

// A new wall or thermal region can cover tracer before the step. Add
// these contributions to the beginning-of-step donors on a private copy.
void DriftAir::insert(SharedAir &proposal) const {
    proposal.cache.reset();
    auto &v=proposal.values;
    for(auto &s:before) v.emplace_back(proposal.address(s.point),s.amount);
    std::stable_sort(v.begin(),v.end(),[](auto &a,auto &b){return a.first<b.first;});
    size_t count=0;
    for(auto &e:v) {
        if(count && v[count-1].first==e.first) {
            auto &m=v[count-1].second.smoke;
            m+=e.second.smoke;
            require(std::isfinite(m));
        } else v[count++]=e;
    }
    if(count>budget) throw std::length_error("Drift air inventory budget");
    v.resize(count);
}

DriftAir::Work DriftAir::advance(double seconds,double speed,std::shared_ptr<const AirPanels> panels,
                                 std::span<const Deposit> deposits) {
    require(seconds>0 && std::isfinite(seconds) && std::abs(speed)<=1);
    Work work;
    if(parcels.empty()) {
        work.numerical=grid.advance(seconds,speed,std::move(panels),deposits);
        return work;
    }
    // Fixed pitch, zero hold. Smoke cannot change the support plan.
    auto boxes=grid.supports(panels.get());
    double dx=seconds*speed;
    // The incoming slice may enter only the first numerical cell.
    if(!boxes.empty() || grid.records()) require(std::abs(dx)<=.5);
    staged=parcels;
    before.clear();
    after.clear();
    work.beforeG=resolve(boxes,before);
    for(auto &p:staged) {
        p.translate(dx);
        auto b=p.bounds();
        if(b.lo.x>=grid.world.lo.x && b.hi.x<=grid.world.hi.x) continue;
        auto kept=intersection(b,grid.world);
        double mass=p.grams*(volume(kept)/volume(p.origin));
        mass=std::min(mass,p.grams);
        work.driftExportG+=p.grams-mass;
        if(mass>0) p=p.clipped(kept,mass);
        else p.grams=0;
    }
    std::erase_if(staged,[](auto &p){return p.grams==0;});
    work.crossedG=resolve(boxes,after);
    work.slices=before.size()+after.size();
    require(std::isfinite(work.beforeG+work.crossedG+work.driftExportG));
    after.insert(after.end(),deposits.begin(),deposits.end());
    if(!before.empty()) {
        auto proposal=grid;
        insert(proposal);
        work.numerical=proposal.advance(seconds,speed,std::move(panels),after);
        grid=std::move(proposal);
    } else if(!boxes.empty() || grid.records() || !grid.regions.empty() || !after.empty()) {
        work.numerical=grid.advance(seconds,speed,std::move(panels),after);
    } else {
        grid.wind=speed;
        grid.geometry=std::move(panels);
    }
    parcels.swap(staged);
    staged.clear();
    before.clear();
    after.clear();
    return work;
}

DriftAir::Contents DriftAir::inventory() const {
    auto result=grid.inventory();
    for(auto &p:parcels) result.smoke+=p.grams;
    return result;
}
DriftAir::Contents DriftAir::inventory(Box b) const {
    valid(b,grid.world);
    Contents result;
    for(auto &p:parcels)
        result.smoke+=p.grams*(volume(intersection(b,p.bounds()))/volume(p.origin));
    for(auto &[key,v]:grid.values) {
        double share=8*volume(intersection(b,cell(key)));
        result.smoke+=share*v.smoke;
        result.joules+=share*v.joules;
    }
    return result;
}
double DriftAir::density(Vec point) const {
    double value=8*grid.at(point).smoke;
    for(auto &p:parcels) if(p.bounds().contains(point)) value+=p.grams/volume(p.origin);
    return value;
}
DriftAir::Moments DriftAir::moments() const {
    Moments m;
    double variance=0;
    auto include=[&](Box b,double grams) {
        if(!grams) return;
        double width=b.hi.x-b.lo.x;
        double delta=b.lo.x+.5*width-m.centreX;
        double old=m.smoke;
        m.smoke+=grams;
        m.centreX+=delta*(grams/m.smoke);
        variance+=grams*(width*width/12+delta*delta*(old/m.smoke));
    };
    for(auto &p:parcels) include(p.bounds(),p.grams);
    for(auto &[key,v]:grid.values) include(cell(key),v.smoke);
    if(m.smoke) m.sigmaX=std::sqrt(variance/m.smoke);
    return m;
}
} // namespace spatial
