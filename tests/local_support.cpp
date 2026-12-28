#include "local_support.hpp"
#include "transfer.hpp"
#include <numbers>
#include <source_location>
#include <string>

using namespace spatial;
using namespace spatial::mechanics;
namespace {
constexpr Vec gravity{0,-9.81,0};
constexpr double dt=1./60;
constexpr BallPlane base{{0,1,0},0};
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok) throw std::runtime_error("local support line "+std::to_string(loc.line()));
}
void reject(auto op) {
    try {op();} catch(const std::invalid_argument &) {return;}
    check(false);
}
Body3 sphere(DomainId id,double x,double y=.5) {
    return {id,1,Solid::ball,{.5,0,0},6/std::numbers::pi,{{x,y,0}}};
}
Domain slab(DomainId id,Box box,Rigid pose={}) {
    Scene scene;
    scene.items.push_back({1,alignedBox(box),0});
    return {id,0,pose,std::make_shared<const Obstacles>(scene)};
}
void compare(std::span<const Body3> expected,const LocalSupport &local) {
    auto bodies=local.bodies();
    check(bodies.size()==expected.size());
    for(size_t i=0;i<bodies.size();++i) {
        const auto &a=expected[i],&b=bodies[i];
        check(a.id==b.id && std::abs(a.time-b.time)<1e-12);
        check(length(a.pose.origin-b.pose.origin)<1e-8 && length(a.velocity-b.velocity)<1e-8);
        check(a.material==b.material && a.mass()==b.mass() && a.spinMomentum==b.spinMomentum);
    }
}
void compare(SupportStep control,LocalStep local) {
    check(length(control.wallImpulse-local.wallImpulse)<1e-8);
    check(std::abs(control.lossJ-local.lossJ)<1e-8 && std::abs(control.integrationJ-local.integrationJ)<1e-8);
}
// The root stock occupies [-3,3] in local X, translated far from the grid
// origin. A cut preserves geometry even though ownership changes twice.
void plate(SolidGeometry kind) {
    constexpr Rigid home{{-64,0,0}};
    MaterialAssembly stock(kind,100,home,{{{{-3,-.25,-3},{3,0,3}},2,30,0,50}},20);
    const auto &owner=stock.solid().body;
    std::vector<Body3> ref{sphere(1,-64),sphere(2,-64,1.5),sphere(3,-64,2.5)};
    LocalSupport pile(ref);
    auto step=[&](double y=0) {
        auto q=pile.step(dt,gravity,owner.snapshot(),owner.journal());
        BallPlane plane{{0,1,0},y};
        compare(settleBalls(ref,dt,gravity,{&plane,1}),q);
        compare(ref,pile);
        return q;
    };
    check(step().contacts==3 && !step().active);
    const auto cut=Box{{-1.5,-.25,-1.5},{1.5,0,1.5}};
    stock.cut(cut,101);
    check(step().active && !step().active);
    stock.place(101,{{-44,0,0}});
    stock.place(101,home);
    stock.reattach();
    check(step().active && !step().active);
    stock.cut(cut,102);
    step();
    // Take the supporting plate away. Return it lower before impact.
    stock.place(102,{{-44,0,0}});
    auto drop=pile.step(dt,gravity,owner.snapshot(),owner.journal());
    compare(settleBalls(ref,dt,gravity,{}),drop);
    compare(ref,pile);
    check(drop.active==3 && drop.moved==3 && !drop.contacts);
    stock.place(102,{{-64,-1,0}});
    for(int i=0;i<60;++i) step(-1);
    check(!step(-1).active && std::abs(ref.front().pose.origin.y+.5)<1e-9);
}
void edits() {
    constexpr Box tile{{-1.5,-.25,-1.5},{1.5,0,1.5}};
    auto floor=slab(50,tile);
    auto frame=Domains::paged(1,{&floor,1});
    Journal log;
    LocalSupport local({sphere(1,0)});
    auto step=[&]{return local.step(dt,gravity,frame,log);};
    check(step().contacts==1 && !step().active);
    auto remote=slab(51,tile,{{10,0,0}});
    auto publish=[&](Change c,const Domain &d) {
        auto next=frame->updated(frame->revision(),{&d,1});
        log=log.stage(frame->revision(),3,{c});
        frame=next;
    };
    publish({51,Channel::geometry,{},Support{tile,remote.local}},remote);
    check(!step().active);
    for(size_t i=0;i<=Journal::capacity;++i) {
        auto before=remote.local;
        remote.local.origin.x+=1;
        publish({51,Channel::pose,Support{tile,before},Support{tile,remote.local}},remote);
    }
    check(step().active==1 && !step().active);
    // A matching unavailable page blocks a transaction, even at rest.
    auto original=local.bodies();
    Scene missing;
    missing.unavailable={tile};
    Domain gap{50,0,{},std::make_shared<const Obstacles>(missing)};
    publish({50,Channel::availability,Support{tile,{}},Support{tile,{}}},gap);
    reject([&]{step();});
    check(local.bodies().front().checkpoint()==original.front().checkpoint());
    publish({50,Channel::availability,Support{tile,{}},Support{tile,{}}},floor);
    check(step().contacts==1 && !step().active);
}
void arch() {
    // Two footings 1.5 m apart. The apex transfers load obliquely through
    // both feet, even though the right foot stays fixed after release.
    constexpr Box left{{-1.5,-1,-2},{-1.25,4,2}};
    std::array parts={slab(21,{{-3,-.25,-2},{3,0,2}}),slab(22,left),
                     slab(23,{{1.25,-1,-2},{1.5,4,2}})};
    auto world=Domains::paged(1,parts);
    Journal history;
    std::array<BallPlane,3> planes{{base,{{-1,0,0},-1.25},{{1,0,0},-1.25}}};
    std::vector<Body3> ref{sphere(1,-.75),sphere(2,.75),sphere(3,0,.5+std::sqrt(1-.75*.75))};
    LocalSupport pile(ref);
    for(int k=0;k<2;++k) {
        auto q=pile.step(dt,gravity,world,history);
        compare(settleBalls(ref,dt,gravity,planes),q);
        check(q.contacts==6 && (k==0 || !q.active));
        auto expected=Vec{-.75/(2*std::sqrt(1-.75*.75)),1.5,0}*(-gravity.y*dt);
        check(length(pile.reactionImpulse(2)-expected)<1e-9);
    }
    auto before=pile.reactionImpulse(2);
    world=world->updated(1,{},std::array<DomainId,1>{22});
    history=history.stage(1,9,{{22,Channel::geometry,Support{left,{}},{}}});
    auto q=pile.step(dt,gravity,world,history);
    compare(settleBalls(ref,dt,gravity,{planes.data(),2}),q);
    compare(ref,pile);
    check(q.active==3 && q.moved==2);
    check(ref[0].velocity.x<0 && ref[1].velocity==Vec{} && ref[2].velocity.y<0);
    check(q.wallImpulse.x<0 && q.wallImpulse.y<3*dt*9.81);
    auto after=pile.reactionImpulse(2);
    check(after.y<before.y && std::abs(after.x-q.wallImpulse.x)<1e-9);
    check(length(pile.reactionImpulse(1)+after-q.wallImpulse)<1e-9);
}
void incoming() {
    auto floor=slab(20,{{-10,-1,-3},{20,0,3}});
    auto fixed=Domains::paged(1,{&floor,1});
    Journal log;
    std::vector<Body3> ref{sphere(8,-3.25),sphere(4,0),sphere(6,1),sphere(5,12)};
    ref.front().velocity.x=6;
    LocalSupport pile(ref);
    auto advance=[&](LocalSupport &p) {return p.step(dt,gravity,fixed,log);};
    std::optional<LocalSupport> restarted;
    for(int k=1;k<=45;++k) {
        auto q=advance(pile);
        compare(settleBalls(ref,dt,gravity,{&base,1}),q);
        compare(ref,pile);
        if(k==8) check(q.active==1);
        if(k==23) check(q.active==3 && ref[2].velocity.x>0 && ref[3].velocity==Vec{});
        if(restarted) {
            advance(*restarted);
            compare(ref,*restarted);
        }
        if(k==19) {
            // Save physical data only. No retained witnesses or graph.
            auto bodies=pile.bodies();
            for(auto &b:bodies) b=Body3::restore(b.checkpoint());
            restarted.emplace(std::move(bodies));
        }
    }
}
}
int main() {
    edits();plate(SolidGeometry::boxes);plate(SolidGeometry::grid);arch();incoming();
}
