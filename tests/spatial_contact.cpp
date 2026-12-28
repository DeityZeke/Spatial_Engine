#include "rigid_body.hpp"
#include "local_support.hpp"
#include "condensed.hpp"
#include "transfer.hpp"
#include <numbers>
#include <random>
#include <set>
#include <source_location>
#include <string>

using namespace spatial;
using namespace spatial::mechanics;
namespace {
void check(bool ok,std::source_location line=std::source_location::current()) {
    if(!ok) throw std::runtime_error("spatial contact line "+std::to_string(line.line()));
}
void reject(auto op) {
    try {op();} catch(const std::invalid_argument &) {return;}
    check(false);
}
void queries() {
    // Include coincident points and face-only contact. No positive-volume
    // condition here, unlike the material ownership validator.
    std::vector<Box> boxes{{{-1,-1,-1},{0,0,0}},{{0,0,0},{0,0,0}},{{0,0,0},{0,0,0}}};
    std::mt19937 gen(489);
    for(int i=0;i<200;++i) {
        Vec p{double(gen()%12)-6,double(gen()%15)-7,double(gen()%10)-5};
        boxes.push_back({p,p+Vec{double(gen()%3),double(gen()%2),double(gen()%5)}});
    }
    using List=std::set<std::pair<size_t,size_t>>;
    List oracle;
    for(size_t i=0;i<boxes.size();++i) for(size_t j=0;j<i;++j) {
        bool possible=true;
        for(int k=0;k<3;++k)
            possible&=std::max(boxes[i].lo[k],boxes[j].lo[k])<=std::min(boxes[i].hi[k],boxes[j].hi[k]);
        if(possible) oracle.emplace(j,i);
    }
    for(auto mode:{PairSearch::exhaustive,PairSearch::hierarchy,PairSearch::adaptive,PairSearch::fixedX}) {
        List seen;
        auto work=candidatePairs(boxes,mode,[&](size_t a,size_t b){check(seen.emplace(a,b).second);});
        check(seen==oracle && work.pairs==oracle.size());
        if(mode==PairSearch::hierarchy) check(work.branches && work.visits<boxes.size()*boxes.size()/2);
    }
    boxes.back().hi.z=NAN;
    unsigned calls=0;
    reject([&]{candidatePairs(boxes,PairSearch::adaptive,[&](size_t,size_t){++calls;});});
    check(!calls);
}
std::shared_ptr<const Obstacles> geometry(Scene scene) {
    return std::make_shared<const Obstacles>(scene);
}
constexpr Box room{{-.75,-.5,-.75},{.75,2,.75}};
constexpr Vec g{0,-9.81,0};
constexpr double dt=1./60;
Body3 ball() {return {3,1,Solid::ball,{.5,0,0},6/std::numbers::pi,{{0,.5,0}}};}
void material(SolidGeometry kind) {
    // Existing thermal/material owner supplies the only geometry, pose
    // and change history. An identity split alone cannot remove support.
    MaterialAssembly stock(kind,100,{},{{{{-2,-.25,-2},{2,0,2}},2,30,0,50}},20);
    auto &owner=stock.solid().body;
    auto original=owner.snapshot();
    std::array group{ball()};
    BallRest rest;
    auto step=[&]{return settleRegion(group,dt,g,*owner.snapshot(),room,&rest);};
    check(step().contacts==1 && step().reused);
    auto cursor=owner.journal().revision();
    auto relevant=[&] {
        return owner.journal().affects(cursor,0,{Channel::geometry,Channel::availability,Channel::pose},room);
    };
    stock.cut({{-1,-.25,-1},{1,0,1}},101);
    check(relevant());
    auto plate=owner.snapshot()->candidates(room,16);
    check(plate && plate->size()==1 && plate->front().domain==101);
    check(step().contacts==1 && group.front().velocity==Vec{});
    cursor=owner.journal().revision();
    stock.place(101,{{6,0,0}});
    check(relevant() && owner.snapshot()->candidates(room,16)->empty());
    check(!step().reused && length(group.front().velocity-g*dt)<1e-10);
    cursor=owner.journal().revision();
    stock.place(101,{{7,0,0}});
    check(!relevant());
    // A producer may advance its cursor on unrelated changes. Even
    // if the caller misses all events, a retired cursor is never clean.
    for(unsigned i=0;i<Journal::capacity;++i)
        stock.place(101,{{8.+i,0,0}});
    check(relevant());
    check(original->candidates(room,16)->front().domain==100);
}
void coverage() {
    // Condense 2^33 logical sites into one grid primitive. The top face
    // is exactly y=0. A missing page vetoes only an overlapping query.
    using Field=Condensed<unsigned>;
    Field solid({{-8192,-16384,-8192},{8192,0,8192}},8,Field::Value::solid(9));
    check(solid.summary().occupied==(1ULL<<33) && solid.summary().leaves==1);
    Scene scene;
    solid.visit([&](GridBox box,auto,auto leaf) {
        check(leaf && leaf->state==Coverage::uniform);
        scene.items.push_back({*leaf->payload,box,0});
        return false;
    });
    auto publish=[&](Box gap) {
        std::array pages={GeometryPage{3,scene.items},GeometryPage{44,{},std::span{&gap,1}}};
        return Obstacles::publish(1024,pages);
    };
    Domain plate{42,0,{},publish({{2,0,2},{4,1,4}})};
    auto fixed=Domains::paged(1,{&plate,1});
    std::array group{ball()};
    BallRest cache;
    auto step=[&](auto &world){return settleRegion(group,dt,g,world,room,&cache);};
    check(step(*fixed).contacts==1);
    auto before=group.front().checkpoint();
    plate.geometry=publish({{-.25,0,0},{0,1,.5}});
    auto missing=fixed->updated(1,{&plate,1});
    check(!missing->candidates(room,16));
    reject([&]{step(*missing);});
    plate.geometry=geometry(Scene{{{1,Box{{-.1,-.1,-.1},{.1,0,.1}},0}},{}});
    reject([&]{step(*fixed->updated(1,{&plate,1}));});
    Scene mesh;
    meshBox(mesh,{{-1,-.25,-1},{1,0,1}},17,0);
    plate.geometry=geometry(mesh);
    reject([&]{step(*fixed->updated(1,{&plate,1}));});
    check(before==group.front().checkpoint() && step(*fixed).reused);
    auto sample=group[0];
    sample.id=42;
    reject([&]{settleRegion({&sample,1},dt,g,*fixed,room,&cache);});
    check(sample.id==42 && step(*fixed).reused);
    group.front().velocity.x=1;
    group.front().pose.origin.x=.25;
    before=group.front().checkpoint();
    reject([&]{step(*fixed);});
    check(before==group.front().checkpoint());
    try {fixed->candidates(room,0);check(false);} catch(const std::length_error &) {}
}
void frames() {
    auto slab=geometry(Scene{{{4,Box{{-.5,-.125,-.25},{.5,.125,.25}},0}},{}});
    std::vector<Domain> parts;
    for(unsigned i=1;i<=96;++i) parts.push_back({i,0,{{100.*i,0,0}},slab});
    parts.push_back({350,0,Rigid::rotation({1,3,2},.73,{-3,5,2}),{}});
    parts.push_back({351,350,{{2,1,5}},slab});
    Domains nested(5,parts);
    auto p=nested.world(351).point({.5,.125,.25});
    auto result=nested.candidates({p,p},2);
    check(result && result->size()==1 && result->front().domain==351 && result->front().local.id==4);
    parts.pop_back();
    parts.pop_back();
    auto paged=Domains::paged(6,parts);
    for(unsigned i=1;i<=96;++i) {
        Vec point{100.*i,0,0};
        auto a=nested.candidates({point,point},1),b=paged->candidates({point,point},1);
        check(a && b && a->size()==1 && b->size()==1 && a->front().domain==i && b->front().domain==i);
    }
}
}
void weakForce() {
    Domain plate{42,0,{},geometry(Scene{{{1,Box{{-2,-.25,-2},{2,0,2}},0}},{}})};
    auto fixed=Domains::paged(1,{&plate,1});
    Journal journal;
    LocalSupport rest({ball()});
    rest.step(dt,g,fixed,journal);
    check(!rest.step(dt,g,fixed,journal).active);
    // A tiny free component along a loaded face must accumulate.
    Vec weak{1e-10,g.y,0};
    for(int i=0;i<120;++i) check(rest.step(dt,weak,fixed,journal).active==1);
    check(std::abs(rest.bodies().front().velocity.x-2e-10)<1e-21);
    auto before=rest.bodies().front().checkpoint();
    reject([&]{rest.step(dt,weak,fixed,journal,std::array<DomainId,2>{3,3});});
    reject([&]{rest.step(dt,{1e5,0,0},fixed,journal);});
    check(before==rest.bodies().front().checkpoint());
    check(rest.step(dt,weak,fixed,journal).moved==1);
}
int main() {
    weakForce();
    queries();frames();coverage();material(SolidGeometry::grid);material(SolidGeometry::boxes);
}
