#include "replay_station.hpp"
#include "controls.hpp"
#include "living_sites.hpp"
#include "land_sites.hpp"
#include "air_drive_sites.hpp"
#include "geometry_sites.hpp"
#include "chamber_water.hpp"
#include "crown_water.hpp"
#include "dry_fork.hpp"
#include "gallery_air.hpp"
#include "lakes.hpp"
#include "river_reach.hpp"
#include "rock_site.hpp"
#include "terrain_air_site.hpp"
#include "watershed.hpp"
#include "grid_encoding.hpp"
#include "sculpt.hpp"
#include "activation_fixture.hpp"
#include "address_prefix.hpp"
#include "basin_spill.hpp"
#include "clock_replay.hpp"
#include "compound_mass.hpp"
#include "combustion_air.hpp"
#include "drift_air.hpp"
#include "regional_air.hpp"
#include "regions.hpp"
#include "evidence.hpp"
#include "fabric_replay.hpp"
#include "frame_replay.hpp"
#include "grove_water.hpp"
#include "river_beam.hpp"
#include "shaft_network.hpp"
#include "swell.hpp"
#include "terrain_receipts.hpp"
#include "thermal_core.hpp"
#include <cstdio>
#include <variant>

namespace clearing::shared {
namespace {
using namespace spatial;
using namespace spatial::mechanics;
using records::valid;
using Values=std::array<double,8>;
constexpr double dt=1./60;
constexpr unsigned limit=512;
struct StaticExperiment {
    void advance(unsigned) {}
};

struct Clocks {
    WorldCalendar calendar{};
    clock_trial::Escapement tall{clock_trial::Design::tower(),{{0,3.125,0}}};
    clock_trial::Escapement small{clock_trial::Design::caseClock(),{{0,1.625,0}}};
    bool key(int k) {
        using Profile=WorldCalendar::Profile;
        if(k=='F')calendar.pause(!calendar.paused());
        else calendar.select(calendar.profile()==Profile::normal?Profile::fast:Profile::normal);
        return true;
    }
    void advance(unsigned) {
        for(int sub=0;sub<2;++sub)if(calendar.advance(WorldCalendar::unitsPerSecond/120)) {
            tall.advance(dt/2);
            small.advance(dt/2);
        }
    }
    Values sample() const {
        constexpr double scale=1./WorldCalendar::unitsPerSecond;
        return {double(tall.beats()),double(small.beats()),calendar.physical()*scale,
                calendar.calendar()*scale,double(calendar.profile()),double(calendar.paused()),
                tall.drop(),small.drop()};
    }
};

struct Cord {
    fabric_trial::Cloth rope{{{{0,2,0},{},.25,true},{{0,1.4,0},{},.25}},{{0,1,.5,25}}};
    bool gravity{},pull{};
    bool key(int k) {
        if(k=='V')gravity=!gravity;
        else pull=!pull;
        return true;
    }
    void advance(unsigned) {
        for(int i=0;i<10;++i)rope.step(dt/10,.05,1,{0,pull?-1.:0.,0},gravity?9.81:0.);
    }
    Values sample() const {
        auto &node=rope.nodes[1];
        return {2-node.x.y,node.v.y,double(gravity),double(pull),rope.energy(0,gravity?9.81:0.)};
    }
};

struct Net {
    fabric_trial::Cloth grid;
    bool loaded{},drag=true;
    double reaction{},heat{};
    Net() {
        auto join=[&](size_t a,size_t b,double k) {
            grid.links.push_back({a,b,length(grid.nodes[b].x-grid.nodes[a].x),k});
        };
        for(unsigned j=0;j<5;++j)for(unsigned i=0;i<7;++i) {
            bool fixed=(i==0 || i==6) && (j==0 || j==4);
            size_t n=grid.nodes.size();
            grid.nodes.push_back({{.2*i,1.75,.2*j},{},.04,fixed});
            if(i)join(n,n-1,350);
            if(j)join(n,n-7,350);
            if(i && j){join(n,n-8,180);join(n-1,n-7,180);}
        }
    }
    bool key(int k) {
        if(k=='V')loaded=!loaded;
        else drag=!drag;
        return true;
    }
    void advance(unsigned) {
        for(int i=0;i<6;++i) {
            auto q=grid.step(dt/6,drag?.95:.2,17,{0,loaded?-9.81:0.,0});
            reaction=q.reaction.y;
            heat+=q.heat;
        }
    }
    Values sample() const {
        return {1.75-grid.nodes[17].x.y,reaction,heat,loaded?9.81:0.,drag?.95:.2};
    }
};

struct Span : StaticExperiment {
    frame_trial::Tie tie{.025,.005,5e6};
    double load{};
    std::optional<frame_trial::Impact> hit;
    Span(){apply();}
    void apply() {
        Vec pivot{0,1.25,0};
        Body3 deck{31,1,Solid::box,{2,.125,.5},500,{pivot+Vec{1,0,0}}};
        hit=frame_trial::loadSpan(tie,deck,pivot,1.875,load,0);
    }
    bool key(int k) {
        if(tie.broken)return false;
        if(k=='X') {
            if(tie.thickness==.003)return false;
            tie.thickness=.003;
        } else load=load?0.:180.;
        apply();
        return true;
    }
    Values sample() const {
        return {tie.load,tie.width*tie.thickness*tie.strength,load,double(tie.broken),
                hit?hit->seconds:0.,hit?hit->loss:0.};
    }
};

struct Strike : StaticExperiment {
    bool tumble;
    Values measured{};
    explicit Strike(bool spin):tumble(spin){}
    bool key(int k) {
        if(tumble) {
            Body3 block{43,2,Solid::box,{.625,.5,.375},400,
                Rigid::rotation({0,0,1},.26,{0,1.75,0}).compose(Rigid::rotation({1,0,0},.44)),
                {.25,-2.5,.125},{.5,.37,-.6}};
            double restitution=k=='K'?.4:0.;
            auto hit=frame_trial::drop(block,0,restitution,dt/4);
            measured={hit.time,hit.impulse,hit.loss,hit.speed,restitution,block.velocity.y};
        } else {
            Body3 post{32,1,Solid::box,{.375,1.25,.25},480};
            double lean=std::atan(.375/1.25)+(k=='K'?.05:-.05);
            auto hit=frame_trial::release(post,{}, {-.1875,.625,0},-lean,0);
            measured={hit.seconds,hit.impulse,hit.loss,lean,hit.angle,hit.point.x};
        }
        return true;
    }
    Values sample() const {return measured;}
};

struct Heap {
    // Keep the survey pad's original arithmetic frame. Moving these simultaneous
    // contacts to the origin changes rounded separations and solver convergence.
    static constexpr Vec origin{-307.5,68,1231.5};
    static constexpr double radius=.0625,w=3*radius,d=2*radius;
    std::shared_ptr<const Domains> supports;
    std::vector<Body3> grains;
    BallRest rest;
    bool open{};
    double loss{},reaction{};
    unsigned released{};
    Heap() {
        auto slab=[](DomainId id,Box b) {
            return Domain{id,0,{origin},std::make_shared<const Obstacles>(Scene{{{1,b,0}}, {}})};
        };
        std::array fixed{slab(41,{{-2.5,-1,-1.5},{1.5,0,1.5}}),
                         slab(42,{{-.25,-1,-1},{-w,1,1}}),
                         slab(43,{{-1.5,-1,-.25},{1.5,1,-d}}),
                         slab(44,{{-1.5,-1,d},{1.5,1,.25}}),
                         slab(45,{{w,-1,-1},{.25,1,1}})};
        supports=Domains::paged(1,fixed);
        auto ball=[&](Vec p) {
            constexpr double density=.125/(4./3*std::numbers::pi*radius*radius*radius);
            grains.push_back({grains.size()+1,1,Solid::ball,{radius,0,0},density,{origin+p}});
        };
        for(double x:{-d,0.,d})for(double z:{-radius,radius})ball({x,radius,z});
        for(double x:{-radius,radius})ball({x,(1+std::sqrt(2.))*radius,0});
    }
    bool key(int) {
        if(open)return false;
        supports=supports->updated(1,{},std::array<DomainId,1>{45});
        open=true;
        return true;
    }
    void advance(unsigned) {
        // Only the short post-release trajectory stays inside the measured support region.
        if(released>=35)return;
        for(int i=0;i<4;++i) {
            auto q=settleRegion(grains,dt/4,{0,-9.81,0},*supports,
                                {origin+Vec{-1,-.125,-.5},origin+Vec{1.25,.75,.5}},&rest);
            loss+=q.lossJ+q.integrationJ;
            reaction=4*q.wallImpulse.y/dt;
        }
        if(open)++released;
    }
    Values sample() const {
        unsigned count=0;
        for(auto &b:grains)count+=b.pose.origin.x-origin.x>w+radius;
        return {double(count),reaction,loss,double(open),released*dt};
    }
};

struct GearRing {
    static constexpr double phase=std::numbers::pi/36;
    ShaftNetwork net{std::vector<SpurStation>{{1,0,0,24,0},{2,.75,0,36,phase},
                                             {3,.75,.75,24,0},{4,0,.75,36,phase}}};
    bool drive{},load{};
    bool key(int k) {
        if(k=='V')drive=!drive;
        else load=!load;
        std::array<Inputs,4> u{{{drive?10.:0.},{0,0,load?3.:0.},{},{0,0,load?1.5:0.}}};
        net.controls(u);
        return true;
    }
    void advance(unsigned) {net.advance(dt);}
    Values sample() const {
        return {net.read(0).speed,net.read(1).speed,net.kinetic(),net.ledger().useful,
                double(drive),double(load)};
    }
};

struct WindWater {
    examples::Swell sea{std::vector<double>(48,2)};
    bool wind=true;
    double speed=10;
    bool key(int k) {
        if(k=='V')wind=!wind;
        else speed=-speed;
        return true;
    }
    void advance(unsigned) {
        std::array<double,47> stress;
        stress.fill(wind?speed:0.);
        sea.advance(stress);
    }
    Values sample() const {
        auto flow=sea.velocity(24);
        return {flow.upper,flow.deep,sea.rise(47)*1000,wind?speed:0.,sea.ledger().work};
    }
};

namespace wx=examples::weather;
struct Front {
    // The laboratory uses a repeatable control surface and native habitat inputs.
    // Rain/snow partition and depletion are solved from those inputs at every hour.
    wx::WeatherRegion region;
    bool warm{},east=true;
    unsigned hour{};
    double exported{};
    Front():Front(Geology(4000,384,3701,3701,true,Geology::Layout::riverlands)){}
    explicit Front(const Geology &g):
        region(g,{352,0,416},[&](double x,double z){return double(g.surface(int(x),int(z)));}){}
    bool key(int k) {
        if(k=='V')warm=!warm;
        else east=!east;
        return true;
    }
    void advance(unsigned tick) {
        if(tick%60)return;
        auto f=wx::front(hour++);
        if(warm)f.referenceC=18;
        if(!east)f.eastFraction=0;
        for(auto flux:region.hour(f))exported+=flux.exported;
    }
    Values sample() const {
        Values r{};
        for(auto s:region.stores) {
            r[0]+=s.snow+s.ice;
            r[1]+=s.runoff;
            r[2]+=s.cloud;
            r[3]+=s.film+s.vapour;
        }
        r[4]=exported;
        for(unsigned i=0;i<5;++i)r[i]/=region.stores.size();
        r[5]=hour;r[6]=warm;r[7]=east;
        return r;
    }
};

namespace grove=examples::grove;
struct Woodland {
    static grove::Plot start() {
        grove::Canopy canopy;
        for(unsigned i=0;i<80;++i)canopy.add(.09,Rock::soil);
        return grove::Plot::start(canopy,18,50,20);
    }
    grove::Plot plot=start();
    double loss{},drag{};
    unsigned days{};
    bool supply{};
    bool key(int k) {
        if(k=='V')supply=!supply;
        else plot.cover=0;
        return true;
    }
    void advance(unsigned tick) {
        if(tick%60)return;
        auto f=plot.day({20,wx::capacity(20)*.45,4,supply?2.:0.});
        drag=f.dragPa;
        loss+=f.transpired+f.evaporated;
        ++days;
    }
    Values sample() const {
        return {plot.soil,plot.tank,plot.cover*100,loss,drag,double(days),double(supply)};
    }
};

struct FreeBeam {
    using Beam=examples::RiverBeam;
    std::optional<Beam> beam;
    unsigned age{};
    bool key(int k) {
        if(beam)return false;
        Scene bed;
        bed.items.push_back({1,Box{{0,0,-1},{36,1,1}},0});
        Domain d{12,0,{},std::make_shared<const Obstacles>(bed)};
        OpenChannel channel(Beam::n,2,Domains(1,{&d,1}),{},Beam::dx);
        for(unsigned i=0;i<Beam::n;++i) {
            double m=i<12?1400:750;
            channel.pour(i,{m,m*WaterPool::specificHeat*(i<12?24.:12.)});
        }
        MaterialAssembly wood(SolidGeometry::boxes,50,{},{{Beam::stock,600,1700,.13,12}},0);
        beam.emplace(channel,wood,Beam::State{13,1.71,k=='J'?0.:.1});
        return true;
    }
    void advance(unsigned) {
        if(beam && age<300){beam->advance();++age;}
    }
    Values sample() const {
        if(!beam)return {};
        auto &m=beam->motion();
        double water=0,litres=0;
        for(unsigned i=0;i<Beam::n;++i) {
            water+=beam->cell(i).water.kg;
            litres+=beam->section(i).volume*1000;
        }
        return {m.x,m.y,m.angle,m.omega,water,litres,age*dt};
    }
};

Liquid water(double kg) {return {kg,kg*WaterPool::specificHeat*20};}

struct Basin : StaticExperiment {
    SettledBasin tank{{{{0,0,0},{1,3,1}},{{1,1,0},{2,3,1}},{{2,2,0},{3,3,1}}}};
    Liquid reserve=water(6000);
    Basin(){auto q=reserve.take(2000);tank.pour(q);}
    bool key(int k) {
        if(k=='J') {
            if(tank.inventory().kg<250)return false;
            tank.drain(250,reserve);
        } else {
            if(reserve.kg<250)return false;
            auto q=reserve.take(250);
            tank.pour(q);
            reserve.add(q);
        }
        return true;
    }
    Values sample() const {
        auto probe=tank.sample({.5,.125,.5}).value();
        return {tank.inventory().kg,tank.level(),probe.depth,probe.gaugePa,reserve.kg};
    }
};

struct Settling {
    SettledBasin donor{{{{0,2,0},{.25,3,.25}}}};
    static SpillField tray() {
        std::vector<double> floor(64,.3);
        floor[0]=floor[1]=floor[8]=floor[9]=0;
        return SpillField(8,8,.25,1,floor,{9,1.5,.04,.01,{},false});
    }
    BasinSpill field{tray()};
    double correction{};
    Settling() {
        auto q=water(12);
        donor.pour(q);
        valid(field.settle().result==BasinSpill::Result::accepted);
    }
    bool key(int) {
        if(!field.resting() || donor.inventory().kg<4)return false;
        field.feed(donor,4);
        correction=0;
        return true;
    }
    void advance(unsigned) {
        if(field.resting())return;
        field.advance();
        if(field.resting())correction=field.settle().absoluteKg;
    }
    Values sample() const {
        double wet=0;
        for(int i=0;i<64;++i)wet+=field.tile(i).water.kg;
        return {wet,donor.inventory().kg,12-wet-donor.inventory().kg,double(field.compact()),correction};
    }
};

struct Core : StaticExperiment {
    using Granite=formations::ThermalCore;
    Granite rock{Geology{}};
    unsigned reading{};
    double exported{};
    static constexpr Granite::Key point{1,2,3};
    bool key(int k) {
        if(k=='X')return rock.bore(100,100);
        if(k=='R')return rock.repair();
        if(k=='C' && !reading)return false;
        if(reading)exported+=rock.retire(point);
        reading=k=='C'?0:reading%3+1;
        if(reading)valid(rock.record(point,reading==3?std::nullopt:std::optional(reading==1?0.:25.)));
        return true;
    }
    Values sample() const {
        auto q=rock.summaries().all();
        return {double(rock.material().leaves),double(rock.thermal().leaves),rock.stock().mass,
                double(reading),q.total,exported,double(q.unknown>0)};
    }
};

struct SignedAddress : StaticExperiment {
    Cell x=-1;
    unsigned bits=4;
    bool key(int k) {
        if(k=='R')x=-x-1;
        else if(k=='V')bits=bits==12?4:bits+4;
        else x+=k=='K'?1:-1;
        return true;
    }
    Values sample() const {
        auto lower=x*pitch;
        auto cell=spatial::index(lower);
        valid(cell==x && spatial::index(lower-.5*pitch)==x-1);
        auto a=prefix::split(cell,bits);
        auto c=prefix::directed(cell);
        return {double(x),double(prefix::unrank(a.base)),double(a.offset),double(c.negative),
                double(c.magnitude),double(bits),double(prefix::join(a,bits)),double(c.decode())};
    }
};

struct Evidence : StaticExperiment {
    static constexpr Box near{{0,0,0},{1,1,1}},far{{8,0,0},{9,1,1}};
    Journal log{};
    Revision prepared=1;
    unsigned edits{},rebuilds{};
    bool reusable=true;
    bool key(int k) {
        if(k=='C') {
            prepared=log.revision();
            reusable=true;
            ++rebuilds;
        } else {
            spatial::Support area{k=='X'?near:far,{}};
            log=log.stage(log.revision(),1,{{1,Channel::geometry,area,area}});
            edits+=k=='X';
            // Recreate a worker ticket from its original revision. The bounded
            // journal decides whether publication of that cut is still safe.
            EvidenceLine line;
            EvidenceSlot<Revision,Channel::geometry> slot(0,near);
            auto ticket=slot.request(line,Journal(prepared));
            reusable=bool(slot.publish(ticket,line,log,prepared));
        }
        return true;
    }
    Values sample() const {
        return {double(log.revision()),double(prepared),double(edits),double(rebuilds),
                double(reusable),double(log.records().size())};
    }
};

struct Sweep : StaticExperiment {
    double x=0;
    bool tree{};
    bool key(int k) {
        if(k=='V')tree=!tree;
        else x+=k=='J'?-.25:.25;
        return true;
    }
    Values sample() const {
        std::array<Box,33> boxes;
        for(unsigned i=0;i<32;++i)boxes[i]={{i*1.5,0,0},{i*1.5+1,1,1}};
        boxes.back()={{x,0,0},{x+.5,1,1}};
        unsigned positive=0;
        auto work=candidatePairs(boxes,tree?PairSearch::hierarchy:PairSearch::adaptive,
            [&](size_t a,size_t b) {positive+=volume(intersection(boxes[a],boxes[b]))>0;});
        // Static supports are disjoint. A moving probe against their grouped
        // bounds must find every closed candidate, including face contacts.
        std::array<RegionEntry,32> fixed;
        for(unsigned i=0;i<fixed.size();++i)fixed[i]={boxes[i],i};
        RegionIndex grouped(fixed,8);
        auto hit=[&](Box b){return overlaps(b,boxes.back());};
        unsigned hits=0;
        auto q=grouped.visit(hit,[&](unsigned id){hits+=hit(boxes[id]);});
        valid(hits==work.pairs);
        return {double(work.pairs),double(positive),double(work.visits),double(work.branches),
                x,double(tree),double(q.entries),double(q.skipped)};
    }
};

struct Mass : StaticExperiment {
    double x=.5;
    bool steel=true;
    bool key(int k) {
        if(k=='V')steel=!steel;
        else {
            auto next=x+(k=='J'?-.125:.125);
            if(next<0 || next>.875)return false;
            x=next;
        }
        return true;
    }
    Values sample() const {
        MaterialAssembly parts(SolidGeometry::boxes,1,{},
            {{{{0,0,0},{1,.125,.25}},600,1700,.13,12},
             {{{x,.125,0},{x+.125,.25,.125}},steel?7800.:600.,450,80,12}},0);
        auto m=compoundMass(parts,1);
        return {m.kg,m.centre.x,m.diagonal.x,m.diagonal.y,m.diagonal.z,m.xy,m.xz,m.yz};
    }
};

struct Stock : StaticExperiment {
    terrain_trial::Stock<terrain_trial::Prefix> inventory;
    static constexpr terrain_trial::Point source{-1,-256,0};
    Stock(){valid(inventory.dig(-1,-256,0));}
    bool key(int k) {
        if(k=='R')return inventory.replace(-1,-256,0);
        if(k=='B')return inventory.dig(-1,-256,0);
        if(!inventory.count())return false;
        if(!inventory.objects())valid(inventory.individual(source,true));
        auto id=inventory.index().find(source)->id;
        return inventory.heat(source,id,inventory.revision(),2000000);
    }
    Values sample() const {
        auto part=inventory.parcel(-1,-256,0);
        double corner=0;
        if(part) {
            auto &b=part->solid().body;
            auto probe=b.worldSample({.25,.25,.25});
            valid(probe!=nullptr);
            corner=b.degrees(probe->value);
        }
        return {inventory.inventory().mass,inventory.pooledInventory().mass,corner,
                double(inventory.revision()),double(inventory.objects()),
                part?part->budget().supplied:0.};
    }
};

struct Shutter : StaticExperiment {
    double x=.25;
    bool key(int k) {
        auto next=x+(k=='J'?-.125:.125);
        if(next<0 || next>1)return false;
        x=next;
        return true;
    }
    Values sample() const {
        Scene scene;
        scene.items.push_back({1,Box{{x,0,.5},{x+1,1,.625}},0});
        Box passage{{0,0,0},{1,1,1}};
        auto opening=scene.opening(passage,2).value();
        auto paths=scene.passages(passage,2).value();
        Obstacles index(scene);
        return {opening.area,double(paths.size()),x,
                double(index.distance({.5,.5,0},{0,0,1},1).has_value())};
    }
};

struct Sleeping {
    examples::activity::Stand stand{8};
    MaterialActivity bodies{examples::activity::stock(8)};
    MaterialActivity::Step last{};
    bool dropped{},shifted{};
    bool key(int k) {
        if(k=='X') {
            if(dropped)return false;
            stand.drop(1);
            dropped=true;
        } else {
            stand.shift(1,shifted?-.25:.25);
            shifted=!shifted;
        }
        return true;
    }
    void advance(unsigned) {
        last=bodies.advance(MaterialActivity::maxStep,stand.fixed,stand.log);
    }
    Values sample() const {
        auto t=bodies.time(1);
        return {double(last.sleeping),double(last.evaluated),double(last.solved),
                double(stand.log.revision()),bodies.body(1).centre(1).y,
                double(t.physical-t.evaluated)/WorldCalendar::unitsPerSecond};
    }
};

#include "atmosphere_controls.inl"
#include "spatial_controls.inl"
#include "terrain_controls.inl"
using Model=std::variant<Control,LivingSite,LandSite,AirDriveSite,GeometrySite,Cargo,BlockEdit,Sculpted,
                         survey::Arch,survey::River,survey::Chamber,survey::Tarns,survey::Fork,
                         survey::Hollow,survey::Summit,survey::Roof,survey::Passage,
                         atmosphere::Pages,atmosphere::Partition,atmosphere::Wind,atmosphere::Buoyant,
                         atmosphere::Exterior,atmosphere::Drift,atmosphere::Resolution,atmosphere::Oxygen,
                         atmosphere::Selective,atmosphere::Renewals,atmosphere::Deferred,atmosphere::Frequency,atmosphere::Diffusion,
                         Clocks,Cord,Net,Span,Strike,Heap,GearRing,WindWater,Front,Woodland,
                         FreeBeam,Basin,Settling,Core,SignedAddress,Evidence,Sweep,Mass,Stock,Shutter,Sleeping>;

Model create(Trial id) {
    if(id>=Trial::closest && id<=Trial::oakStock)return GeometrySite(id);
    if(id>=Trial::sourceAir && id<=Trial::toothDrive)return AirDriveSite(id);
    if(id>=Trial::caveSurvey && id<=Trial::massif)return LandSite(id);
    if(unsigned(id)>=160 && unsigned(id)<=179)return LivingSite(id);
    if(unsigned(id)>=130 && unsigned(id)<=135)return Control(id);
    switch(id) {
        case Trial::notch:return survey::Arch{false};
        case Trial::backwater:return survey::Arch{true};
        case Trial::riverCut:return survey::River{};
        case Trial::chamber:return survey::Chamber{};
        case Trial::tarn:return survey::Tarns{};
        case Trial::forkGate:return survey::Fork{};
        case Trial::hollow:return survey::Hollow{};
        case Trial::summit:return survey::Summit{};
        case Trial::shaftWind:return survey::Roof{};
        case Trial::gallery:return survey::Passage{};
        case Trial::clock:return Clocks{};
        case Trial::cord:return Cord{};
        case Trial::cloth:return Net{};
        case Trial::tie:return Span{};
        case Trial::tipping:return Strike{false};
        case Trial::tumble:return Strike{true};
        case Trial::grains:return Heap{};
        case Trial::gears:return GearRing{};
        case Trial::swell:return WindWater{};
        case Trial::weather:return Front{};
        case Trial::grove:return Woodland{};
        case Trial::pitching:return FreeBeam{};
        case Trial::basin:return Basin{};
        case Trial::settled:return Settling{};
        case Trial::core:return Core{};
        case Trial::address:return SignedAddress{};
        case Trial::evidence:return Evidence{};
        case Trial::bounds:return Sweep{};
        case Trial::inertia:return Mass{};
        case Trial::stock:return Stock{};
        case Trial::aperture:return Shutter{};
        case Trial::activity:return Sleeping{};
        case Trial::cargo:return Cargo{};
        case Trial::blockEdit:return BlockEdit{};
        case Trial::sculpted:return Sculpted{};
        case Trial::pages:return atmosphere::Pages{};
        case Trial::partition:return atmosphere::Partition{false};
        case Trial::cache:return atmosphere::Partition{true};
        case Trial::barrier:return atmosphere::Wind{};
        case Trial::buoyant:return atmosphere::Buoyant{};
        case Trial::exterior:return atmosphere::Exterior{};
        case Trial::drift:return atmosphere::Drift{};
        case Trial::resolution:return atmosphere::Resolution{};
        case Trial::oxygen:return atmosphere::Oxygen{};
        case Trial::selective:return atmosphere::Selective{};
        case Trial::renewals:return atmosphere::Renewals{};
        case Trial::deferred:return atmosphere::Deferred{};
        case Trial::frequency:return atmosphere::Frequency{};
        case Trial::diffusion:return atmosphere::Diffusion{};
        default:throw std::invalid_argument("No control for this station");
    }
}

} // namespace

unsigned replayTickLimit(Trial id) {
    if(id<=Trial::range || id==Trial::lightBob || id==Trial::heavyBob)return 0;
    if(id>=Trial::sourceAir && id<=Trial::residualAir)return 4*60;
    if(id==Trial::bearingDrive || id==Trial::toothDrive)return 15*60;
    if(id==Trial::pane || id==Trial::tap || id==Trial::panSound)return 180*60;
    if(unsigned(id)>=100 && unsigned(id)<=113)return 4*60;
    switch(id) {
        case Trial::plumes:return 2*60;
        case Trial::observer:return 10*60;
        case Trial::plane:case Trial::twins:case Trial::workshop:case Trial::population:return 30*60;
        case Trial::clock:return 600*60;
        case Trial::cloth:return 18*60;
        case Trial::grove:return 120*60;
        case Trial::weather:return 42*60;
        case Trial::activity:return 20*60;
        case Trial::summit:return 30*60;
        case Trial::pitching:case Trial::grains:return 30*60;
        default:return 60*60;
    }
}
struct ReplayStation::State {
    struct Event {unsigned tick,key;};
    Trial id;
    Model model;
    std::string_view keys;
    unsigned ticks{};
    std::vector<Event> events;
    bool stale{};
    explicit State(Trial t):id(t),model(create(t)) {
        for(auto &s:stations)if(s.id==id)keys=s.keys;
        valid(!keys.empty());
    }
};
ReplayStation::ReplayStation(Trial id):data(std::make_unique<State>(id)){}
ReplayStation::~ReplayStation()=default;
ReplayStation::ReplayStation(const ReplayStation &s):data(std::make_unique<State>(*s.data)){}
ReplayStation &ReplayStation::operator=(const ReplayStation &s) {
    if(this!=&s)data=std::make_unique<State>(*s.data);
    return *this;
}
ReplayStation::ReplayStation(ReplayStation &&) noexcept=default;
ReplayStation &ReplayStation::operator=(ReplayStation &&) noexcept=default;
void ReplayStation::materialize() const {
    if(data->stale) {
        auto recovered=restore(data->id,checkpoint());
        data.swap(recovered.data);
    }
}
bool ReplayStation::transition(int key,Measurement &reading) noexcept {
    // No solver can modify the accepted input prefix. One command appends
    // at most one event. A failed reconstruction can be retried, since
    // reading and checkpoint() need only the committed prefix and cursor.
    if(key && data->events.size()>=limit)return false;
    const auto count=data->events.size();
    const auto tick=data->ticks;
    try {
        if(key)valid(this->key(key));
        else advance();
        auto values=sample();
        for(double value:values)valid(std::isfinite(value));
        const bool running=reading.running && !complete();
        reading.values=values;
        reading.steps=data->ticks;
        reading.running=running;
        return true;
    } catch(...) {
        data->ticks=tick;
        if(data->events.size()>count)data->events.pop_back();
        data->stale=true;
        return false;
    }
}
bool ReplayStation::key(int k) {
    if(k<'A' || k>'Z' || data->keys.find(char(k))==std::string_view::npos ||
       data->events.size()>=limit || complete())return false;
    // Establish storage before touching the numerical owner. Bound geometric
    // growth by the declared number of commands in a recipe.
    if(data->events.size()==data->events.capacity())
        data->events.reserve(std::min<std::size_t>(limit,std::max<std::size_t>(1,2*data->events.size())));
    if(!std::visit([&](auto &trial){return trial.key(k);},data->model))return false;
    data->events.push_back({data->ticks,unsigned(k)});
    return true;
}
unsigned ReplayStation::steps() const {return data->ticks;}
bool ReplayStation::complete() const {
    materialize();
    auto &m=data->model;
    if(auto b=std::get_if<FreeBeam>(&m);b && b->age>=300)return true;
    if(auto g=std::get_if<Heap>(&m);g && g->released>=35)return true;
    return data->ticks>=replayTickLimit(data->id);
}
void ReplayStation::advance() {
    if(complete())return;
    std::visit([&](auto &trial){trial.advance(data->ticks+1);},data->model);
    ++data->ticks;
}
Values ReplayStation::sample() const {
    materialize();
    return std::visit([](auto &trial){return trial.sample();},data->model);
}
save::Bytes ReplayStation::checkpoint() const {
    records::Writer w;
    w.put(0x314c5052); // RPL1 binds IDs, recipes, action order, rate and horizons.
    w.put(unsigned(data->id));
    w.put(data->ticks);
    w.put(unsigned(data->events.size()));
    for(auto e:data->events){w.put(e.tick);w.put(e.key);}
    records::seal(w);
    return std::move(w.data);
}
ReplayStation ReplayStation::restore(Trial id,records::View bytes) {
    auto r=records::openChecked(bytes);
    valid(r.get()==0x314c5052 && r.get()==unsigned(id));
    unsigned ticks=r.get(),count=r.get();
    valid(ticks<=replayTickLimit(id) && count<=limit && r.rest.size()==8*count);
    ReplayStation trial(id);
    trial.data->events.reserve(count);
    auto seek=[&](unsigned tick) {
        valid(tick>=trial.data->ticks && tick<=ticks);
        while(trial.data->ticks<tick){valid(!trial.complete());trial.advance();}
    };
    for(unsigned i=0;i<count;++i) {
        seek(r.get());
        unsigned k=r.get();
        valid(k<128 && trial.key(int(k)));
    }
    seek(ticks);
    return trial;
}

std::array<std::string,2> replayLines(Trial id,const Values &v) {
    if(id>=Trial::closest && id<=Trial::oakStock)return geometryLines(id,v);
    if(id>=Trial::sourceAir && id<=Trial::toothDrive)return airDriveLines(id,v);
    if(id>=Trial::caveSurvey && id<=Trial::massif)return landLines(id,v);
    if(unsigned(id)>=160 && unsigned(id)<=179)return livingLines(id,v);
    if(unsigned(id)>=130 && unsigned(id)<=135)return controlLines(id,v);
    auto line=[](const char *format,auto... args) {
        char text[128]{};
        std::snprintf(text,sizeof(text),format,args...);
        return std::string(text);
    };
    switch(id) {
        case Trial::clock:return {
            line("Beats  tower %.0f  case %.0f    drop %.4f / %.4f m",v[0],v[1],v[6],v[7]),
            line("Physical %.2f s    calendar %.1f s    x%.0f   %s",v[2],v[3],v[4],v[5]?"held":"")};
        case Trial::notch:case Trial::backwater:return {
            line("Pools %.2f / %.2f kg    levels %.3f / %.3f m",v[0],v[1],v[3],v[4]),
            line("Sill %.2f m    flow %.5f m^3/s    stone %.2f kg    rev %.0f",v[2],v[5],v[6],v[7])};
        case Trial::riverCut:return {
            line("Source %.1f kg    receiving %.1f    flight %.1f    spill %.1f",v[0],v[1],v[2],v[3]),
            line("Out %.4f m^3/s    dam %.0f    bypass %.0f    sill cut %.0f",v[4],v[5],v[6],v[7])};
        case Trial::chamber:return {
            line("Pools %.2f / %.2f kg    reserve %.0f    displaced %.3f",v[0],v[1],v[2],v[3]),
            line("Port %.3f m^2    flow %.4f m^3/s    chips %.1f kg    wedge %.0f",v[4],v[5],v[6],v[7])};
        case Trial::tarn:return {
            line("Tarns %.1f / %.1f m^3    divide %.2f m    flow %.3f m^3/s",v[0],v[1],v[2],v[3]),
            line("Soil %.0f m^3    isolated %.1f m^3    reserve %.1f m^3",v[4],v[5],v[6])};
        case Trial::forkGate:return {
            line("Wash %.1f m^3    side %.1f    supply %.1f    flow %.3f m^3/s",v[0],v[1],v[3],v[2]),
            line("Closed %.0f    branch %.0f    soil %.0f m^3    feed %.0f",v[4],v[5],v[6],v[7])};
        case Trial::hollow:return {
            line("Reserve %.1f m^3    crossings %.2f m^3    wet %.0f    regions %.0f",v[0],v[1],v[2],v[3]),
            line("Receiver %.0f    pass %.3f m    trench %.0f    feed %.0f",v[4],v[5],v[6],v[7])};
        case Trial::summit:return {
            line("Reserve %.1f m^3    crossings %.1f m^3    pass %.2f m",v[0],v[1],v[2]),
            line("Stock %.0f m^3    wet %.0f    pages %.0f    sweeps %.0f    feed %.0f",v[3],v[4],v[5],v[6],v[7])};
        case Trial::shaftWind:return {
            line("Vent %.4f m^3/s    wind %.2f m/s    open %.0f    rev %.0f",v[0],v[1],v[4],v[5]),
            line("Inside %.4f m/s    outside %.4f m/s",v[2],v[3])};
        case Trial::gallery:return {
            line("Smoke %.2f g    out %.2f    wind %.1f m/s    shutters %.0f / %.0f",v[0],v[1],v[7],v[5],v[6]),
            line("North %.3f m^3/s    south %.3f    shaft %.3f",v[2],v[3],v[4])};
        case Trial::cord:return {
            line("Length %.4f m   speed %.3f m/s    energy %.3f J",v[0],v[1],v[4]),
            line("Gravity %s    downward load %.0f N",v[2]?"on":"off",v[3])};
        case Trial::cloth:return {
            line("Sag %.4f m   reaction %.3f N    load %.2f N",v[0],v[1],v[3]),
            line("Drag %.2f kg/s    loss %.4f J",v[4],v[2])};
        case Trial::tie:return {
            line("Tie %.1f / %.1f N    end load %.0f N",v[0],v[1],v[2]),
            line("%s    fall %.3f s    impact loss %.2f J",v[3]?"Broken":"Intact",v[4],v[5])};
        case Trial::tipping:return {
            line("Lean %.3f rad    final %.3f rad    strike %.3f s",v[3],v[4],v[0]),
            line("Impulse %.3f N s    lost %.2f J    contact x %.3f m",v[1],v[2],v[5])};
        case Trial::tumble:return {
            line("Restitution %.1f    hit %.3f s    impulse %.2f N s",v[4],v[0],v[1]),
            line("Normal %.3f m/s    after vy %.3f m/s    lost %.2f J",v[3],v[5],v[2])};
        case Trial::grains:return {
            line("Wall %s    past wall %.0f / 8    release %.3f s",v[3]?"open":"closed",v[0],v[4]),
            line("Reaction %.3f N    losses %.5f J",v[1],v[2])};
        case Trial::gears:return {
            line("Ring speeds %.3f / %.3f rad/s    kinetic %.2f J",v[0],v[1],v[2]),
            line("Drive %s    load %s    useful work %.2f J",v[4]?"on":"off",v[5]?"on":"off",v[3])};
        case Trial::swell:return {
            line("Surface %.5f m/s    deep %.5f m/s    rise %.3f mm",v[0],v[1],v[2]),
            line("Wind %.1f m/s    work %.4f J",v[3],v[4])};
        case Trial::weather:return {
            line("Hour %.0f    ice + snow %.2f mm    runoff %.2f mm",v[5],v[0],v[1]),
            line("%s  %s    cloud %.2f    film + vapour %.2f    out %.2f mm",
                v[6]?"Warm":"Front",v[7]?"east":"still",v[2],v[3],v[4])};
        case Trial::grove:return {
            line("Day %.0f    cover %.1f %%    drag %.2f Pa    valve %s",v[5],v[2],v[4],v[6]?"on":"off"),
            line("Soil %.2f    tank %.2f    losses %.2f mm",v[0],v[1],v[3])};
        case Trial::pitching:return {
            line("%.2f s    x %.3f m    y %.3f m    pitch %.4f rad",v[6],v[0],v[1],v[2]),
            line("Water %.1f kg    displaced %.3f L    spin %.4f rad/s",v[4],v[5],v[3])};
        case Trial::basin:return {
            line("Water %.0f kg    reserve %.0f kg    level %.3f m",v[0],v[4],v[1]),
            line("Probe depth %.3f m    gauge %.1f Pa",v[2],v[3])};
        case Trial::settled:return {
            line("Bed %.3f kg    donor %.1f kg    other %.3f kg",v[0],v[1],v[2]),
            line("%s    correction %.7f kg",v[3]?"Compact":"Detailed",v[4])};
        case Trial::core:return {
            line("Leaves    rock %.0f    heat %.0f    stock %.4f kg",v[0],v[1],v[2]),
            v[6]?line("Unavailable    exported %.3f J",v[5]):
            line("%s    stored %.3f J    exported %.3f J",v[3]?"Measured":"Absent",v[4],v[5])};
        case Trial::address:return {
            line("Cell %.0f    base %.0f   offset %.0f    bits %.0f",v[0],v[1],v[2],v[5]),
            line("Directed %s %.0f    join %.0f    decode %.0f",v[3]?"minus":"plus",v[4],v[6],v[7])};
        case Trial::evidence:return {
            line("Revision %.0f   prepared %.0f    history %.0f / 32",v[0],v[1],v[5]),
            line("%s    local edits %.0f    refreshes %.0f",v[4]?"Reusable":"Invalidated",v[2],v[3])};
        case Trial::bounds:return {
            line("x %.2f m    candidates %.0f    positive volume %.0f",v[4],v[0],v[1]),
            line("%s visits %.0f   branches %.0f   region checked %.0f   skipped %.0f",
                 v[5]?"Hierarchy":"Sweep",v[2],v[3],v[6],v[7])};
        case Trial::inertia:return {
            line("Mass %.3f kg    centre x %.4f m    tensor kg m^2",v[0],v[1]),
            line("XX YY ZZ %.3f %.3f %.3f   XY XZ YZ %.3f %.3f %.3f",v[2],v[3],v[4],v[5],v[6],v[7])};
        case Trial::stock:return {
            line("Stock %.0f kg    pooled %.0f kg    objects %.0f",v[0],v[1],v[4]),
            line("Revision %.0f    corner %.2f C    input %.1f MJ",v[3],v[2],v[5]/1e6)};
        case Trial::aperture:return {
            line("Area %.3f m^2    paths %.0f    slide %.3f m",v[0],v[1],v[2]),
            line("Central sight line %s",v[3]?"blocked":"clear")};
        case Trial::activity:return {
            line("Sleeping %.0f / 8    evaluated %.0f    solved %.0f",v[0],v[1],v[2]),
            line("Revision %.0f    centre %.4f m    deferred %.3f s",v[3],v[4],v[5])};
        case Trial::pages:return {
            line("Cells %.0f    pages %.0f    pressure rows %.0f / %.0f",v[0],v[1],v[2],v[3]),
            line("Local %.0f    heat gap %.3g J    reloads %.0f    fire %.0f",v[4],v[5],v[6],v[7])};
        case Trial::partition:return {
            line("Air %.0f    smoke %.0f    rows %.0f / %.0f",v[0],v[1],v[2],v[3]),
            line("Solves %.0f    hits %.0f    fire %.0f    heat %.3f J",v[4],v[5],v[6],v[7])};
        case Trial::cache:return {
            line("Air %.0f    smoke %.0f    rows %.0f / %.0f",v[0],v[1],v[2],v[3]),
            line("Solves %.0f    hits %.0f    fire %.0f    heat %.3f J",v[4],v[5],v[6],v[7])};
        case Trial::barrier:return {
            line("Wind %.2f m/s    at panel %.3f    cells %.0f    builds %.0f",v[0],v[1],v[2],v[3]),
            line("Reused %.0f    panel %.0f    imbalance %.3g m^3/s",v[4],v[5],v[6])};
        case Trial::buoyant:return {
            line("Gas %.1f J    exported %.1f    reserve %.1f    solves %.0f",v[0],v[1],v[2],v[3]),
            line("Hits %.0f    rise %.5f m^3/s    wind %.2f m/s    heat %.0f",v[4],v[5],v[6],v[7])};
        case Trial::exterior:return {
            line("Smoke %.5f g    out %.5f    doses %.0f    records %.0f",v[0],v[1],v[2],v[3]),
            line("Splits %.0f    merges %.0f    wind %.0f    heat %.3f J",v[4],v[5],v[6],v[7])};
        case Trial::drift:return {
            line("Smoke %.3f g    out %.3f    centre %.3f m    sigma %.3f",v[0],v[1],v[2],v[3]),
            line("Wind %.2f m/s",v[4])};
        case Trial::resolution:return {
            line("Unknowns %.0f / %.0f    smoke %.5f / %.5f g",v[0],v[1],v[2],v[3]),
            line("Start cell %.3f / %.3f J    wind %.2f m/s",v[4],v[5],v[6])};
        case Trial::oxygen:return {
            line("Fine %.0f + coarse %.0f vs %.0f fixed    probe %.5f %%",v[0],v[1],v[2],v[3]),
            line("Fixed %.5f %%   gap %.2g m^3    fire %.0f    moved %.0f",v[4],v[5],v[6],v[7])};
        case Trial::selective:return {
            line("Writes %.0f / %.0f    inserts %.0f    adjacent rows %.0f",v[0],v[1],v[2],v[3]),
            line("Gap %.3g J    O2 gap %.3g m^3    fire %.0f    moved %.0f",v[4],v[5],v[6],v[7])};
        case Trial::renewals:return {
            line("Renew %.0f    holds %.0f    shared %.0f    peak %.0f",v[0],v[1],v[2],v[3]),
            line("Wind %.2f m/s    gap %.2g J    O2 gap %.2g m^3",v[4],v[5],v[6])};
        case Trial::deferred:return {
            line("Deferred %.0f    settled %.0f    refresh %.0f    holds %.0f",v[0],v[1],v[2],v[3]),
            line("Wind %.2f m/s    O2 deficit %.4g m^3    fire %.0f    early %.0f",v[4],v[5],v[6],v[7])};
        case Trial::frequency:return {
            line("Heat at 10 / 12 / 20 Hz    %.1f / %.1f / %.1f J",v[0],v[1],v[2]),
            line("Steps %.0f / %.0f / %.0f    wind %.2f m/s    fire %.0f",v[3],v[4],v[5],v[6],v[7])};
        case Trial::diffusion:return {
            line("Owners %.0f    crossings %.0f    doses %.0f    heat %.2f J",v[0],v[1],v[2],v[3]),
            line("Probe gap %.2g J    smoke %.2g g    mix %.0f",v[4],v[5],v[6])};
        case Trial::cargo:return {
            line("Cargo XZ %.3f / %.3f m    %s    hit %.3f m",v[0],v[1],v[2]?"attached":"free",v[3]),
            line("%.0f bit   stride %.0f   far X %.0f   endpoint error %.2g m",v[4],v[5],v[6],v[7])};
        case Trial::blockEdit:return {
            line("Body %.0f kg   piece %.0f kg   revision %.0f   reader %.0f",v[0],v[1],v[2],v[3]),
            line("Blocked %.0f / %.0f    rejected %.0f    fragments %.0f",v[4],v[5],v[6],v[7])};
        case Trial::sculpted:return {
            line("%s %.5f m^3    hit %.4f m    triangles %.0f",v[6]?"Hill":"Stone",v[0],v[1],v[2]),
            line("Mixed %.0f    %s    %s    field %.3g",v[3],v[5]?"Gouged":"Whole",v[7]?"Hit":"Miss",v[4])};
        default:throw std::invalid_argument("No control readout");
    }
}
} // namespace clearing::shared
