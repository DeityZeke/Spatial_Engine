#include "impact_lab.hpp"
#include <numbers>

namespace clearing {
namespace {
constexpr double rebound[]{1.,.9,.8};
constexpr double radius=.11,speed=.8,gap=.54;
constexpr double diameter=2*radius;
constexpr double rim=ImpactLab::outer;
constexpr Box chamber{{-rim,ImpactLab::floorHeight,-rim},{rim,1,rim}};
// The logical rails span the full working section. The short visible
// trim on the tray marks the active faces, as in the plane control.
const Domains &tray(bool released) {
    static const auto closed=[]{
        auto rails=[](double r) {
            Scene s;
            s.items={{1,Box{{-r-.024,0,-1},{-r,1,1}},0},{2,Box{{r,0,-1},{r+.024,1,1}},0},
                     {3,Box{{-1,0,-r-.024},{1,1,-r}},0},{4,Box{{-1,0,r},{1,1,r+.024}},0}};
            return std::make_shared<const Obstacles>(s);
        };
        Scene floor;
        floor.items.push_back({1,Box{{-1,0,-1},{1,ImpactLab::floorHeight,1}},0});
        std::array<Domain,3> parts{{{101,0,{},std::make_shared<const Obstacles>(floor)},
                                    {102,0,{},rails(rim)},{103,0,{},rails(ImpactLab::inner)}}};
        return Domains::paged(1,parts);
    }();
    static const auto open=closed->updated(1,{},std::array<DomainId,1>{103});
    return released?*open:*closed;
}
}

ImpactLab::ImpactLab(unsigned trial,unsigned surface):kit(trial),finish(surface) {
    records::valid(kit>=1 && kit<=7 && finish<std::size(rebound));
    auto sphere=[&](Vec p,double vx=0) {
        constexpr double density=.75/(std::numbers::pi*radius*radius*radius); // 1 kg
        samples.push_back({samples.size()+1,finish+1,mechanics::Solid::ball,{radius,0,0},
                           density,{p},{vx,0,0}});
    };
    constexpr Vec centre{0,.74,0};
    auto lane=[&](double y,double spacing) {
        // Fix the first contact. Move only the four downstream balls.
        sphere({-2.5*diameter-gap,y,0},speed);
        for(int i=0;i<5;++i) sphere({-1.5*diameter+i*spacing,y,0});
    };
    switch(kit) {
    case 1:
        sphere(centre-Vec{diameter+gap,0,0},speed);
        sphere(centre);
        sphere(centre+Vec{diameter+gap,0,0},-speed);
        selection=1;
        break;
    case 2: lane(centre.y,diameter);break;
    case 3: lane(centre.y,diameter+.03);break;
    case 4:
        sphere(centre-Vec{diameter+gap,0,0},speed);
        sphere(centre);
        for(int i=0;i<3;++i) {
            double a=2*std::numbers::pi*i/3;
            sphere(centre+Vec{1,std::cos(a),std::sin(a)}*(diameter/std::sqrt(2.)));
        }
        selection=2;
        break;
    case 5:
        lane(centre.y+.245,diameter);
        lane(centre.y-.245,diameter+.03);
        break;
    case 6:
        for(int k=0;k<3;++k)
            for(int i=0;i<3-k;++i) for(int j=0;j<3-k;++j)
                sphere({(i-1+.5*k)*diameter,floorHeight+radius*(1+k*std::sqrt(2.)),
                        (j-1+.5*k)*diameter});
        selection=unsigned(samples.size()-1);
        break;
    case 7: {
        std::vector<Domain> plates;
        auto slab=[&](DomainId id,Vec centre,double half) {
            Scene scene;
            scene.items.push_back({1,Box{{-half,-.038,-.17},{half,0,.17}},0});
            plates.push_back({id,0,{centre},std::make_shared<const Obstacles>(scene)});
        };
        slab(100,{0,catcher,0},.83);
        for(int i=0;i<3;++i) {
            double x=(i-1)*spacing;
            slab(101+i,{x,seat,0},.18);
            slab(104+i,{x,gate,0},.18);
            for(int j=0;j<3;++j) sphere({x,seat+radius+j*diameter,0});
            sphere({x,gate+radius,0});
        }
        stand=Domains::paged(1,plates);
        rack.emplace(samples);
        // One pre-roll step certifies all supports before the first edit.
        activity=rack->step(World::step/2,{0,-9.81,0},stand,journal);
        samples=rack->bodies();
        selection=4;
        break;
    }
    }
}
const char *ImpactLab::name() const {
    constexpr const char *names[]={"Opposed","Touching","30 mm gaps","3D fork","Both rows","Pyramid","Columns"};
    return names[kit-1];
}
double ImpactLab::bounce() const {return rebound[finish];}
void ImpactLab::advance() {
    if(resting()) return;
    if(columns()) {
        auto next=*rack;
        mechanics::LocalStep q;
        double dissipated=0;
        size_t peakWake=0,seeds=0;
        for(int i=0;i<2;++i) {
            q=next.step(World::step/2,{0,-9.81,0},stand,journal);
            dissipated+=q.lossJ+q.integrationJ;
            if(q.active>peakWake) {peakWake=q.active;seeds=q.seeds;}
        }
        if(peakWake>lastWake) {lastWake=unsigned(peakWake);direct=unsigned(seeds);}
        samples=next.bodies();
        *rack=std::move(next);
        activity=q;
        loss+=dissipated;
        ++ticks;
        return;
    }
    if(stack()) {
        const auto &fixed=tray(released);
        auto next=samples;
        auto support=rest;
        double dissipated=0;
        mechanics::SupportStep q;
        for(int i=0;i<4;++i) {
            q=mechanics::settleRegion(next,World::step/4,{0,-9.81,0},fixed,chamber,&support);
            dissipated+=q.lossJ+q.integrationJ;
        }
        rest=std::move(support);
        samples=std::move(next);
        cached=q.reused;
        loss+=dissipated;
        pairs=q.contacts;
        groups=q.islands;
        peak=q.largestIsland;
        ++ticks;
        return;
    }
    auto q=mechanics::sweepBalls(samples,World::step,{},{bounce()},mechanics::SweepAxis::adaptive);
    ++ticks;
    pairs+=q.hits;
    groups+=q.islands;
    peak=std::max(peak,q.largestIsland);
    loss+=q.lossJ;
}
void ImpactLab::tap() {
    samples.back().impulse({.12,0,0});
    nudged=true;
}
void ImpactLab::release(unsigned slot) {
    DomainId id=101+slot;
    auto &plate=stand->get(id);
    auto version=stand->revision();
    auto next=stand->updated(version,{},{&id,1});
    journal=journal.stage(version,7,{{id,Channel::geometry,Support{*plate.geometry->bounds(),plate.local},{}}});
    stand=std::move(next);
    removed[slot]=ticks+1;
    direct=lastWake=0;
}
const char *ImpactLab::key(int k) {
    if(k>='1' && k<='7') {
        *this=ImpactLab(k-'0',finish);
        return "Ready   /   P  Run";
    }
    if(columns()) {
        if(k=='\t') {selection=(selection+4)%12;return nullptr;}
        if(k=='R') {
            *this=ImpactLab(kit,finish);
            return "All supports restored";
        }
        if(k=='X' || k=='K') {
            unsigned slot=selection/4+(k=='K'?3:0);
            if(resting() || removed[slot]) return "R  Reset supports";
            release(slot);
            return k=='X'?"Base removed    /    P  Run":"Striker released    /    P  Run";
        }
        return nullptr;
    }
    if(stack() && (k=='X' || k=='K')) {
        auto next=ImpactLab(kit,finish);
        next.released=released!=(k=='X');
        if(nudged!=(k=='K')) next.tap();
        next.selection=selection;
        *this=std::move(next);
        if(k=='K') return nudged?"Tap set   /   P  Run":"Tap off   /   P  Run";
        return released?"Side rails released":"Side rails in place";
    }
    if(stack() && (k=='J' || k=='E')) return "X  Change rails    P  Run";
    if(k=='\t') {
        selection=(selection+1)%samples.size();
        return nullptr;
    }
    if(k=='J') {
        auto next=*this;
        try {
            while(!next.resting() && next.hits()==hits()) next.advance();
        } catch(const std::invalid_argument &) {return "Solver limit   /   Home to restart";}
        *this=std::move(next);
        return resting()?"End   /   R  Replay":"Impact   /   .  Step";
    }
    if(k=='R' || k=='E') {
        auto next=ImpactLab(kit,(finish+(k=='E'))%std::size(rebound));
        next.released=released;
        if(nudged) next.tap();
        next.selection=selection;
        *this=std::move(next);
        return "Ready   /   P  Run";
    }
    return nullptr;
}
// A bounded replay checkpoint. A different recipe or solver policy requires
// a new version. Nothing in the recipe depends on camera or host cadence.
save::Bytes ImpactLab::checkpoint() const {
    records::Writer w;
    w.put(columns()?0x32504d49:0x31504d49); // IMP2 adds timed removals
    w.put(kit);w.put(finish);w.put(selection);w.put(ticks);w.put(released);w.put(nudged);
    if(columns()) for(auto tick:removed) w.put(tick);
    w.put(records::checksum(w.data));
    return std::move(w.data);
}
ImpactLab ImpactLab::restore(records::View data) {
    using records::valid;
    valid((data.size()==32 || data.size()==56) &&
          records::checksum(data.first(data.size()-4))==records::Reader{data.last(4)}.get());
    records::Reader r{data.first(data.size()-4)};
    auto magic=r.get();
    auto trial=r.get();
    valid(trial==7 ? magic==0x32504d49 && data.size()==56 : magic==0x31504d49 && data.size()==32);
    ImpactLab lab(trial,r.get());
    lab.selection=r.get();
    auto target=r.get();
    auto open=r.get();
    valid(open<=unsigned(trial==6));
    lab.released=open;
    auto tap=r.get();
    valid(tap<=unsigned(trial==6));
    if(tap) lab.tap();
    valid(lab.selection<lab.samples.size() && target<=lab.duration());
    if(lab.columns()) {
        valid(lab.selection%4==0);
        std::array<unsigned,6> events;
        for(auto &t:events) {t=r.get();valid(t<=target+1 && t<=lab.duration());}
        for(;;) {
            for(unsigned i=0;i<events.size();++i) if(events[i]==lab.ticks+1) lab.release(i);
            if(lab.ticks==target) break;
            lab.advance();
        }
    } else while(lab.ticks<target) lab.advance();
    return lab;
}
} // namespace clearing
