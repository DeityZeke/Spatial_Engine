#include "living_sites.hpp"
#include "clearing.hpp"
#include "sound_scene.hpp"
#include "village.hpp"
#include "heat_array.hpp"
#include "heat_lab.hpp"
#include "combustion_air.hpp"
#include "twin_pools.hpp"
#include <variant>
#include <cstdio>
namespace clearing::shared {
namespace living {
using Values=std::array<double,8>;
using records::valid;
using Act=clearing::Action;
using Place=Timber::Place;

struct Seam {
    HeatLab lab{Style::grid};
    Seam() {
        // Heat and separate a real corner before enabling further cuts.
        for(int i=0;i<30;++i)lab.tick();
        lab.toggleCut();
    }
    bool key(int k) {
        if(k=='B')return lab.divide();
        if(k=='X')lab.toggleCut();
        else lab.pulse=80;
        return true;
    }
    void advance(unsigned) {lab.tick();}
    Values sample() {
        auto root=lab.material.solid().inventory();
        double mass=0,heat=0;
        for(auto &[id,p]:lab.material.pieces()) {
            auto q=p.inventory();mass+=q.mass;heat+=q.energy;
        }
        return {root.mass,mass,root.energy,heat,double(lab.selected),double(lab.slots.size()),
                lab.material.budget().stored,double(lab.pulse)};
    }
};

struct Plates {
    HeatArray array{64,1};
    bool key(int k) {
        if(k=='V')array.level=array.level==1?4:1;
        if(k=='F')array.pulse(28,88);
        if(k=='B')array.fullSweep=!array.fullSweep;
        return true;
    }
    void advance(unsigned) {array.tick();}
    Values sample() {
        auto &m=array.last;
        return {double(m.evaluated),double(array.samples.size()),double(array.network.scheduled()),
                double(array.platesOn()),array.stored,m.exported,double(array.fullSweep),double(m.links)};
    }
};

struct Room {
    Trial id;
    World w;
    Openings roomAir;
    bool low=false,outside=false,turned=false;
    void rebuild() {roomAir=build(Style::grid,w).air;}
    explicit Room(Trial t):id(t) {
        using enum Trial;
        w.stove.emplace(false,t==pane || t==tap || t==awning || t==panSound || t==jetSound);
        if(t==ear)w.apply(Act::fire);
        if(t==panSound) {
            // Prepare a finite hot start once, with the same iron placement
            // and fuel as the independent pan control. Each seat observes
            // the world-owned copy. No temperature is forced on the plate.
            static const World hot=[] {
                World initial;
                initial.stove.emplace(false,true);
                initial.stove->move(2,1);
                while(initial.refuel()){}
                initial.apply(Act::fire);
                auto air=build(Style::grid,initial).air;
                for(int i=0;i<60*300 && initial.stove->temperature(Hearth::plate)<160;++i)
                    initial.tick(air);
                valid(initial.stove->temperature(Hearth::plate)>=160);
                return initial;
            }();
            w=hot;
        }
        if(t==firewood)w.starterJ=0;
        if(t==copper) {
            // A stone on the heated pad, the copper plate alongside.
            w.stove->move(0,1);
            w.apply(Act::fire);
        }
        if(t==pane) {
            w.stove->move(2,1);
            valid(w.stove->pour());
            w.apply(Act::fire);
            // A damp room at 20 C with a cold pane at 12 C. A finite
            // vapour charge supplies condensation during the observed run.
            auto &room=w.airState.room;
            room.low.degrees=room.high.degrees=20;
            auto glass=w.moisture.surfaceJ;
            w.moisture=Moisture::initial(room.volume(),20,1,World::glassCapacity);
            w.moisture.surfaceJ=glass;
        }
        if(t==tap || t==jetSound) {
            w.vessels.valve=4;
            valid(w.vessels.move(0,WaterKit::tap));
        }
        if(t==awning) {
            valid(w.vessels.move(0,WaterKit::yard));
            w.apply(Act::rain);
        }
        if(t==openings || t==breath) {
            w.apply(Act::fire);
            if(t==openings) {
                w.apply(Act::door);
                w.apply(Act::window);
            }
            else {
                w.apply(Act::flue);
                // A measured two-layer boundary starts between the probes.
                auto &room=w.airState.room;
                room.low={30,16,0};room.high={45,31,1.25};
            }
        }
        rebuild();
    }
    bool key(int k) {
        using enum Trial;
        auto &h=*w.stove;
        auto &v=w.vessels;
        if(k=='F') {
            if(!w.fuelJ())return false;
            w.apply(Act::fire);
        } else if(k=='R')w.apply(id==awning?Act::rain:Act::reverse);
        else if(k=='T')w.apply(Act::flue);
        else if(k=='O')w.apply(id==openings?Act::door:Act::window);
        else switch(id) {
        case boards:w.apply(Act::boards);break;
        case firewood: {
            auto &wood=w.wood;
            bool ok=wood.onBlock()?wood.split():
                    wood.find(Place::hand)>=0?wood.load():
                    wood.find(Place::bench)>=0?wood.take(wood.find(Place::bench)):wood.saw();
            if(!ok)return false;
            break;
        }
        case copper:
            if(k=='V') {
                if(h.top(1)==Hearth::plate)h.move(1,2);
                else if(h.top(2)==Hearth::plate)h.move(2,1);
                else return false;
            } else if(k=='I')h.radiant=!h.radiant;
            else {
                int at=h.column(Hearth::plate);
                if(h.top(at)==Hearth::plate)h.move(0,at);
                else h.move(at,0);
            }
            break;
        case pane:
            if(k=='V')return h.pour();
            valid(v.move(0,v.slots[0]?0:1));break;
        case ear:case panSound:
            if(k=='X')outside=!outside;
            else if(id==ear)turned=!turned;
            else return h.pour();
            break;
        case tap:case jetSound:
            if(k=='V')v.valve=v.valve?0:4;
            if(k=='X')valid(v.move(0,v.slots[0]?0:WaterKit::tap));
            if(k=='B')v.board=!v.board;
            break;
        case awning:
            if(k=='X')w.apply(Act::canopy);
            else valid(v.move(0,v.slots[0]?0:WaterKit::yard));
            break;
        case breath:low=!low;return true;
        default:return false;
        }
        rebuild();
        return true;
    }
    void advance(unsigned) {
        bool starter=w.starterJ>0;
        auto loaded=w.wood.number(Place::fire);
        w.tick(roomAir);
        if(starter!=(w.starterJ>0) || loaded!=w.wood.number(Place::fire))rebuild();
    }
    Values sample() {
        using enum Trial;
        auto &h=*w.stove;
        auto &v=w.vessels;
        auto &a=w.airState;
        switch(id) {
        case ear:case panSound:case jetSound: {
            Walker listener{{1.4,1.55,outside?-2.:2.6},turned?3.14159265:0.,0.};
            auto flow=w.draft(roomAir);
            auto local=w.windAt(listener.eye,flow,roomAir.obstacles.get());
            auto scene=listen(listener,local,flow.fire.intensity,&h,&v,&roomAir);
            if(id==ear)return {scene.fire,scene.fireGain,scene.firePan,scene.windSpeed,
                               scene.windPan,double(scene.indoors),double(turned),w.fuelJ()};
            if(id==panSound)return {scene.sizzle,scene.bubbles,scene.panGain,scene.panDirection,
                                    h.temperature(Hearth::plate),h.water().kg,h.boilingRate(),double(outside)};
            return {scene.stream,scene.impactGain,scene.impactPan,double(scene.wetImpact),
                    v.dischargeRate,v.cups[0].kg,double(v.valve),double(v.board)};
        }
        case boards: {
            auto &kit=w.workshop;
            double moving=0,fixed=0;
            for(int i=0;i<Workshop::count;++i)
                (kit.slot(i)<4?fixed:moving)+=kit.board(i).inventory().mass;
            return {fixed,moving,double(roomAir.count),w.draft(roomAir).gapFlow,w.windVelocity().x};
        }
        case firewood: {
            auto &q=w.wood;
            return {double(q.remaining()),double(q.onBlock()),double(q.number(Place::bench)),
                    double(q.number(Place::hand)),q.loadedJ()/Timber::yield,
                    q.consumedKg(),q.ashKg(),double(w.burning)};
        }
        case copper: {
            auto p=h.plateReading(a.room,w.boundary(),w.fixedCooling,w.firePower());
            return {h.temperature(Hearth::plate),h.surface(Hearth::plate).exposed,
                    p.airWatts,p.contactWatts,p.radiantWatts,w.fuelJ(),double(h.column(Hearth::plate)),
                    double(h.top(h.column(Hearth::plate))!=Hearth::plate)};
        }
        case pane:return {w.moisture.vapourKg,w.moisture.filmKg,v.travelling.kg,
                         v.cups[0].kg+v.cups[1].kg,v.missed.kg,v.overflow.kg,h.water().kg,w.glassC()};
        case tap:return {v.reservoir.kg,v.level(),v.dischargeRate,v.cups[0].kg,
                        v.missed.kg,v.overflow.kg,double(v.board),double(v.valve)};
        case awning:return {w.water*1000,w.spilled*1000,v.cups[0].kg,v.rainRate,v.rainIn.kg,
                           double(w.raining),double(w.canopy),double(v.slots[0])};
        case openings: {
            auto d=w.draft(roomAir);
            return {d.entrance,d.shaft,d.intake+d.side,d.exchange,a.plumes.retained(),a.returned,
                    a.emitted,w.windVelocity().x};
        }
        case breath: {
            Vec p{0,low?.85:1.55,2};
            auto s=w.sample(p);
            return {p.y,w.boundary(),s.degrees,s.oxygen*100,s.smoke,w.transmission(p)*100,
                    a.room.low.smoke,a.room.high.smoke};
        }
        default:throw std::invalid_argument("unknown shelter trial");
        }
    }
};

struct Wall {
    Village site{Style::grid,1,Village::Start::cooking,1,false,true};
    clearing::Frame view;
    Wall() {site.prepareWallTrial();}
    bool key(int k) {
        if(k=='X')site.movePanel(0,!Panel::stored(site.current.panel->solid()),
                                   Walker{{-5.6,1.57,1},1.57,0},view);
        else site.apply(k=='F'?Act::fire:Act::wind);
        return true;
    }
    void advance(unsigned) {site.tick();}
    Values sample() {
        auto &w=site.current;
        auto q=w.panelReading();
        return {q.degrees[0],q.degrees[1],q.low+q.high,q.outside,w.panelToRoom,w.panelToOutside,
                double(Panel::stored(w.panel->solid())),w.panel->solid().inventory().mass};
    }
};

struct Hillside {
    Ridge ridge;
    double flow{};
    Hillside() {ridge.reset(Style::grid);}
    bool key(int k) {
        if(k=='R')ridge.reverse();
        if(k=='V')ridge.cycle();
        if(k=='X')ridge.place(!ridge.shifted,false);
        return true;
    }
    void advance(unsigned) {
        auto regions=ridge.regions();
        auto result=networkAirflow(regions,ridge.links);
        flow=0;
        for(auto q:result.links)flow+=q;
        ridge.tick();
    }
    Values sample() {
        return {ridge.valley.airState.room.smoke(),ridge.porch.room.smoke(),
                ridge.uphill.airState.room.smoke(),ridge.receivedRate,flow,
                double(ridge.missing),ridge.firstArrival,double(ridge.shifted)};
    }
};

struct Settlement {
    Village site{Style::grid,20,Village::Start::mixed};
    bool shared=true;
    AtmosphereWork work{};
    bool key(int k) {
        if(k=='V')shared=!shared;
        else site.apply(k=='F'?Act::fire:Act::reverse);
        return true;
    }
    void advance(unsigned) {
        work={};
        site.tick(&work,shared?OutdoorSearch::shared:OutdoorSearch::exhaustive);
    }
    Values sample() {
        double emitted=0,returned=0,stored=0;
        for(unsigned i=0;i<site.lots.size();++i) {
            auto &a=site.house(i).airState;
            emitted+=a.emitted;returned+=a.returned;stored+=a.room.smoke();
        }
        return {double(site.fires()),double(work.samples),double(work.clouds),double(work.pairs),
                emitted,returned,stored,double(shared)};
    }
};

struct Charges {
    CombustionAir air{8,4,Box{{},{8,4,8}}};
    bool active=true;
    double wind{},slow{},fast{},energy{},radiation{},material{},soot{};
    Charges() {
        air.light({1.25,.25,1.25},.005,.001);
        air.light({6.25,.25,6.25},.005,.002);
    }
    bool key(int k) {
        if(k=='V') {
            active=!active;
            air.enable(0,active);air.enable(1,active);
        } else wind=wind?0.:1.;
        return true;
    }
    void advance(unsigned t) {
        if(t%3)return;
        auto q=air.advance(wind).used;
        slow+=air.sources()[0].last.fuelKg;fast+=air.sources()[1].last.fuelKg;
        energy+=q.releasedJ;radiation+=q.radiantJ;material+=q.materialJ;soot+=q.sootKg;
    }
    Values sample() {
        return {slow,fast,energy,radiation,material,soot,double(active),wind};
    }
};

struct Breach {
    Geology ground;
    TerrainWater water{ground,twins::site};
    bool cut{},bypass{},fill{};
    Breach() {valid(water.transfer(0,6000));}
    bool key(int k) {
        if(k=='V') {
            if(!water.transfer(water.command(),fill?-8000:8000,twins::Port::receiver))return false;
            fill=!fill;
        } else {
            auto &flag=k=='X'?cut:bypass;
            if(!water.edit(ground,ground.revision(),k=='X'?twins::mainCut:twins::bypass,flag))return false;
            flag=!flag;
        }
        return true;
    }
    void advance(unsigned) {if(water.active())water.advance();}
    Values sample() {
        auto m=water.balance();
        return {m.source,m.receiver,m.supply,m.flight,m.intoReceiverM3s,m.kgError,double(cut),double(bypass)};
    }
};

using Model=std::variant<Seam,Plates,Room,Wall,Hillside,Settlement,Charges,Breach>;
Model create(Trial id) {
    switch(id) {
    case Trial::seam:return Seam{};
    case Trial::plates:return Plates{};
    case Trial::panel:return Wall{};
    case Trial::hillside:return Hillside{};
    case Trial::settlement:return Settlement{};
    case Trial::charges:return Charges{};
    case Trial::breach:return Breach{};
    default:return Room(id);
    }
}
} // namespace living

struct LivingSite::State {
    living::Model model;
    explicit State(Trial id):model(living::create(id)) {}
};
LivingSite::LivingSite(Trial id):state(std::make_unique<State>(id)) {}
LivingSite::~LivingSite()=default;
LivingSite::LivingSite(const LivingSite &s):state(std::make_unique<State>(*s.state)) {}
LivingSite &LivingSite::operator=(const LivingSite &s) {
    if(this!=&s)state=std::make_unique<State>(*s.state);
    return *this;
}
LivingSite::LivingSite(LivingSite &&) noexcept=default;
LivingSite &LivingSite::operator=(LivingSite &&) noexcept=default;
bool LivingSite::key(int k) {return std::visit([&](auto &x){return x.key(k);},state->model);}
void LivingSite::advance(unsigned t) {std::visit([&](auto &x){x.advance(t);},state->model);}
living::Values LivingSite::sample() const {return std::visit([](auto &x){return x.sample();},state->model);}

std::array<std::string,2> livingLines(Trial t,const living::Values &v) {
    auto line=[](const char *fmt,auto...args) {
        char buf[100]{};
        std::snprintf(buf,sizeof(buf),fmt,args...);
        return std::string(buf);
    };
    auto &[a,b,c,d,e,f,g,h]=v;
    switch(t) {
    case Trial::ear:return {
        line("Fire %.2f    Gain %.2f    Pan %+.2f    Fuel %.1f kJ",a,b,c,h*.001),
        line("Wind %.2f m/s    Pan %+.2f    %s",d,e,f?"Inside":"Outside")};
    case Trial::panSound:return {
        line("Iron %.1f C    Pan %.3f kg    Boiling %.2f g/s",e,f,g*1000),
        line("Sizzle %.2f    Bubbles %.2f    Gain %.2f    Pan %+.2f",a,b,c,d)};
    case Trial::jetSound:return {
        line("Flow %.3f kg/s    Cup %.3f kg    %s impact",e,f,d?"Wet":"Dry"),
        line("Stream %.2f    Gain %.2f    Pan %+.2f",a,b,c)};
    case Trial::seam:return {
        line("Root %.3f kg    Cut %.3f kg    %.0f pieces    ID %.0f",a,b,f,e),
        line("Energy %.2f + %.2f kJ    Stored %.2f kJ",c*.001,d*.001,g*.001)};
    case Trial::boards:return {
        line("Cabin %.3f kg    Fence %.3f kg    Gaps %.0f",a,b,c),
        line("Through gaps %+.4f m3/s    Wind x %+.1f m/s",d,e)};
    case Trial::firewood:return {
        line("Sections %.0f    Billet %.0f    Bench %.0f    Hand %.0f",a,b,c,d),
        line("%s    Loaded %.3f kg    Burnt %.3f g    Ash %.3f g",h?"Lit":"Out",e,f*1000,g*1000)};
    case Trial::panel:return {
        line("%s    %.2f kg    Faces %.4f / %.4f C",g?"Rack":"Wall",h,a,b),
        line("To room %+.2f W    Exterior %+.2f W    Totals %+.1f / %+.1f J",c,d,e,f)};
    case Trial::plates:return {
        line("%.0f / %.0f stores    %.0f links    %.0f queued    %s",a,b,h,c,g?"Sweep":"Sparse"),
        line("%.0f sources    %.2f J stored    %.3f J out this step",d,e,f)};
    case Trial::copper:return {
        line("Copper %.3f C    %.4f m2 open    Stack %.0f    %s",a,b,g+1,h?"Capped":"Open"),
        line("Air %.1f W    Contact %.1f W    Rays %.1f W    Fuel %.1f kJ",c,d,e,f*.001)};
    case Trial::pane:return {
        line("Vapour %.2f g    Film %.2f g    Glass %.2f C    Pan %.1f g",a*1000,b*1000,h,g*1000),
        line("Drops %.3f g    Cups %.2f g    Miss %.2f g    Spill %.2f g",c*1000,d*1000,e*1000,f*1000)};
    case Trial::tap:return {
        line("Tank %.3f kg    Level %.3f m    %.4f kg/s    %s",a,b,c,h?"Open":"Shut"),
        line("Cup %.3f kg    Miss %.3f kg    Spill %.3f kg    %s",d,e,f,g?"Board":"Clear")};
    case Trial::awning:return {
        line("%s    %s    Bucket %.3f L    Spill %.3f L",f?"Rain":"Dry",g?"Canopy":"Open",a,b),
        line("%s cup %.3f kg    Rain %.3f kg/s    Caught %.3f kg",h?"Yard":"Shelf",c,d,e)};
    case Trial::openings:return {
        line("Door %+.3f    Flue %+.3f    Side %+.3f    Total %.3f m3/s",a,b,c,d),
        line("Tracer %.3f emitted    %.3f outdoors    %.3f back    Wind %.0f",g,e,f,h)};
    case Trial::breath:return {
        line("Probe %.2f m    Interface %.2f m    %.2f C    O2 %.2f %%",a,b,c,d),
        line("Tracer %.4f    Light %.2f %%    Low %.3f    High %.3f",e,f,g,h)};
    case Trial::hillside:return {
        line("Tracer    Valley %.3f    Porch %.4g    Uphill %.4g",a,b,c),
        line("Link %+.3f m3/s    Intake %.3g/s    Gap %.0f    %s",e,d,f,h?"Shifted":"Home")};
    case Trial::settlement:return {
        line("%s    %.0f fires    %.0f samples    %.0f pairs    %.0f puffs",h?"Shared":"Sweep",a,b,d,c),
        line("Tracer %.3f emitted    %.3f back    %.3f indoors",e,f,g)};
    case Trial::charges:return {
        line("%s    %.3f / %.3f g burnt    %.3f mg soot    Wind %.0f m/s",g?"On":"Off",a*1000,b*1000,f*1e6,h),
        line("%.2f kJ    Radiant %.2f kJ    Material %.2f kJ",c*.001,d*.001,e*.001)};
    case Trial::breach:return {
        line("North %.2f kg    South %.2f kg    Supply %.2f kg",a,b,c),
        line("Flow %+.4f m3/s    Error %.2g kg    %s    %s",e,f,g?"Cut":"Sealed",h?"Bypass":"No bypass")};
    default:throw std::invalid_argument("unknown site");
    }
}
} // namespace clearing::shared
