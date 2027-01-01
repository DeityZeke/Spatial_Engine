#include "stations.hpp"
#include "block_lab.hpp"
#include "draft_site.hpp"
#include "gear_lab.hpp"
#include "heat_lab.hpp"
#include "impact_lab.hpp"
#include "lever_lab.hpp"
#include "mechanical_lab.hpp"
#include "mill_lab.hpp"
#include "natural_lab.hpp"
#include "peg_lab.hpp"
#include "pendulum.hpp"
#include "pipe_lab.hpp"
#include "replay_station.hpp"
#include "sluice_lab.hpp"
#include "spill_lab.hpp"
#include "suspensions.hpp"
#include "traction_lab.hpp"
#include "train_lab.hpp"
#include "wheel_lab.hpp"
#include "yaw_lab.hpp"
#include <algorithm>
#include <cstdio>
#include <variant>

namespace clearing::shared {
namespace {
using records::valid;
using Pendulum=mechanics::Pendulum;
using Values=decltype(Measurement::values);

// The local cab uses the original enclosure builder, measured apertures,
// finite stove and layered air owner. Only the boundary is derived.
struct Cabin {
    World world;
    Openings air;
    explicit Cabin(World w):world(std::move(w)),air(build(Style::grid,world).air) {}
    void advance() {world.tick(air);}
    save::Bytes checkpoint() const {return world.saveCabin();}
    static Cabin restore(records::View data) {
        return Cabin(World::loadCabin(data,Walker{}.eye,Style::grid));
    }
    bool key(int key) {
        using enum clearing::Action;
        switch(key) {
        case 'F':world.apply(fire);break;
        case 'G':return world.refuel();
        case 'O':world.apply(door);break;
        case 'T':world.apply(flue);break;
        case 'I':world.stove->secondary=!world.stove->secondary;break;
        case 'V':return world.stove->pour();
        case 'R':world.apply(rain);break;
        default:return false;
        }
        air=build(Style::grid,world).air;
        return true;
    }
};
using Model=std::variant<WheelLab,SluiceLab,LeverLab,PipeLab,SpillLab,NaturalLab,ImpactLab,BlockLab,
                         TractionLab,MechanicalLab,GearLab,TrainLab,PegLab,YawLab,MillLab,Pendulum,
                         HeatLab,DraftSite,Cabin,ReplayStation>;

Model construct(Trial id) {
    using enum Trial;
    switch(id) {
    case wheel:return WheelLab(2,{180,240});
    case feedback:return WheelLab(6);
    case governor:return WheelLab(10);
    case gate:return SluiceLab(1);
    case winch:return SluiceLab(8);
    case leverWater:return LeverLab(10);
    case spill:return SpillLab(1);
    case pipe:return PipeLab(2);
    case valley:return NaturalLab{};
    case flume:case tank:case pool:case timber: {
        NaturalLab n;
        n.key('6'+int(id)-int(flume));
        return n;
    }
    case beam:return ImpactLab(10);
    case shelf:return BlockLab(5);
    case traction:return TractionLab(2);
    case impact:return ImpactLab(1);
    case stack:return ImpactLab(6);
    case columns:return ImpactLab(7);
    case ramp:return ImpactLab(8);
    case rolling:return ImpactLab(9);
    case shaft:return MechanicalLab{};
    case pair:return GearLab(1,false);
    case teeth:return GearLab(1,true);
    case train:return TrainLab(3);
    case pegs:return PegLab(2);
    case crossed:return PegLab(2,true);
    case lever:return LeverLab(1);
    case pendulum:return Pendulum({1.,1.,.2,9.81,.035},.6);
    case lightBob:return content::hang(content::shortWood);
    case heavyBob:return content::hang(content::longIron);
    case sails:return PegLab(2,true,true);
    case yaw:return YawLab(2);
    case mill:return MillLab(2);
    case air:return DraftSite(true,Style::grid,LabModels::all);
    case heat:return HeatLab(Style::grid);
    case forge:case range: {
        World w;
        w.stove.emplace(id==forge,id==range);
        w.apply(clearing::Action::fire);
        return Cabin(std::move(w));
    }
    default:return ReplayStation(id);
    }
}

save::Bytes snapshot(const Model &model) {
    return std::visit([](const auto &lab) {
        if constexpr(requires {lab.saveState();})return lab.saveState();
        else return lab.checkpoint();
    },model);
}
Model decode(Trial id,records::View bytes) {
    auto lab=construct(id);
    return std::visit([&]<class T>(T &item)->Model {
        if constexpr(std::is_same_v<T,HeatLab>)return T::restore(Style::grid,bytes);
        else if constexpr(std::is_same_v<T,DraftSite>) {
            item.restore(bytes);
            valid(item.extra && item.trial && item.wood);
            return std::move(item);
        } else if constexpr(std::is_same_v<T,ReplayStation>)return T::restore(id,bytes);
        else {
            auto loaded=T::restore(bytes);
            // A valid checkpoint for another kit cannot silently substitute
            // its physical meaning at this address.
            if constexpr(std::is_same_v<T,Cabin>) {
                valid(loaded.world.range()==item.world.range() &&
                      loaded.world.stove->forge()==item.world.stove->forge());
            } else if constexpr(std::is_same_v<T,NaturalLab>) {
                valid(bool(loaded.tank())==bool(item.tank()) && bool(loaded.tail())==bool(item.tail()) &&
                      bool(loaded.beam())==bool(item.beam()) && bool(loaded.reach())==bool(item.reach()));
            } else if constexpr(std::is_same_v<T,Pendulum>) {
                // PND1 stores the suspension and its release in the first
                // six reals. A content change needs a new blueprint ID.
                const auto expected=item.checkpoint();
                valid(std::equal(expected.begin(),expected.begin()+4+6*8,bytes.begin()));
            } else if constexpr(std::is_same_v<T,GearLab>)valid(bool(loaded.solver())==bool(item.solver()));
            else if constexpr(std::is_same_v<T,PegLab>) {
                valid(loaded.perpendicular()==item.perpendicular() && bool(loaded.field())==bool(item.field()));
            } else if constexpr(requires {item.name();})valid(std::string_view(loaded.name())==item.name());
            return loaded;
        }
    },lab);
}

bool control(Model &model,int key) {
    return std::visit([&]<class T>(T &lab)->bool {
        if constexpr(std::is_same_v<T,Pendulum>)lab.impulse(key=='J'?-.2:.2);
        else if constexpr(std::is_same_v<T,HeatLab>) {
            if(key=='F') {lab.pulse=80;lab.cooling=false;}
            if(key=='C') {lab.pulse=0;lab.cooling=!lab.cooling;}
            if(key=='X')lab.toggleCut();
            if(key=='B')return lab.divide();
        } else if constexpr(std::is_same_v<T,DraftSite>) {
            if(key=='F')return lab.toggleFire();
            if(key=='B')lab.swapBundle();
            if(key=='X')return lab.toggle();
            if(key=='R')lab.setWind(lab.air.wind>0?-1.:lab.air.wind<0?0.:1.);
        } else if constexpr(std::is_same_v<T,ReplayStation> || std::is_same_v<T,Cabin>)return lab.key(key);
        else {
            // The server admits only typed controls in the station definition.
            // Keep flight keys free. Space starts/stops the station clock.
            if(key=='V')key=' ';
            if constexpr(std::is_same_v<T,WheelLab>) {
                if(!lab.governorLab() && (key=='J' || key=='K'))key=key=='J'?'A':'D';
            }
            if constexpr(std::is_same_v<T,PipeLab> || std::is_same_v<T,LeverLab> ||
                         std::is_same_v<T,SpillLab> || std::is_same_v<T,NaturalLab> ||
                         std::is_same_v<T,TractionLab> || std::is_same_v<T,BlockLab>) {
                if(key=='J' || key=='K')key=key=='J'?'A':'D';
                if(key=='O')key='E';
            }
            lab.key(key);
        }
        return true;
    },model);
}
template<class T> bool finished(const T &lab) {
    if constexpr(std::is_same_v<T,ImpactLab>)return lab.resting();
    else if constexpr(std::is_same_v<T,NaturalLab>)return lab.beam() && lab.beam()->finished();
    else if constexpr(std::is_same_v<T,ReplayStation>)return lab.complete();
    else return false;
}
bool complete(const Model &model) {
    return std::visit([](const auto &lab){return finished(lab);},model);
}
constexpr bool airDue(std::uint64_t steps) {
    static_assert(AirField::dt==3*World::step);
    return steps%3==0;
}
template<class T> void advanceOwner(T &lab,std::uint64_t steps) {
    if constexpr(std::is_same_v<T,Pendulum>)lab.advance(World::step);
    else if constexpr(std::is_same_v<T,HeatLab>)lab.tick();
    else if constexpr(std::is_same_v<T,DraftSite>) {
        if(airDue(steps))lab.step();
    } else lab.advance();
}

Values sample(const WheelLab &lab) {
    auto &w=lab.body();
    return {w.angle(),w.speed(),w.tank(0).kg,w.tank(1).kg,w.transit().water.kg,w.gate().lift(),
            w.shaftWork(),w.gate().rate()};
}
Values sample(const SluiceLab &lab) {
    auto &g=lab.body();
    return {g.water(0).kg,g.water(1).kg,g.lift(),g.rate(),g.normal(),g.drive().counterKg,
            lab.shaft()?lab.shaft()->angle():0.,lab.shaft()?lab.shaft()->inputTorque():0.};
}
Values sample(const LeverLab &lab) {
    auto &b=lab.body();
    return {b.state().angle,b.state().omega,b.loads().left,b.loads().right,b.drive(),b.kinetic(),
            lab.line()?lab.line()->rate():0.,lab.line()?lab.line()->opening():0.};
}
Values sample(const PipeLab &lab) {
    auto &w=lab.body();
    return {w.tank(0).water.kg,w.tank(1).water.kg,w.head(),w.rate(),w.opening(),lab.spill().kg,
            w.tank(1).water.kg?w.tank(1).water.joules/w.tank(1).water.kg/WaterPool::specificHeat:0.,
            double(w.broken())};
}
Values sample(const SpillLab &lab) {
    auto s=lab.measure();
    return {s.left,s.right,s.upper,s.flight,lab.body().tank().water.kg,lab.body().overflow().kg};
}
Values sample(const NaturalLab &lab) {
    if(auto *b=lab.beam()) {
        auto &c=b->water().channel();
        return {b->motion().centre(b->id).x,b->yaw(),b->motion().velocity(b->id).x,b->draft(),
                b->blocked(),c.discharge(b->face-1),double(b->boom()),b->pushN()};
    }
    if(auto *t=lab.tank()) {
        const auto &r=t->rig;
        return {r.level(),r.bottom(),r.draft(),r.speed(),r.displacedM3(),r.m3(),r.kg(),r.spillM3()};
    }
    if(auto *t=lab.tail()) {
        auto &w=t->water;
        return {w.channel().level(Tailwater::length-1),w.pool().level(),w.discharge(),w.m3(),
                w.pool().inventory().kg*.001,w.temperature(),w.overflow().kg*.001};
    }
    if(auto *r=lab.reach()) {
        auto &w=r->water;
        return {w.depth(Reach::gate-1),w.depth(Reach::gate),w.discharge(Reach::gate-1),
                w.m3(),w.momentum(),w.gateForce(),double(r->closed())};
    }
    auto &v=lab.body();
    auto &w=v.water;
    return {w.level(Valley::source),w.level(Valley::lake),w.transitM3(),w.m3(),
            double(v.dammed()),double(v.diverted()),double(v.excavated()),double(v.raised())};
}
Values sample(const ImpactLab &lab) {
    if(auto &bar=lab.moving()) {
        auto &m=bar->motion();
        auto a=m.centre(1),b=m.centre(bar->split()?2:1);
        return {a.x,a.y,b.x,b.y,m.yawRate(1),m.kinetic(),double(bar->split()),double(bar->supported())};
    }
    auto &a=lab.bodies().at(lab.selected());
    auto &b=lab.bodies().front();
    return {a.pose.origin.x,a.pose.origin.y,b.pose.origin.x,b.pose.origin.y,length(a.velocity),
            double(lab.hits()),lab.lossJ(),double(lab.latestWake())};
}
Values sample(const BlockLab &lab) {
    auto bodies=lab.body().bodies();
    const auto &a=bodies[0],&b=bodies[1];
    return {a.centre.x,a.centre.y,b.centre.x,b.centre.y,a.force.x,length(a.velocity),
            lab.body().track().grip,bodies.back().centre.z};
}
Values sample(const TractionLab &lab) {
    auto &a=lab.lane(0).body(),&b=lab.lane(1).body();
    return {a.x,a.angle,b.x,b.angle,a.vx,b.vx,a.slip(),b.slip()};
}
Values sample(const MechanicalLab &lab) {
    auto m=lab.read();auto &b=lab.body();
    return {m.radians,m.omega,m.energy(b.properties().inertia),m.useful,m.brakeHeat,
            b.settings().drive,b.settings().load,b.settings().brake};
}
Values sample(const GearLab &lab) {
    auto p=lab.read();
    return {p.a.radians,p.angleB,p.a.omega,p.speedB,double(p.engaged),
            double(lab.solver() && lab.solver()->adaptiveEnabled())};
}
Values sample(const TrainLab &lab) {
    auto p=lab.body().accepted();
    return {p.angle.x,p.angle.y,p.angle.z,p.speed.x,p.speed.y,p.speed.z,lab.settings().brake};
}
Values sample(const PegLab &lab) {
    auto p=lab.body().accepted();
    return {p.angle.x,p.angle.z,p.speed.x,p.speed.z,lab.settings().brake,lab.settings().load};
}
Values sample(const YawLab &lab) {
    auto &p=lab.body().accepted();
    return {p.carrier.radians,p.child.radians,p.carrier.speed,p.child.speed,double(lab.heading()),
            double(lab.speed()),lab.error()};
}
Values sample(const MillLab &lab) {
    auto p=lab.body().accepted();
    return {p.angle.x,p.angle.z,p.speed.x,p.speed.z,double(lab.speed()),lab.settings().brake,lab.settings().load,
            double(lab.body().retained())};
}
Values sample(const Pendulum &lab) {
    return {lab.radians(),lab.omega(),lab.energy(),lab.bearingHeat(),lab.externalWork(),lab.residual()};
}
Values sample(const DraftSite &lab) {
    const auto &source=lab.fire();
    auto a=lab.air.at(source.position),b=lab.trial->field.at(source.position),c=lab.extra->at(source.position);
    return {a.degrees,b.degrees,c.degrees,a.oxygen*100,b.oxygen*100,c.oxygen*100,
            lab.extra->gas.air().inventory().smoke*1000,lab.air.wind};
}
Values sample(const HeatLab &lab) {
    auto budget=lab.material.budget();
    const auto &body=lab.piece()?lab.piece()->body:lab.body();
    double peak=20;
    for(const auto &r:body.field().regions)peak=std::max(peak,body.degrees(r.value));
    return {peak,budget.stored/1000.,budget.supplied/1000.,budget.exported/1000.,
            double(lab.slots.size()),double(body.field().regions.size()),double(lab.pulse),double(lab.cooling)};
}
Values sample(const Cabin &lab) {
    const auto &w=lab.world;
    auto &a=w.airState.room;
    return {w.stove->temperature(Hearth::plate),a.mean(),w.fuelJ()/1000.,a.low.oxygenFraction*100,
            w.stove->water().kg,w.firePower(lab.air)*World::fullWatts*.001,double(w.damper),double(w.opened)};
}
Values sample(const ReplayStation &lab) {return lab.sample();}
Values checkedSample(const auto &lab) {
    auto values=sample(lab);
    for(double x:values)valid(std::isfinite(x));
    return values;
}
} // namespace

struct Laboratory::State {
    Model model;
    Measurement sample;
    explicit State(Model m):model(std::move(m)) {measure();}
    void measure() {
        sample.values=std::visit([](const auto &item){return checkedSample(item);},model);
    }
    void advanceStaged() {
        std::visit([&]<class T>(T &owner){
            if constexpr(std::is_same_v<T,ReplayStation>) {
                valid(owner.transition(0,sample));
            } else {
                // An inert interval changes only the relevant clocks.
                // Both branches are nonthrowing and keep the measured values.
                const auto steps=sample.steps+1;
                if constexpr(std::is_same_v<T,DraftSite>) {
                    if(!airDue(steps)){sample.steps=steps;return;}
                } else if constexpr(std::is_same_v<T,HeatLab>) {
                    if(owner.consumeIdleTick()){sample.steps=steps;return;}
                }
                // Stage only this type. Even a self-validating solver can be
                // followed by a failed readout, so retain the old owner until
                // every check, including completion, has succeeded.
                T next(owner);
                advanceOwner(next,steps);
                auto values=checkedSample(next);
                bool running=!finished(next);
                static_assert(std::is_nothrow_move_assignable_v<T>);
                owner=std::move(next);
                sample={values,steps,running,false};
            }
        },model);
    }
    // Some event-scheduled owners include retained execution state whose
    // cache identity would change on copy. Keep it live in this single
    // writer. On refusal restore the previous bounded input recipe.
    bool replay(Trial id,int key=0) {
        auto &trial=std::get<ReplayStation>(model);
        auto before=trial.checkpoint();
        try {
            if(key)valid(trial.key(key));
            else trial.advance();
            measure();
            sample.steps=trial.steps();
            if(trial.complete())sample.running=false;
            return true;
        } catch(const std::exception &) {
            trial=ReplayStation::restore(id,before);
            return false;
        }
    }
};
Laboratory::Laboratory():Laboratory(Advancement::staged) {}
Laboratory::Laboratory(Advancement mode):advancement(mode) {running.reserve(stations.size());}
Laboratory::~Laboratory()=default;
Measurement Laboratory::inspect(unsigned i) const {
    if(active.at(i))return active[i]->sample;
    if(!initial[i])initial[i]=State(construct(stations[i].id)).sample;
    return *initial[i];
}
bool Laboratory::operate(unsigned i,unsigned key) {
    if(i>=stations.size() || key>127)return false;
    auto &owner=active[i];
    if(!key) {
        owner.reset();
        std::erase(running,i);
        return true;
    }
    if(key!=' ' && stations[i].keys.find(char(key))==std::string_view::npos)return false;
    try {
        if(owner) {
            if(owner->sample.failed)return false;
            if(key==' ') {
                if(complete(owner->model))return false;
                if(owner->sample.running)std::erase(running,i);
                else running.push_back(i);
                owner->sample.running=!owner->sample.running;
                return true;
            }
            if(auto *p=std::get_if<ReplayStation>(&owner->model)) {
                if(advancement==Advancement::reviewed)return owner->replay(stations[i].id,int(key));
                return p->transition(int(key),owner->sample);
            }
        }
        auto staged=owner?std::make_unique<State>(*owner):std::make_unique<State>(construct(stations[i].id));
        if(key==' ') {
            if(complete(staged->model))return false;
            staged->sample.running=true;
            running.push_back(i);
        } else {
            const auto previous=snapshot(staged->model);
            if(!control(staged->model,int(key)) || previous==snapshot(staged->model))return false;
            staged->measure();
        }
        owner.swap(staged);
        return true;
    } catch(const std::exception &) {return false;}
}
void Laboratory::advance() {
    std::erase_if(running,[&](unsigned i) {
        auto &owner=active[i];
        try {
            if(advancement==Advancement::staged) {
                owner->advanceStaged();
                return !owner->sample.running;
            }
            if(std::holds_alternative<ReplayStation>(owner->model)) {
                valid(owner->replay(stations[i].id));
                return !owner->sample.running;
            }
            auto staged=std::make_unique<State>(*owner);
            ++staged->sample.steps;
            std::visit([&](auto &item){advanceOwner(item,staged->sample.steps);},staged->model);
            staged->measure();
            if(complete(staged->model))staged->sample.running=false;
            owner.swap(staged);
        } catch(const std::exception &) {
            // Retain the last fully accepted interval. Require explicit reset.
            owner->sample.running=false;
            owner->sample.failed=true;
        }
        return !owner->sample.running;
    });
}
bool Laboratory::empty() const {
    return std::none_of(active.begin(),active.end(),[](const auto &p){return bool(p);});
}
void Laboratory::write(records::Writer &w) const {
    w.put(1); // persistent station blueprint version
    w.put(unsigned(std::count_if(active.begin(),active.end(),[](const auto &p){return bool(p);})));
    for(unsigned i=0;i<stations.size();++i)if(auto &p=active[i]) {
        w.put(unsigned(stations[i].id));
        w.wide(p->sample.steps);
        w.put(p->sample.running);w.put(p->sample.failed);
        auto bytes=snapshot(p->model);
        valid(bytes.size()<=save::maxBytes);
        w.put(unsigned(bytes.size()));
        w.data.insert(w.data.end(),bytes.begin(),bytes.end());
    }
}
void Laboratory::restore(records::Reader &r) {
    valid(r.get()==1);
    auto count=r.get();
    valid(count && count<=stations.size());
    Laboratory staged;
    while(count--) {
        auto id=Trial(r.get());
        auto it=std::ranges::find(stations,id,&Station::id);
        valid(it!=stations.end());
        auto i=unsigned(it-stations.begin());
        valid(!staged.active[i]);
        auto steps=r.wide();
        auto run=r.get(),failed=r.get(),n=r.get();
        valid(run<=1 && failed<=1 && !(run && failed) && n && n<=save::maxBytes && steps<(1ull<<52));
        auto p=std::make_unique<State>(decode(id,r.take(n)));
        if(auto *q=std::get_if<ReplayStation>(&p->model))valid(q->steps()==steps);
        p->sample.steps=steps;
        p->sample.running=bool(run);
        p->sample.failed=bool(failed);
        if(run) {
            valid(!complete(p->model));
            staged.running.push_back(i);
        }
        staged.active[i]=std::move(p);
    }
    active.swap(staged.active);
    running.swap(staged.running);
}
Readings readingsFor(unsigned index,const Measurement &s) {
    Readings lines;
    auto format=[](const char *fmt,auto...args) {
        char text[96]{};
        std::snprintf(text,sizeof(text),fmt,args...);
        return std::string(text);
    };
    const auto &station=stations.at(index);
    lines[0]=format("%s    /    %.2f s    /    Site %d, %d",s.failed?"Solver stopped - reset":
                    s.running?"Armed":"Held",s.steps/60.,station.x,station.z);
    const auto &[a,b,c,d,e,f,g,h]=s.values;
    auto &first=lines[1],&second=lines[2];
    using enum Trial;
    switch(station.id) {
    case wheel:case feedback:case governor:
        first=format("%.2f rad/s    Gate %.3f m    %+.2f kg/s    Work %.2f J",b,f,h,g);
        second=format("Stores %.2f + %.2f kg    In flight %.3f kg",c,d,e);
        break;
    case gate:case winch:
        first=format("Stores %.2f + %.2f kg    Lift %.3f m    %+.2f kg/s",a,b,c,d);
        second=format("Thrust %.2f N    Weight %.0f kg    Drive %.1f Nm",e,f,h);
        break;
    case lever:case leverWater:
        first=format("%.3f rad    %.3f rad/s    Moment %.2f Nm    Energy %.3f J",a,b,e,f);
        second=format("Loads %.2f + %.2f kg    %s    %+.3f kg/s",c,d,h?"Open":"Closed",g);
        if(station.id==lever)second=format("Left %.2f kg    Right %.2f kg",c,d);
        break;
    case spill:
        first=format("Left %.3f    Right %.3f    Upper %.3f kg",a,b,c);
        second=format("Tank %.3f    In flight %.3f    Overflow %.3f kg",e,d,f);
        break;
    case pipe:
        first=format("Left %.2f    Right %.2f kg at %.2f C    Tray %.3f kg",a,b,g,f);
        second=format("%s    Head %+.3f m    Flow %+.3f kg/s",h?"Broken":e?"Open":"Closed",c,d);
        break;
    case valley:
        first=format("Levels %.2f / %.2f m    Total %.2f    In flight %.3f m3",a,b,d,c);
        second=format("Dam %s    Bypass %s    Outlet %s    Ledge %s",e?"up":"down",
                      f?"open":"closed",g?"cut":"sealed",h?"high":"low");
        break;
    case flume:
        first=format("%s    Depth %.2f / %.2f m    %.2f m3    %+.3f m3/s",g?"Closed":"Open",a,b,d,c);
        second=format("Momentum %+.2f kNs    Gate load %+.2f kN",e*.001,f*.001);
        break;
    case tank:
        first=format("%.2f m3 water    Level %.3f m    Mass %.1f kg",f,a,g);
        second=format("Draft %.3f m    %.3f m3 displaced    Spilled %.3f m3",c,e,h);
        break;
    case pool:
        first=format("Reach %.2f m    Basin %.2f m    %+.3f m3/s",a,b,c);
        second=format("Basin %.2f m3 at %.1f C    Total %.2f m3    Spill %.2f m3",e,f,d,g);
        break;
    case timber:
        first=format("Centre %.2f m    Speed %+.2f m/s    Draft %.3f m",a,c,d);
        second=format("Flow %+.2f m3/s    %s    %.1f%% blocked    %.2f N",f,g?"Screen":"Free",100*e,h);
        break;
    case beam:
        first=format("%s    Platform %s    Spin %+.3f rad/s",g?"Split":"Whole",h?"in":"out",e);
        second=format("Centre %.3f, %.3f m    Kinetic %.3f J",a,b,f);
        break;
    case shelf:
        first=format("Shelf %s    Grip %.2f    Force %.1f N",h?"out":"in",g,e);
        second=format("Sample %.3f, %.3f m    Speed %.3f m/s",a,b,f);
        break;
    case traction:
        first=format("Top     %.2f m    %+.3f m/s    Slip %+.3f m/s",a,e,g);
        second=format("Base    %.2f m    %+.3f m/s    Slip %+.3f m/s",c,f,h);
        break;
    case impact:case stack:case columns:case ramp:case rolling:
        first=format("Sample %.3f, %.3f m    Speed %.3f m/s",a,b,e);
        second=format("Hits %.0f    Lost %.3f J    Peak wake %.0f",f,g,h);
        break;
    case shaft:
        first=format("%+.2f rad/s    Energy %.3f J    Work %.3f J    Heat %.3f J",b,c,d,e);
        second=format("Drive %+.1f Nm    Load %.1f Nm    Brake %.1f Nm",f,g,h);
        break;
    case pair:case teeth:
        first=format("Driver %+.3f    Follower %+.3f rad/s",c,d);
        second=format("%s    %s",e?"Seated":"Disengaged",station.id==pair?"Ideal":f?"Adaptive":"Detailed");
        break;
    case train:
        first=format("Shaft speeds %+.3f    %+.3f    %+.3f rad/s",d,e,f);
        second=format("Brake %.1f Nm    Output %.2f rad",g,c);
        break;
    case pegs:case crossed:case sails:
        first=format("Input %+.3f    Output %+.3f rad/s",c,d);
        second=format("Brake %.1f Nm    Load %.1f Nm",e,f);
        break;
    case yaw:
        first=format("Wind %.0f m/s at %.0f deg    Offset %+.1f deg",f,e,g);
        second=format("Head %+.3f    Rotor %+.3f rad/s",c,d);
        break;
    case mill:
        first=format("Wind %.0f m/s    Rotor %+.3f    Arm %+.3f rad/s",e,c,d);
        second=format("Brake %.2f Nm    Load %.2f Nm    %s",f,g,h?"Retained":"Detailed");
        break;
    case pendulum:case lightBob:case heavyBob:
        first=format("Angle %+.3f rad    Speed %+.3f rad/s    Energy %.3f J",a,b,c);
        second=format("Bearing %.3f J    Input %+.3f J    Residual %.2g J",d,e,f);
        if(station.id!=pendulum) {
            auto arm=content::assemble(station.id==lightBob?content::shortWood:content::longIron);
            second=format("Arm %.1f m, %.3f kg    Bob %.3f kg    Loss %.3f J",arm.length,arm.rodKg,arm.bobKg,d);
        }
        break;
    case air:
        first=format("Control / series / experimental    %.2f / %.2f / %.2f C",a,b,c);
        second=format("O2 %.2f / %.2f / %.2f %%    Soot %.2f mg    Wind %.1f m/s",d,e,f,g,h);
        break;
    case heat:
        first=format("Peak %.2f C    %.0f pieces    %.0f regions    %s",a,e,f,g?"Heating":h?"Cooling":"Insulated");
        second=format("Stored %.2f kJ    Input %.2f kJ    Bath %.2f kJ",b,c,d);
        break;
    case forge:case range:
        first=format("Plate %.2f C    Room %.2f C    Fuel %.2f kJ    Fire %.2f kW",a,b,c,f);
        second=format("O2 %.2f %%    Pan %.3f kg    Flue %s    Door %s",d,e,g?"open":"shut",h?"open":"shut");
        break;
    default: {
        auto extra=replayLines(station.id,s.values);
        first=std::move(extra[0]);second=std::move(extra[1]);
    }
    }
    return lines;
}
} // namespace clearing::shared
