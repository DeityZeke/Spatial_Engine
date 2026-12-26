#include "combustion_air.hpp"
#include "changes.hpp"
#include <chrono>

namespace spatial {
namespace {
constexpr double dt=AirField::dt,cellVolume=.125,ambient=AirField::oxygen*cellVolume;
constexpr Vec axis[]={{.5,0,0},{0,.5,0},{0,0,.5}};
void require(bool ok) {
    if(!ok) throw std::invalid_argument("Invalid combustion air step");
}
// SharedAir's bounded world is nonnegative and at most 1024 tiles per axis.
unsigned key(Vec p) {
    return unsigned(2*p.x)|(unsigned(2*p.y)<<10)|(unsigned(2*p.z)<<20);
}
Vec centre(unsigned k) {
    return {.25+.5*(k&1023),.25+.5*((k>>10)&1023),.25+.5*(k>>20)};
}
SharedAir::Policy policy(SharedAir::Resolution movement,bool timings) {
    SharedAir::Policy p;
    p.pitch=.5;
    p.persistent=true;
    p.movement=movement;
    p.timings=timings;
    return p;
}
void accumulate(FuelUse &sum,const FuelUse &v) {
    sum.fuelKg+=v.fuelKg;
    sum.waterKg+=v.waterKg;
    sum.oxygenKg+=v.oxygenKg;
    sum.sootKg+=v.sootKg;
    sum.releasedJ+=v.releasedJ;
    sum.dryingJ+=v.dryingJ;
    sum.airJ+=v.airJ;
    sum.radiantJ+=v.radiantJ;
    sum.materialJ+=v.materialJ;
    require(std::isfinite(sum.releasedJ+sum.waterKg+sum.oxygenKg+sum.fuelKg));
}
}

void CombustionAir::Deficits::reset() {
    cells.clear();
    index.reset();
}
double CombustionAir::Deficits::get(unsigned k) const {
    auto i=index.find(k);
    return i==index.count?0:cells[i].missing;
}
void CombustionAir::Deficits::add(unsigned k,double v) {
    if(!v) return;
    auto i=index.insert(k);
    if(i==cells.size()) {
        if(i>=262144) throw std::length_error("Oxygen record budget");
        cells.push_back({k,0});
    }
    cells[i].missing+=v;
    require(v>0 && cells[i].missing<=ambient);
}
CombustionAir::CombustionAir(int width,int height,Box world,SharedAir::Resolution movement,bool timings):
    field(width,height,world,{},policy(movement,timings)) {}
size_t CombustionAir::light(Vec pos,double kg,double rate,FuelCharge charge) {
    require(field.world.contains(pos));
    fires.push_back({charge,charge.burner(pos,kg,rate)});
    return fires.size()-1;
}
void CombustionAir::relocate(size_t index,Vec position) {
    require(field.world.contains(position));
    fires.at(index).burner.position=position;
}
CombustionAir::Census CombustionAir::census(Box focus) const {
    Census c;
    c.recordBytes=field.values.size()*sizeof(SharedAir::Entry)+current.cells.size()*sizeof(Deficits::Cell);
    for(auto &r:field.regions) c.outsideRegions+=!overlaps(r.box,focus);
    for(auto &[k,v]:field.values) {
        Vec p{.5*k[0]+.25,.5*k[1]+.25,.5*k[2]+.25};
        double delta=std::abs(v.joules)/(AirField::capacity*cellVolume);
        c.heat+=v.joules!=0;
        c.soot+=v.smoke!=0;
        c.hot+=delta>field.policy.threshold;
        c.peakK=std::max(c.peakK,delta);
        if(!focus.contains(p)) {++c.outsideGas;c.outsideJ+=v.joules;c.outsideG+=v.smoke;}
        if(!field.operatorAt(p)) {++c.unprojectedGas;c.unprojectedJ+=v.joules;}
    }
    for(auto cell:current.cells) {
        Vec p=centre(cell.key);
        if(!focus.contains(p)) {++c.outsideOxygen;c.outsideDeficit+=cell.missing;}
        if(!field.operatorAt(p)) ++c.unprojectedOxygen;
    }
    return c;
}
double CombustionAir::oxygen(Vec p) const {
    require(field.world.contains(p));
    return (ambient-current.get(key(p)))/cellVolume;
}
double CombustionAir::deficit() const {
    double sum=0;
    for(auto c:current.cells) sum+=c.missing;
    return sum;
}

struct CombustionAir::Step final: SharedAir::Exchange {
    CombustionAir &owner;
    double wind;
    Work work;
    AirMaterials walls;
    Step(CombustionAir &a,double speed):owner(a),wind(speed) {}

    void transport(std::span<const SharedAir::Region> regions) {
        auto &out=owner.next;
        out.reset();
        for(auto cell:owner.current.cells) {
            Vec point=centre(cell.key);
            double spent=0;
            auto send=[&](int d,double velocity) {
                if(!velocity) return;
                double fraction=std::abs(velocity)*dt/.5;
                spent+=fraction;
                require(spent<=1);
                Vec dest=point+axis[d]*(velocity>0?1:-1);
                double amount=cell.missing*fraction;
                if(owner.field.world.contains(dest)) out.add(key(dest),amount);
                else work.exportedDeficit+=amount;
            };
            auto region=std::find_if(regions.begin(),regions.end(),
                                     [&](auto &r){return r.box.contains(point);});
            if(region==regions.end()) send(0,wind);
            else {
                auto &tile=SharedAir::tile(*region,point);
                for(int d=0;d<3;++d) {
                    if(tile.low[d]<0) send(d,tile.low[d]);
                    if(tile.high[d]>0) send(d,tile.high[d]);
                }
            }
            out.add(cell.key,cell.missing*(1-spent));
        }
    }
    std::span<const SharedAir::Deposit> stage(std::span<const SharedAir::Region> regions,
                                              const std::function<double(Vec)> &readJ) override {
        using Clock=std::chrono::steady_clock;
        bool profile=owner.field.policy.timings;
        auto start=profile?Clock::now():Clock::time_point{};
        transport(regions);
        if(profile) work.oxygenUs=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
        owner.pending=owner.fires;
        owner.deposits.clear();
        if(walls.layout) walls.exchangeFixed(readJ,[&](Vec p,double joules) {
            owner.deposits.push_back({p,{0,joules}});
        },profile?&work.films:nullptr);
        // Plan from starting concentrations and finite stocks. Allocate the
        // post-transport oxygen once per cell, proportionally to actual demand.
        auto &groups=owner.groups;
        groups.reset();
        owner.requests.clear();
        owner.demand.clear();
        for(auto &f:owner.pending) {
            auto &b=f.burner;
            auto burn=planBurn(b.model,owner.oxygen(b.position),b.on,b.fuel,dt);
            auto group=groups.insert(key(b.position));
            if(group==owner.demand.size()) owner.demand.push_back(0);
            owner.demand[group]+=burn.rate.oxygenRate;
            owner.requests.push_back({burn,group});
        }
        for(auto slot:groups.slots) if(slot.tag) {
            auto &rate=owner.demand[slot.ordinal];
            require(std::isfinite(rate));
            double limit=.95*(ambient-owner.next.get(slot.tag-1))/dt;
            if(rate>limit) {
                ++work.sharedLimits;
                rate=limit/rate;
            } else rate=1;
        }
        for(size_t i=0;i<owner.pending.size();++i) {
            auto &f=owner.pending[i];
            auto &b=f.burner;
            unsigned k=key(b.position);
            auto [burn,group]=owner.requests[i];
            double scale=owner.demand[group];
            if(scale<1) burn=planBurn(b.model,owner.oxygen(b.position),b.on,b.fuel,dt,
                                     scale*burn.rate.oxygenRate);
            f.intensity=burn.rate.intensity;
            f.last=f.charge.use(dt*burn.rate.watts);
            // Refuse stocks too large to record the debit at this rate.
            require(!f.last.airJ || burn.remainingJ<b.fuel);
            b.fuel=burn.remainingJ;
            accumulate(work.used,f.last);
            owner.next.add(k,f.last.oxygenKg/FuelCharge::oxygenKgPerM3);
            if(f.last.airJ) owner.deposits.push_back({b.position,{1000*f.last.sootKg,f.last.airJ}});
        }
        return owner.deposits;
    }
};

CombustionAir::Work CombustionAir::advance(double wind,std::shared_ptr<const AirPanels> panels,
                                           AirMaterials *materials) {
    Step step(*this,wind);
    if(materials) {
        require(materials->geometry==panels);
        step.walls=*materials;
        step.walls.receipt={};
    }
    step.work.air=field.advanceWith(dt,wind,std::move(panels),{},&step);
    // All fallible work precedes publication of the coupled result.
    static_assert(std::is_nothrow_move_assignable_v<AirMaterials>);
    if(materials) *materials=std::move(step.walls);
    fires.swap(pending);
    std::swap(current,next);
    if(next.cells.capacity()>std::max<size_t>(32,4*current.cells.size())) next={};
    return step.work;
}
} // namespace spatial
