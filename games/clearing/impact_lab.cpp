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
    records::valid(kit>=1 && kit<=6 && finish<std::size(rebound));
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
    }
}
const char *ImpactLab::name() const {
    constexpr const char *names[]={"Opposed","Touching","30 mm gaps","3D fork","Both rows","Pyramid"};
    return names[kit-1];
}
double ImpactLab::bounce() const {return rebound[finish];}
void ImpactLab::advance() {
    if(resting()) return;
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
const char *ImpactLab::key(int k) {
    if(k>='1' && k<='6') {
        *this=ImpactLab(k-'0',finish);
        return "Ready   /   P  Run";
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
    w.put(0x31504d49); // IMP1
    w.put(kit);w.put(finish);w.put(selection);w.put(ticks);w.put(released);w.put(nudged);
    w.put(records::checksum(w.data));
    return std::move(w.data);
}
ImpactLab ImpactLab::restore(records::View data) {
    using records::valid;
    valid(data.size()==32 && records::checksum(data.first(28))==records::Reader{data.last(4)}.get());
    records::Reader r{data.first(28)};
    valid(r.get()==0x31504d49);
    auto trial=r.get();
    ImpactLab lab(trial,r.get());
    lab.selection=r.get();
    auto target=r.get();
    auto open=r.get();
    valid(open<=unsigned(lab.stack()));
    lab.released=open;
    auto tap=r.get();
    valid(tap<=unsigned(lab.stack()));
    if(tap) lab.tap();
    valid(lab.selection<lab.samples.size() && target<=lab.duration());
    while(lab.ticks<target) lab.advance();
    return lab;
}
} // namespace clearing
