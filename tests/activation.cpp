#include "activation_fixture.hpp"
#include "drift_log.hpp"
#include "geology.hpp"
#include "local_support.hpp"
#include <source_location>
#include <string>

using namespace spatial;
using namespace spatial::mechanics;
using namespace spatial::examples::activity;
namespace {
using Policy=MaterialActivity::Policy;
using Units=MaterialActivity::Units;
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok) throw std::runtime_error("activation line "+std::to_string(loc.line()));
}
void near(double a,double b,std::source_location at=std::source_location::current()) {
    check(std::abs(a-b)<1e-9*(1+std::abs(a)),at);
}
void reject(auto op,std::source_location at=std::source_location::current()) {
    try {op();} catch(const std::invalid_argument &) {return;}
    check(false,at);
}
void compare(const MaterialActivity &a,const MaterialActivity &b) {
    check(a.size()==b.size() && a.clock().physical()==b.clock().physical());
    for(DomainId id=1;id<=a.size();++id) {
        auto &p=a.body(id),&q=b.body(id);
        check(p.velocity(id)==q.velocity(id) && p.centre(id)==q.centre(id));
        check(p.stock().solid().body.pose().x==q.stock().solid().body.pose().x);
        check(p.yawRate(id)==q.yawRate(id) && p.mass(id).kg==q.mass(id).kg && p.revision()==q.revision());
    }
}

struct Pair {
    MaterialActivity actual,ref,scan;
    Stand fixed;
    Pair(unsigned n,unsigned group=1):actual(stock(n)),ref(stock(n),Policy::eager),
        scan(stock(n),Policy::retained),fixed(n,group) {}
    auto step(Units units=1000,std::span<const AppliedLoad> loads={},std::span<const Box> sweeps={}) {
        auto a=actual.advance(units,fixed.fixed,fixed.log,loads,sweeps);
        auto b=ref.advance(units,fixed.fixed,fixed.log,loads,sweeps);
        auto c=scan.advance(units,fixed.fixed,fixed.log,loads,sweeps);
        near(a.normalImpulse,c.normalImpulse);
        compare(actual,scan);
        near(a.normalImpulse,b.normalImpulse);
        near(a.lossJ,b.lossJ);
        check(a.impacts==b.impacts);
        compare(actual,ref);
        return a;
    }
};
void discovery() {
    Pair p(512);
    check(p.step().qualified==512);
    check(!p.step().evaluated);
    // The x=-2 support travels across x=0 to x=66 and returns, with
    // intermediate arrivals visible to the journal even after coalescing.
    p.fixed.shift(0,68);
    p.fixed.shift(0,-68);
    auto q=p.step();
    check(q.evaluated==2 && q.visits==4 && q.qualified==2);
    auto board=p.fixed.fixed->get(deck+3);
    board.geometry=Stand::plate({{-1.5,height-.125,-1.5},{1.5,height,1.5}});
    p.fixed.edit({&board,1},{},Channel::geometry);
    p.fixed.edit({&board,1},{},Channel::representation);
    check(p.step().evaluated==1);
    p.fixed.shift(0,-4096);
    q=p.step();
    check(q.evaluated==1 && q.solved==1 && p.actual.body(1).velocity(1).y<0);
    for(int i=0;i<30;++i) p.step();
    check(!p.step().evaluated);
    p.fixed.shift(0,2);
    check(!p.step().evaluated);
    for(unsigned i=0;i<Journal::capacity+2;++i) p.fixed.shift(0,-.5);
    q=p.step();
    check(q.missingHistory && q.evaluated==512);
    // A completely missing cursor must also recheck the actual support.
    p.fixed.shift(1,4096);
    p.fixed.log=Journal(p.fixed.fixed->revision());
    q=p.step();
    check(q.missingHistory && q.solved==1 && p.actual.body(2).velocity(2).y<0);
    Pair common(128,8);
    common.step();
    common.fixed.drop(3);
    check(common.step().solved==24);
    reject([&]{common.fixed.drop(0);});
}
void rollback() {
    Pair p(16);
    p.step();
    auto before=p.actual.checkpoint();
    auto held=p.actual.body(1).stock().solid().body.snapshot();
    auto validStand=p.fixed;
    auto missing=p.fixed.fixed->get(deck+12);
    Scene unknown;
    unknown.unavailable.push_back(*missing.geometry->bounds());
    missing.geometry=std::make_shared<const Obstacles>(unknown);
    p.fixed.drop(1);
    p.fixed.edit({&missing,1},{},Channel::availability);
    reject([&]{p.step();});
    check(before==p.actual.checkpoint() && p.actual.time(1).sleeping);
    reject([&]{p.actual.advance(1000,p.fixed.fixed,validStand.log);});
    reject([&]{p.actual.advance(1000,Stand(16).fixed,validStand.log);});
    reject([&]{p.actual.advance(1001,validStand.fixed,validStand.log);});
    AppliedLoad bad{17,{}};
    reject([&]{p.step(1000,{&bad,1});});
    check(before==p.actual.checkpoint());
    p.fixed=validStand;
    p.fixed.drop(1);
    check(p.step().solved==1);
    check(held->world(1).origin.y==height && p.actual.body(1).centre(1).y<height+.09375);
    before.back()^=32;
    reject([&]{MaterialActivity::restore(before);});
}

void simultaneous() {
    Pair p(128,4);
    p.step();
    p.step(375);
    // One support moves 496 m. The new site also has a deck. A partial
    // overlap there must reject even the already staged falls at the old site.
    auto valid=p.fixed;
    auto before=p.actual.checkpoint();
    p.fixed.shift(0,4*124+1.25);
    reject([&]{p.step(625);});
    check(p.actual.checkpoint()==before);
    p.fixed=valid;
    p.fixed.shift(0,4*124);
    // An input due at the intervention competes with an opposing impulse.
    // Both apply once, alongside the deck change and a duplicate sweep.
    AppliedLoad inputs[]={{1,{},{0,18,0}},{1,{},{0,-6,0}}};
    Box sweep{{x(0)-1,.75,-1},{x(0)+1,1,1}};
    auto q=p.step(625,inputs,{&sweep,1});
    check(q.evaluated==8 && q.solved==4 && q.qualified==4 && q.visits==9);
    check(p.actual.time(65).evaluated==1000 && p.actual.time(128).evaluated==2000);
    double v=12/p.actual.body(1).mass(1).kg;
    near(p.actual.body(1).velocity(1).y,v-9.81*625/60000);
    // Retire the cursor in flight. Requalification may not erase velocity.
    for(size_t i=0;i<=Journal::capacity;i+=2) {
        p.fixed.shift(31,-4);
        p.fixed.shift(31,4);
    }
    q=p.step();
    check(q.missingHistory && q.evaluated==128 && q.solved==4);
    near(p.actual.body(1).velocity(1).y,v-9.81*1625/60000);
    for(int i=0;i<32;++i) p.step();
    check(!p.step().evaluated);
}

void interruption() {
    Pair p(8);
    p.step();
    p.actual.pause(true);
    p.ref.pause(true);
    p.scan.pause(true);
    auto saved=p.actual.checkpoint();
    check(!p.step().evaluated && p.actual.checkpoint()==saved);
    p.actual=MaterialActivity::restore(saved);
    check(p.actual.clock().paused());
    p.actual.pause(false);
    p.ref.pause(false);
    p.scan.pause(false);
    p.actual.select(WorldCalendar::Profile::fast);
    p.step();
    for(int i=0;i<600;++i) check(!p.step().evaluated);
    auto t=p.actual.time(1);
    check(t.physical==602000 && t.evaluated==2000 && t.sleeping);
    check(p.actual.clock().calendar()==10000+601000*24 && p.ref.clock().calendar()==602000*10);
    check(p.actual.body(1).ticks()==0 && p.ref.body(1).ticks()==602);
    saved=p.actual.checkpoint();
    auto branch=MaterialActivity::restore(saved);
    check(branch.checkpoint()==saved && !branch.time(1).sleeping);
    // Advance to 317/1000 of a physical tick before changing the support.
    p.step(317);
    branch.advance(317,p.fixed.fixed,p.fixed.log);
    auto restored=MaterialActivity::restore(p.actual.checkpoint());
    p.fixed.drop(1);
    p.step(683);
    for(auto *other:{&branch,&restored}) {
        other->advance(683,p.fixed.fixed,p.fixed.log);
        compare(*other,p.actual);
    }
    near(p.actual.body(1).velocity(1).y,-9.81*683/60000);
    auto flight=MaterialActivity::restore(p.actual.checkpoint());
    for(int j=0;j<32;++j) {
        p.step();
        flight.advance(1000,p.fixed.fixed,p.fixed.log);
        compare(p.actual,flight);
    }
    check(p.actual.time(1).sleeping);
    // Repeated impulses break retained support, then the bar lands again.
    for(int j=0;j<4;++j) {
        AppliedLoad tap{2,{},{0,15,0}};
        auto q=p.step(1000,{&tap,1});
        check(q.solved==1 && p.actual.body(2).velocity(2).y>0);
        for(int k=0;k<12;++k) p.step();
        check(p.actual.time(2).sleeping);
    }
    AppliedLoad force[]={{3,{{0,700,0},{}}},{3,{{0,-25,0},{}}}};
    check(p.step(1000,force).solved==1 && p.actual.body(3).velocity(3).y>0);
}

void incoming() {
    Pair p(8);
    p.step();
    // Conservative swept clearance can wake a receiver without a force.
    // The box touches only the support footprint outside the wood.
    Box pass{{x(2)-2,.8,.48},{x(2)+2,.9,.55}};
    auto possible=p.step(250,{},{&pass,1});
    check(possible.visits==1 && possible.qualified==1 && possible.solved==0);
    check(!p.step().evaluated);
    // Use the actual stationary material snapshot as a LocalSupport
    // collider. A falling sphere supplies a measured downward impulse
    // to the beam at the accepted boundary. No intervention timeline.
    auto material=p.actual.body(3).stock().solid().body.snapshot();
    Journal plateHistory(material->revision());
    Body3 ball{100,1,Solid::ball,{.0625,0,0},7800,{{x(2),1.27,0}},{0,-.4,0}};
    LocalSupport drop({ball});
    bool arrived=false;
    for(int tick=0;tick<65 && !arrived;++tick) {
        auto before=drop.bodies().front().pose.origin;
        drop.step(250./60000,{0,-9.81,0},material,plateHistory);
        auto after=drop.bodies().front().pose.origin;
        auto radius=Vec{1,1,1}*.0625;
        Box swept{after-radius,before+radius};
        DomainId id=drop.supportId(100);
        AppliedLoad hit{id,{},drop.reactionImpulse(100)*(-1)};
        auto q=p.step(250,std::span(&hit,id?1:0),{&swept,1});
        if(id) {
            check(id==3 && hit.impulse.y<0 && q.visits==1 && q.solved==1);
            double mass=0;
            for(DomainId i=1;i<=8;++i) mass+=p.actual.body(i).mass(i).kg;
            near(q.normalImpulse,mass*9.81*250./60000-hit.impulse.y);
            arrived=true;
        }
    }
    check(arrived);
    check(p.step().qualified==1 && !p.step().evaluated);
}

// A real terrain withdrawal. Both vertical trajectories stay inside
// known columns, with a solid floor immediately beneath the mined layer.
void excavation() {
    Geology land;
    constexpr int z=-30;
    constexpr DomainId left=101,right=102;
    std::vector<MovingMaterial> blocks;
    for(int x:{-3,2}) {
        int y=land.surface(x,z);
        check(Geology::solid(land.sample(x,y-2,z)));
        MaterialAssembly block(SolidGeometry::grid,x<0?left:right,{{x+.5,double(y),z+.5}},
                               {{{{-.125,0,-.125},{.125,.25,.125}},600,1700,.13,12}},0);
        blocks.emplace_back(std::move(block),Vec{},0);
    }
    auto support=[](const Geology &g) {
        Scene s;
        for(int x:{-3,2}) {
            int top=g.column(x,z).top;
            for(auto [box,kind]:g.fragments(x,top-4,z,1,4,1))
                gridBox(s,box,unsigned(s.items.size()+1),unsigned(kind));
        }
        Domain bed{Geology::terrain,0,{},std::make_shared<const Obstacles>(s)};
        return Domains::paged(g.revision(),{&bed,1});
    };
    MaterialActivity active(blocks),eager(blocks,Policy::eager);
    auto fixed=support(land);
    auto step=[&](const auto &reference,const Journal &history) {
        auto a=active.advance(1000,fixed,land.journal());
        auto b=eager.advance(1000,reference,history);
        check(active.clock().physical()==eager.clock().physical() && a.impacts==b.impacts);
        near(a.normalImpulse,b.normalImpulse);
        near(a.lossJ,b.lossJ);
        for(auto id:{left,right}) {
            check(active.body(id).centre(id)==eager.body(id).centre(id));
            check(active.body(id).velocity(id)==eager.body(id).velocity(id));
        }
        return a;
    };
    check(step(fixed,land.journal()).qualified==2);
    check(step(fixed,land.journal()).evaluated==0);
    auto start=active.body(left).centre(left);
    int y=land.surface(-3,z)-1;
    check(land.dig(-3,y,z));
    fixed=support(land);
    auto wake=step(fixed,land.journal());
    check(wake.evaluated==1 && wake.solved==1 && active.time(right).sleeping);
    check(active.body(left).centre(left).y<start.y);
    for(int i=0;i<10;++i) step(fixed,land.journal());
    // Branch while the first cube is in flight. Remove the other support
    // without disturbing the original single-cut checkpoint comparison.
    {
        auto cut=land;
        auto driven=active,control=eager;
        auto startRight=driven.body(right).centre(right);
        check(cut.dig(2,cut.surface(2,z)-1,z));
        auto changed=support(cut);
        for(int i=0;i<35;++i) {
            auto a=driven.advance(1000,changed,cut.journal());
            auto b=control.advance(1000,changed,cut.journal());
            if(!i) check(a.solved==2 && a.evaluated==2);
            check(a.impacts==b.impacts);
            near(a.normalImpulse,b.normalImpulse);
            near(a.lossJ,b.lossJ);
            for(auto id:{left,right}) {
                check(driven.body(id).centre(id)==control.body(id).centre(id));
                check(driven.body(id).velocity(id)==control.body(id).velocity(id));
            }
        }
        near(driven.body(right).centre(right).y,startRight.y-1);
        check(driven.time(left).sleeping && driven.time(right).sleeping && cut.count()==2);
    }
    auto original=fixed;
    auto history=land.journal();
    land=Geology::restore(land.checkpoint());
    active=MaterialActivity::restore(active.checkpoint());
    // The uninterrupted eager control keeps its immutable snapshot.
    fixed=support(land);
    for(int i=0;i<30;++i) step(original,history);
    near(active.body(left).centre(left).y,start.y-1);
    check(active.time(left).sleeping && active.time(right).sleeping);
    // Stage a return that would bury the landed block. Neither owner
    // may commit if the motion check rejects the new placement.
    auto before=active.checkpoint();
    auto proposed=land;
    check(proposed.replace(-3,y,z));
    reject([&]{active.advance(1000,support(proposed),proposed.journal());});
    check(active.checkpoint()==before && land.count()==1 && land.sample(-3,y,z)==Rock::air);
}
void host() {
    // Host groups whole physical steps. The unobserved reach keeps the
    // same timeline while the material owners have no work.
    auto run=[](unsigned batch,unsigned readers) {
        MaterialActivity group(stock(10));
        Stand fixed(10);
        examples::DriftLog stream;
        for(unsigned frame=0;frame<180;frame+=batch) {
            for(unsigned t=0;t<batch;++t) {
                group.advance(1000,fixed.fixed,fixed.log);
                stream.advance();
            }
            for(unsigned i=0;i<readers;++i)
                check(group.time(1+i%10).physical==(frame+batch)*1000);
        }
        check(stream.motion().centre(stream.id).x<30 && group.time(1).physical==180000);
        return std::array{group.checkpoint(),stream.water().checkpoint(),stream.motion().checkpoint()};
    };
    check(run(1,0)==run(3,128) && run(5,1)==run(9,0));
}
}
int main() {
    discovery();
    rollback();
    simultaneous();
    interruption();
    incoming();
    excavation();
    host();
}
