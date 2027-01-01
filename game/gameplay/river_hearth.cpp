#include "river_hearth.hpp"
#include <algorithm>
#include <limits>

namespace clearing::shared {
namespace {
using Place = Timber::Place;
using records::valid;
constexpr unsigned version=0x31485252; // RRH1
constexpr unsigned replenished=0x32485252; // RRH2
static_assert(std::is_nothrow_move_assignable_v<RiverHearth>);

const World &installation() {
    static const World kit=[] {
        World w;
        w.stove.emplace(false,true);
        w.starterJ=0;
        w.rack=0;
        // A single open notch keeps a sustained charge within the wet
        // room solver's temperature range in the closed-door endurance run.
        w.shutter=1;
        w.lit=false;
        return w;
    }();
    return kit;
}

// Project only the installed structure and trestle. Exclude the demonstration
// lot's terrain, trees, yard props and decorative chips. Timber's default
// uncut recipe has no material or geometry here until the inlet is committed.
std::vector<RiverHearth::Part> project(const World &w,bool received,Openings *openings) {
    auto frame=build(Style::grid,w,Layout::village);
    Scene local;
    std::vector<RiverHearth::Part> parts;
    for(size_t i=0;i<frame.geometry.items.size();++i) {
        const auto &item=frame.geometry.items[i];
        auto box=item.bounds();
        if(i<frame.fixedItems) {
            if(item.id==sawbench) {
                if(box.lo.y==.84375 && box.hi.y==.859375) continue;
            } else if(i<frame.shell.floor || i>=frame.shell.end) continue;
        } else if(!received && item.id==sawbench) continue;
        if(openings) local.items.push_back(item);
        parts.push_back({box,item.color,item.id});
    }
    if(openings) {
        // Preserve the range inlet and channel measurements. Re-index plume
        // collisions against exactly this local equipment and shell.
        *openings=std::move(frame.air);
        openings->obstacles=measure(local).obstacles;
    }
    return parts;
}

unsigned splitCount(const Timber &wood) {
    return unsigned(Timber::count-4*(wood.remaining()+int(wood.onBlock())));
}

// Always take the first available quarter. The only partially burnt charge
// can be the first surviving one, after a prefix of spent quarters.
void validateOrder(const Timber &wood,bool received) {
    valid(received || (!splitCount(wood) && !wood.onBlock()));
    auto previous=Place::spent;
    for(unsigned i=0;i<splitCount(wood);++i) {
        const auto &p=wood.piece(int(i));
        valid(unsigned(p.place)<=unsigned(previous));
        if(p.place==Place::fire && previous==Place::fire) valid(p.chemicalJ==Timber::pieceJ);
        previous=p.place;
    }
}

Timber appearance(const RiverHearth::Reading &r) {
    valid(!r.burning || (r.active && r.fireMask));
    valid(r.made<=Timber::count && !((r.benchMask|r.handMask|r.fireMask)>>r.made));
    valid(!(r.benchMask&r.handMask) && !((r.benchMask|r.handMask)&r.fireMask));
    // Only geometry uses this projection. The masks have insufficient
    // information to restore the chemical or thermal owner.
    records::Writer w;
    w.put(r.made);
    w.put(r.billet);
    for(unsigned i=0;i<r.made;++i) {
        unsigned bit=1u<<i;
        auto place=(r.benchMask&bit)?Place::bench:(r.handMask&bit)?Place::hand:
                   (r.fireMask&bit)?Place::fire:Place::spent;
        w.put(unsigned(place));
        w.real(place==Place::spent?0:Timber::pieceJ);
    }
    records::Reader reader{w.data};
    auto result=Timber::read(reader);
    validateOrder(result,r.received);
    return result;
}

void validateInstallation(const World &w,bool received,bool active,std::uint64_t ticks,unsigned completed,unsigned incoming) {
    const auto &kit=installation();
    valid(w.range() && !w.stove->forge() && !w.panel && !w.starterJ && !w.rack && !w.lit &&
          !w.raining && w.windy && !w.reversed && w.day && !w.canopy && !w.fixedCooling &&
          w.sash==Sash::sliding && (w.windowSteps==0 || w.windowSteps==4) && w.shutter==kit.shutter &&
          !w.legacyOxygen && w.stove->radiant && w.stove->secondary && !w.stove->idealContact &&
          !w.water && !w.spilled && !w.vessels.board && !w.vessels.rainIn.kg && !w.vessels.rainRate &&
          (!w.vessels.valve || w.vessels.valve==4) && w.vessels.slots[1]==kit.vessels.slots[1] &&
          (w.vessels.slots[0]==0 || w.vessels.slots[0]==WaterKit::tap) &&
          w.workshop.encode()==kit.workshop.encode());
    for(int i=0;i<4;++i) valid(w.stove->bounds(i)==kit.stove->bounds(i));
    validateOrder(w.wood,received);
    const auto &air=w.airState;
    valid(!completed || received);
    double burnSeconds=(completed*RiverHearth::beamKg+w.wood.consumedKg())*Timber::yield/World::fullWatts;
    auto close=[](double a,double b) {return std::abs(a-b)<=1.e-8*(1+std::abs(b));};
    const auto &tank=w.vessels.reservoir;
    const double lower=WaterKit::initialKg-kit.vessels.drainable();
    const auto aperture=WaterKit::throat.hi-WaterKit::throat.lo;
    double maxRate=1000*.62*aperture.x*aperture.z*std::sqrt(2*9.81*(WaterKit::tank.hi.y-WaterKit::throat.lo.y));
    valid(tank.kg<=std::min(RiverHearth::capacityKg,WaterKit::initialKg+.25*incoming) && tank.kg>=lower-1.e-8 &&
          w.vessels.dischargeRate<=maxRate &&
          close(tank.joules,tank.kg*WaterKit::initialJ/WaterKit::initialKg));
    valid(close(air.seconds,double(ticks)*World::step) && burnSeconds<=air.seconds+1.e-7 &&
          close(air.oxygenUsed,burnSeconds*World::fuelOxygenRate) &&
          close(air.room.oxygen()+air.oxygenOut+air.oxygenUsed,kit.airState.room.oxygen()+air.oxygenIn) &&
          close(air.heated,burnSeconds*(World::fullWatts-w.stove->solidWatts())) &&
          close(air.emitted,burnSeconds*World::hearthModel.smokeRate) &&
          close(air.returned,air.collected) &&
          close(air.room.smoke()+air.exhausted,air.emitted+air.returned) &&
          close(air.plumes.retained()+air.plumes.dispersed+air.collected,air.exhausted));
    if(!active) valid(!ticks && !w.burning && !w.vessels.valve && w.stove->remaining()==Hearth::doses);
    if(!ticks) {
        valid(burnSeconds==0);
        World cold=kit;
        cold.opened=w.opened;
        cold.damper=w.damper;
        cold.windowSteps=w.windowSteps;
        cold.burning=w.burning;
        cold.vessels.valve=w.vessels.valve;
        cold.vessels.slots=w.vessels.slots;
        cold.vessels.reservoir.kg+=incoming*.25;
        cold.vessels.reservoir.joules+=incoming*.25*12*WaterPool::specificHeat;
        cold.wood=w.wood;
        for(unsigned n=w.stove->remaining();n<Hearth::doses;++n) valid(cold.stove->pour());
        valid(w.saveCabin()==cold.saveCabin());
    }
}
} // namespace

struct RiverHearth::Fixture {
    Openings air;
    std::vector<Part> parts;
    Fixture(const World &w,bool received):parts(project(w,received,&air)) {}
};

RiverHearth::RiverHearth():world(installation()) {
    static const auto cold=std::make_shared<const Fixture>(installation(),false);
    fixture=cold;
}

void RiverHearth::rebuild() {
    fixture=std::make_shared<const Fixture>(world,delivered);
    auto field=std::make_shared<ObstacleField>();
    field->add(fixture->air.obstacles,{});
    world.airState.plumes.rebind(std::move(field));
}

bool RiverHearth::deposit() {
    if(delivered && (!spent() || completed==UINT32_MAX))return false;
    auto next=*this;
    if(delivered) {
        ++next.completed;
        next.world.wood=Timber{};
    }
    next.delivered=true;
    next.rebuild();
    *this=std::move(next);
    return true;
}

bool RiverHearth::refill() {
    if(incoming==UINT32_MAX)return false;
    auto tank=world.vessels.reservoir;
    if(tank.kg+.25>capacityKg || tank.receive({.25,.25*12*WaterPool::specificHeat},capacityKg).kg)return false;
    world.vessels.reservoir=tank;
    ++incoming;
    return true;
}

bool RiverHearth::change(Operation action) {
    switch(action) {
    case Operation::saw: return delivered && world.wood.saw();
    case Operation::split: return delivered && world.wood.split();
    case Operation::take: return delivered && world.wood.take(world.wood.find(Place::bench));
    case Operation::load: return delivered && world.wood.load();
    case Operation::fire:
        if(!world.fuelJ()) return false;
        world.apply(Action::fire);
        scheduled=true;
        break;
    case Operation::door: world.apply(Action::door); break;
    case Operation::flue: world.apply(Action::flue); break;
    case Operation::window: world.apply(Action::window); break;
    case Operation::pour:
        if(!world.stove->pour()) return false;
        scheduled=true;
        break;
    case Operation::valve:
        world.vessels.valve=world.vessels.valve?0:4;
        scheduled=true;
        break;
    case Operation::cup:
        return world.vessels.move(0,world.vessels.slots[0]?0:WaterKit::tap);
    case Operation::decant:
        return world.vessels.slots[0]==0 && world.stove->pourFrom(world.vessels.cups[0])>0;
    default: return false;
    }
    return true;
}

bool RiverHearth::apply(Operation action) {
    auto next=*this;
    if(!next.change(action)) return false;
    if(action!=Operation::pour && action!=Operation::decant) next.rebuild();
    *this=std::move(next);
    return true;
}

void RiverHearth::advance() {
    if(!scheduled) return;
    if(clock==std::numeric_limits<std::uint64_t>::max())
        throw std::overflow_error("river hearth clock exhausted");
    // World::tick stages heat, moisture, plumes and combustion together.
    // Only crossing a quarter boundary can require a new geometry snapshot.
    int first=world.wood.find(Place::fire);
    if(world.burning && world.damper && first>=0 &&
       world.wood.piece(first).chemicalJ<=World::fullWatts*World::step+1.e-6) {
        auto next=*this;
        next.world.tick(fixture->air);
        if(next.world.wood.piece(first).place==Place::spent) next.rebuild();
        *this=std::move(next);
    } else world.tick(fixture->air);
    ++clock;
}

RiverHearth::Reading RiverHearth::read() const {
    Reading r;
    r.received=delivered;
    r.active=scheduled;
    r.burning=world.burning;
    r.door=world.opened;
    r.flue=world.damper;
    r.window=world.windowSteps!=0;
    r.billet=world.wood.onBlock();
    r.made=splitCount(world.wood);
    for(unsigned i=0;i<r.made;++i) {
        auto place=world.wood.piece(int(i)).place;
        if(place==Place::bench) r.benchMask|=1u<<i;
        if(place==Place::hand) r.handMask|=1u<<i;
        if(place==Place::fire) r.fireMask|=1u<<i;
    }
    r.doses=world.stove->remaining();
    r.consumedKg=completed*beamKg+world.wood.consumedKg();
    r.fuelJ=world.fuelJ();
    r.plateC=world.stove->temperature(Hearth::plate);
    const auto &room=world.airState.room;
    r.roomC=room.mean();
    r.oxygen=room.low.oxygenFraction;
    r.smoke=room.smoke()+world.airState.plumes.retained();
    auto draft=world.draft(fixture->air);
    r.watts=draft.fire.intensity*World::fullWatts;
    r.panKg=world.stove->water().kg;
    r.steamKg=world.stove->water().exportedKg;
    r.shaftFlow=draft.shaft;
    r.ticks=clock;
    r.valve=world.vessels.valve!=0;
    r.cup=world.vessels.slots[0]==WaterKit::tap;
    r.reservoirKg=world.vessels.reservoir.kg;
    r.cupKg=world.vessels.cups[0].kg;
    r.flowKg=world.vessels.dischargeRate;
    r.missedKg=world.vessels.missed.kg+world.vessels.overflow.kg;
    r.transferKg=world.stove->fromVessels().kg;
    return r;
}

std::span<const RiverHearth::Part> RiverHearth::parts() const { return fixture->parts; }

std::vector<RiverHearth::Part> RiverHearth::geometry(const Reading &r) {
    World view=installation();
    view.opened=r.door;
    view.damper=r.flue;
    view.windowSteps=r.window?4:0;
    view.burning=r.burning;
    view.vessels.valve=r.valve?4:0;
    view.vessels.slots[0]=r.cup?WaterKit::tap:0;
    view.wood=appearance(r);
    return project(view,r.received,nullptr);
}

std::vector<RiverHearth::Part> RiverHearth::waterGeometry(const Reading &r) {
    // Render the measured contents separately so changing water levels
    // never rebuild the static fabric or enter the obstacle index.
    std::vector<Part> result;
    auto fill=[&](unsigned id,Box cavity,double kg) {
        double area=(cavity.hi.x-cavity.lo.x)*(cavity.hi.z-cavity.lo.z);
        double y=cavity.lo.y+kg/(1000*area);
        valid(kg>=0 && y<=cavity.hi.y+1.e-8);
        if(y>cavity.lo.y) {
            cavity.hi.y=y;
            result.push_back({cavity,0x053ca8be,id});
        }
    };
    fill(1000,WaterKit::tank,r.reservoirKg);
    WaterKit kit;
    if(r.cup) kit.move(0,WaterKit::tap);
    auto cup=kit.cavity(0);
    if(r.valve && r.flowKg>0) {
        auto stream=WaterKit::throat;
        stream.hi.y=stream.lo.y;
        stream.lo.y=r.cup?cup.hi.y:WaterKit::shelf;
        result.push_back({stream,0x057ccce3,1001});
    }
    fill(1002,cup,r.cupKg);
    auto plate=installation().stove->bounds(Hearth::plate);
    constexpr double rim=.015625;
    fill(1003,{{plate.lo.x+rim,plate.hi.y,plate.lo.z+rim},
               {plate.hi.x-rim,plate.hi.y+rim,plate.hi.z-rim}},r.panKg);
    return result;
}

save::Bytes RiverHearth::checkpoint() const {
    records::Writer w;
    w.put(completed || incoming?replenished:version);
    if(completed || incoming){w.put(completed);w.put(incoming);}
    w.put(delivered);
    w.put(scheduled);
    w.wide(clock);
    auto cabin=world.saveCabin();
    w.data.insert(w.data.end(),cabin.begin(),cabin.end());
    records::seal(w);
    return std::move(w.data);
}

RiverHearth RiverHearth::restore(records::View bytes) {
    auto r=records::openChecked(bytes);
    auto tag=r.get();
    valid(tag==version || tag==replenished);
    RiverHearth next;
    if(tag==replenished) {
        next.completed=r.get();next.incoming=r.get();
        valid(next.completed || next.incoming);
    }
    auto received=r.get(),active=r.get();
    valid(received<=1 && active<=1);
    next.delivered=received!=0;
    next.scheduled=active!=0;
    next.clock=r.wide();
    next.world=World::loadCabin(r.rest,Walker{}.eye,Style::grid,Vec{},next.incoming);
    validateInstallation(next.world,next.delivered,next.scheduled,next.clock,next.completed,next.incoming);
    valid(std::ranges::equal(r.rest,next.world.saveCabin()));
    next.rebuild();
    return next;
}
} // namespace clearing::shared
