#include "buoyancy.hpp"
#include "checkpoint.hpp"
#include "compound_mass.hpp"
#include <numeric>

namespace spatial {
namespace {
void require(bool ok) {
    if(!ok) throw std::invalid_argument("invalid upright displacement experiment");
}
void credit(Liquid &stored,Liquid extra) {
    double prior=stored.kg;
    stored.add(extra);
    require(!prior || !extra.kg || stored.kg>std::max(prior,extra.kg));
}
}

Buoyancy::Buoyancy(Box tank,MaterialAssembly stock,Liquid initial)
    :bounds(tank),pool({tank},gravity),body(std::move(stock)) {
    const auto &part=body.solid();
    auto pose=part.body.pose();
    require(!body.piece() && pose.x==Rigid{}.x && pose.y==Rigid{}.y && pose.z==Rigid{}.z);
    mass=mechanics::compoundMass(body,part.body.field().domain).kg;
    area=(tank.hi.x-tank.lo.x)*(tank.hi.z-tank.lo.z);
    // Build a cross-section curve only when the geometry changes. A
    // vertical translation never changes its local displacement profile.
    std::map<double,double> edges;
    for(auto [box,source]:part.fragments) {
        auto lo=pose.point(box.lo),hi=pose.point(box.hi);
        require(lo.x>tank.lo.x && hi.x<tank.hi.x && lo.z>tank.lo.z && hi.z<tank.hi.z);
        double section=(box.hi.x-box.lo.x)*(box.hi.z-box.lo.z);
        edges[box.lo.y]+=section;
        edges[box.hi.y]-=section;
    }
    base=edges.begin()->first;
    double prior=base,volume=0,areaWet=0;
    for(auto [elevation,change]:edges) {
        volume+=(elevation-prior)*areaWet;
        prior=elevation;
        areaWet+=change;
        require(areaWet>=0 && areaWet<area);
        profile.push_back({elevation-base,volume,areaWet});
    }
    require(bottom()>=tank.lo.y && areaWet==0 && volume>0 &&
            std::isfinite(volume*rho*gravity/mass) && std::isfinite(mass*gravity));
    pour(initial);
}

double Buoyancy::submerged(double depth) const {
    if(depth<=0) return 0;
    auto end=std::upper_bound(profile.begin(),profile.end(),depth,
                              [](double y,Band b){return y<b.height;});
    const auto &b=*std::prev(end);
    return b.volume+b.section*(depth-b.height);
}
Buoyancy::Surface Buoyancy::surface(double y) const {
    // Invert A*d - V(d) at this body elevation, with d measured upward
    // from the material bottom. Each open band has positive free area.
    double target=m3()-area*(y-bounds.lo.y);
    if(target<=0) return {pool.level(),0};
    auto end=std::upper_bound(profile.begin(),profile.end(),target,
        [&](double value,Band b){return value<area*b.height-b.volume;});
    const auto &b=*std::prev(end);
    double depth=b.height+(target-(area*b.height-b.volume))/(area-b.section);
    double h=std::min(y+depth,bounds.hi.y);
    return {h,submerged(h-y)};
}

double Buoyancy::capacityKg(double y) const {
    return pool.capacityKg()-rho*submerged(bounds.hi.y-y);
}
void Buoyancy::pour(Liquid batch) {
    auto staged=pool;
    auto out=spilled;
    double free=capacityKg(bottom())-inventory().kg;
    auto accepted=batch.take(std::min(free,batch.kg));
    credit(out,batch);
    staged.pour(accepted);
    require(!accepted.kg);
    pool=std::move(staged);
    spilled=out;
}
Liquid Buoyancy::drain(double kg) {
    Liquid out;
    pool.drain(kg,out);
    return out;
}
void Buoyancy::replace(MaterialAssembly replacement) {
    require(replacement.solid().body.field().domain>body.highWater());
    Buoyancy next(bounds,std::move(replacement),inventory());
    require(next.bottom()==bottom());
    credit(next.spilled,spilled);
    next.ticks=ticks;
    next.velocity=velocity;
    *this=std::move(next);
}
void Buoyancy::move(double y,double speed) {
    require(y>=bounds.lo.y && std::isfinite(y+speed));
    if(y!=bottom()) {
        auto &part=body.solid().body;
        auto pose=part.pose();
        pose.origin.y=y-base;
        y=base+pose.origin.y;
        require(y>=bounds.lo.y);
        // Stage rare overflows before publishing the material pose. For
        // fixed inventory only MaterialAssembly::place can fail.
        double excess=inventory().kg-capacityKg(y);
        if(excess>0) {
            auto staged=pool;
            auto out=spilled;
            staged.drain(excess,out);
            body.place(part.field().domain,pose);
            pool=std::move(staged);
            spilled=out;
        } else {
            body.place(part.field().domain,pose);
        }
    }
    velocity=speed;
}
void Buoyancy::depress(double distance) {
    require(distance>=0 && std::isfinite(distance));
    move(std::max(bounds.lo.y,bottom()-distance),0);
}
bool Buoyancy::resting() const {
    if(velocity!=0) return false;
    double a=liftN()/mass-gravity;
    return std::abs(a)<1e-10 || (grounded() && a<=0);
}
void Buoyancy::advance() {
    require(ticks!=std::numeric_limits<std::uint64_t>::max());
    if(!resting()) {
        // Implicit midpoint along a frictionless vertical guide. The
        // linear dashpot acts only on wet material. Hold its coefficient
        // constant during the solve to keep the residual monotonic.
        const double y=bottom(),half=.5*dt;
        double drag=3*std::min(1.,2*displacedM3()/profile.back().volume);
        auto midpoint=[&](double volume) {
            return (velocity+half*gravity*(volume*rho/mass-1))/(1+half*drag);
        };
        double lo=midpoint(0),hi=midpoint(profile.back().volume);
        for(int i=0;i<54;++i) {
            double v=std::midpoint(lo,hi);
            if(v==lo || v==hi) break;
            double target=midpoint(surface(std::max(bounds.lo.y,y+half*v)).displaced);
            if(v==target) {lo=hi=v;break;}
            if(v<target) lo=v;
            else hi=v;
        }
        double mid=std::midpoint(lo,hi);
        double next=y+dt*mid,speed=2*mid-velocity;
        if(next<=bounds.lo.y) {next=bounds.lo.y; speed=0;}
        if(std::abs(speed)<1e-10 &&
           std::abs(surface(next).displaced*rho/mass-1)*gravity<1e-10) speed=0;
        move(next,speed);
    }
    ++ticks;
}

save::Bytes Buoyancy::checkpoint() const {
    records::Writer w;
    w.put(0x31594f42); // BOY1
    w.box(bounds);
    w.real(velocity);
    for(auto batch:{inventory(),spilled}) {
        w.real(batch.kg);
        w.real(batch.joules);
    }
    return MaterialCheckpoint{body,ticks,std::move(w.data)}.encode();
}
Buoyancy Buoyancy::restore(records::View bytes) {
    auto record=MaterialCheckpoint::decode(bytes);
    records::Reader r{record.application};
    records::valid(r.get()==0x31594f42);
    auto tank=r.box();
    double speed=r.real();
    Liquid batch{r.real(),r.real()},out{r.real(),r.real()};
    out.validate();
    records::valid(r.rest.empty() && record.ticks<std::numeric_limits<std::uint64_t>::max());
    Buoyancy result(tank,std::move(record.material),batch);
    records::valid(!result.spilled.kg && !(result.grounded() && speed<0));
    result.spilled=out;
    result.velocity=speed;
    result.ticks=record.ticks;
    return result;
}
} // namespace spatial
