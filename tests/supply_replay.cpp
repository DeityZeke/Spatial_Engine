// SP-02 through SP-04. A headless delivery using a restored survey, shared
// rigid frames, a real transported heat field and immutable obstacle pages.
#include "checkpoint.hpp"
#include "forest.hpp"
#include "terrain.hpp"
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
using ShapePtr=std::shared_ptr<const Obstacles>;
constexpr DomainId crate=1,carrier=2,remote=3;
constexpr Box panel{{-.5,0,-.5},{.5,.125,.5}};
constexpr Vec offset{.217,.413,-.127};
constexpr double twist=.273;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("supply_replay.cpp "+std::to_string(at.line()));
}
void close(Vec a,Vec b) {check(length(a-b)<1.e-9);}
template<class F> void reject(F f) {
    try {f();}catch(const std::invalid_argument &){return;}
    check(false);
}
// Analytical Y rotation, independent of the frame resolver.
Vec turn(Vec v,double a) {
    return {v.x*std::cos(a)+v.z*std::sin(a),v.y,v.z*std::cos(a)-v.x*std::sin(a)};
}
struct Stop {
    Vec centre;
    double angle;
    unsigned region;
    Rigid deck() const {return Rigid::rotation({0,1,0},angle,centre);}
    Vec point(Vec p) const {return centre+turn(offset+turn(p,twist),angle);}
};
Stop stop(const Terrain &t,unsigned view,double angle,int shift=0) {
    const auto &g=t.world();
    auto aim=g.westView(view).aim;
    int x=int(std::floor(aim.x))+shift,z=int(std::floor(aim.z));
    int y=g.surface(x,z);
    Vec p{x+.5,double(y),z+.5};
    check(Geology::solid(t.materialAt(p-Vec{0,spatial::pitch,0})) && t.materialAt(p)==Rock::air);
    auto hit=t.target(Walker{p+Vec{0,2,0},0,-std::acos(-1.)/2},Terrain::Picking::provider);
    check(hit && hit->cell==Terrain::Cell{x,y-1,z});
    return {p,angle,g.territory(p.x,p.z).id};
}
ShapePtr cargo() {
    std::array<Item,4> pieces{{{10,panel,0},
        {11,Box{{-.5,.125,-.5},{-.4375,.625,.5}},0},
        {12,Box{{.4375,.125,-.5},{.5,.625,.5}},0},
        {13,Box{{-.5,.625,-.5},{.5,.75,.5}},0}}};
    std::array<GeometryPage,4> pages;
    for(unsigned i=0;i<4;++i)pages[i]={i,std::span(&pieces[i],1)};
    return Obstacles::publish(4,pages);
}
std::vector<Domain> grove(Terrain &t) {
    t.uplands->admit(t.world());
    forest::Stand stand(t.uplands->land(),t.world());
    Scene scene;
    scene.items.push_back({21,Box{{-.1,0,-.1},{.1,2,.1}},0});
    auto trunk=std::make_shared<const Obstacles>(scene);
    std::vector<Domain> result;
    for(auto &tree:stand.trees)if(tree.species<forest::reed)
        result.push_back({remote+result.size()+1,0,Rigid::rotation({0,1,0},tree.angle,tree.p),trunk});
    check(result.size()>=2000);
    return result;
}
void probe(const Domains &d,const Stop &s,bool lid=true) {
    constexpr Vec start{.23,2,.13},down{0,-1,0};
    auto expected=s.point(start);
    auto relative=d.relative(crate,carrier);
    close(d.world(crate).point(start),expected);
    close(d.world(crate).point({}),s.point({}));
    auto cast=[&](Vec p) {
        auto r=d.obstacles().first(p,down,3);
        check(r.complete && r.closestKnown && r.closestKnown->domain==crate &&
              r.closestKnown->id==(lid?13u:10u) &&
              std::abs(r.closestKnown->metres-(lid?1.25:1.875))<1.e-9);
    };
    cast(expected);
    cast(d.world(carrier).point(relative.point(start)));
    auto local=d.get(crate).geometry->distance(start,down,3);
    check(local && std::abs(*local-(lid?1.25:1.875))<1.e-9);
    // An off-centre witness distinguishes the two side rails with the lid open.
    if(!lid)for(int side:{-1,1}) {
        auto r=d.obstacles().first(s.point({side*.47,2,.32}),down,3);
        check(r.complete && r.closestKnown && r.closestKnown->domain==crate &&
              r.closestKnown->id==(side<0?11u:12u) && std::abs(r.closestKnown->metres-1.375)<1.e-9);
    }
}
Box watch(const Stop &s) {
    Vec p=s.point({0,.0625,0}),r{.05,.05,.05};
    return {p-r,p+r};
}
void verifyHeat(const ThermalBody &b,const Stop &s,double supplied) {
    auto q=b.worldSample(s.point({0,.0625,0}));
    check(q && b.budget().balanced() && std::abs(b.budget().stored-supplied)<1.e-7);
    check(std::abs(b.degrees(q->value)-(20.+supplied/(.125*500*1000)))<1.e-10);
}
void run(const char *label,const save::Bytes &bytes) {
    Walker home;
    auto t=Terrain::restore(bytes,home);
    check(t.checkpoint(home)==bytes);
    auto a=stop(t,0,-.36),b=stop(t,2,.431),c=stop(t,4,.127),drop=stop(t,2,-.64,12);
    check(a.region!=b.region && c.region!=b.region && length(c.centre-b.centre)>100);
    auto trees=grove(t);
    const auto census=trees.size();
    auto firstTree=trees.front();
    auto lastTree=trees.back();
    ThermalMaterial wood{panel,500,1000,.1,20};
    auto berth=Rigid::rotation({0,1,0},twist,offset);
    MaterialAssembly sleeper(SolidGeometry::boxes,remote,c.deck().compose(berth),{wood},20);
    auto cold=sleeper.solid().body;
    verifyHeat(cold,c,0);
    auto sleepRevision=cold.journal().revision();
    Domain passenger{crate,carrier,berth,cargo()};
    Domain rig{carrier,0,a.deck(),{}};
    trees.push_back(passenger);
    trees.push_back(rig);
    trees.push_back(cold.snapshot()->get(remote));
    auto departure=Domains::paged(1,trees);
    probe(*departure,a);
    MaterialCheckpoint delivery{MaterialAssembly(SolidGeometry::boxes,crate,departure->world(crate),
                                                  {wood},20),0,bytes};
    auto &m=delivery.material;
    auto &body=m.solid().body;
    m.advance(crate,{10,62500,panel});
    verifyHeat(body,a,625000);
    auto cursor=body.journal().revision();
    auto heatRevision=body.field().revision;
    auto &log=body.journal();
    rig.local=b.deck();
    DomainWork work;
    auto arrival=departure->updated(1,{&rig,1},{},&work);
    check(work.full && arrival->get(crate).parent==carrier);
    probe(*arrival,b);
    probe(*departure,a);
    m.place(crate,arrival->world(crate));
    verifyHeat(body,b,625000);
    check(!body.worldSample(a.point({0,.0625,0})) && body.field().revision==heatRevision);
    check(log.affects(cursor,0,{Channel::pose},watch(a)) &&
          log.affects(cursor,0,{Channel::pose},watch(b)) &&
          !log.affects(cursor,0,{Channel::temperature},watch(b)) &&
          !log.affects(cursor,0,{Channel::pose,Channel::temperature},watch(c)));
    // Detach at full precision. Flattening the last child permits paged updates.
    passenger.parent=0;
    passenger.local=arrival->world(crate);
    auto reader=arrival->updated(2,{&passenger,1},{},&work);
    check(work.full && !reader->get(crate).parent && reader->get(crate).geometry==passenger.geometry);
    probe(*reader,b);
    close(reader->relative(crate,carrier).point({.3,.2,.4}),offset+turn({.3,.2,.4},twist));
    ObstacleField fromDeck;
    fromDeck.place(passenger.geometry,reader->relative(crate,carrier),crate);
    auto side=fromDeck.first(offset+turn({2,.3,.12},twist),turn({-1,0,0},twist),3);
    check(side.complete && side.closestKnown && side.closestKnown->domain==crate &&
          side.closestKnown->id==12 && std::abs(side.closestKnown->metres-1.5)<1.e-9);
    fromDeck={};
    arrival.reset();
    departure.reset();
    trees.clear();
    passenger.local=drop.deck().compose(berth);
    auto moved=reader->updated(3,{&passenger,1},{},&work);
    reject([&]{moved->updated(3,{&passenger,1});});
    check(!work.full && work.rebuilt==1 && work.reused==census+3-15);
    check(moved->get(crate).geometry==reader->get(crate).geometry);
    size_t shared=0;
    for(DomainId id=1;id<=census+3;++id)shared+=&reader->get(id)==&moved->get(id);
    check(shared==work.reused);
    probe(*moved,drop);
    probe(*reader,b);
    auto miss=[](const Domains &d,const Stop &s) {
        auto hit=d.obstacles().first(s.point({.23,2,.13}),{0,-1,0},3);
        check(hit.complete && !hit.closestKnown);
    };
    miss(*reader,drop);
    miss(*moved,b);
    std::weak_ptr<const Domains> old=reader;
    reader.reset();
    check(old.expired());
    m.place(crate,moved->world(crate));
    verifyHeat(body,drop,625000);
    check(log.affects(cursor,0,{Channel::pose},watch(drop)));
    GeometryPage lid{3,{}};
    PageWork pages;
    std::weak_ptr<const Obstacles> closed=passenger.geometry;
    passenger.geometry=Obstacles::publish(4,{&lid,1},passenger.geometry,&pages);
    check(pages.rebuilt==1 && pages.reused==3 && pages.branches==2);
    auto opened=moved->updated(4,{&passenger,1});
    probe(*moved,drop);
    probe(*opened,drop,false);
    check(!closed.expired());
    moved.reset();
    check(closed.expired());
    // This observer advances only on a local wake. The free-running control
    // receives the same zero-flux boundary conditions at every step.
    auto eager=sleeper;
    auto observed=cursor;
    unsigned skips=0;
    for(size_t i=0;i<Journal::capacity+1;++i) {
        m.advance(crate,{1,10,panel});
        eager.advance(remote,{1});
        if(log.affects(observed,0,{Channel::pose,Channel::temperature},watch(c)))sleeper.advance(remote,{1});
        else ++skips;
        check(log.affects(observed,0,{Channel::temperature},watch(drop)));
        observed=log.revision();
    }
    check(skips==Journal::capacity+1);
    check(log.affects(cursor,0,{Channel::pose,Channel::temperature},watch(c)));
    auto &resting=sleeper.solid().body;
    check(resting.journal().revision()==sleepRevision && resting.budget().stored==eager.budget().stored);
    check(resting.degrees(resting.field().regions[0].value)==
          eager.solid().body.degrees(eager.solid().body.field().regions[0].value));
    verifyHeat(body,drop,625000+10*skips);
    // The test envelope stores the real material history and the unmodified
    // survey save. At this checkpoint the crate is detached with the lid off.
    delivery.ticks=skips;
    auto checkpoint=delivery.encode();
    auto bad=checkpoint;
    bad.back()^=1;
    reject([&]{MaterialCheckpoint::decode(bad);});
    auto restored=MaterialCheckpoint::decode(checkpoint);
    check(restored.encode()==checkpoint && restored.application==bytes);
    auto again=Terrain::restore(restored.application,home);
    auto rebuilt=grove(again);
    check(rebuilt.size()==census && again.checkpoint(home)==bytes);
    auto &hot=restored.material.solid().body;
    auto destination=stop(again,2,-.64,12);
    verifyHeat(hot,destination,625000+10*restored.ticks);
    check(hot.journal().affects(cursor,0,{Channel::pose},watch(c)));
    for(auto &tree:rebuilt)close(tree.local.origin,opened->world(tree.id).origin);
    rebuilt.push_back({crate,0,hot.pose(),Obstacles::publish(4,{&lid,1},cargo())});
    rebuilt.push_back({carrier,0,stop(again,2,.431).deck(),{}});
    rebuilt.push_back(cold.snapshot()->get(remote));
    auto final=Domains::paged(6,rebuilt);
    probe(*final,destination,false);
    for(auto &tree:{firstTree,lastTree}) {
        auto hit=final->obstacles().first(tree.local.origin+Vec{0,3,0},{0,-1,0},4);
        check(hit.complete && hit.closestKnown && hit.closestKnown->domain==tree.id &&
              std::abs(hit.closestKnown->metres-1)<1.e-9);
    }
    std::cout<<label<<" regions "<<a.region<<' '<<b.region<<' '<<c.region<<" trip "<<length(a.centre-b.centre)
             <<" m, trees "<<census<<" shared "<<shared<<" leaf "<<work.rebuilt<<" branches "<<work.branches
             <<" skipped "<<skips<<" checkpoint "<<checkpoint.size()<<" B\n";
}
}
int main(int argc,char **argv) try {
    check(argc==1 || argc==3);
    if(argc==1) {
        Terrain t;
        Walker home;
        t.populate(true,true,3701,true,Uplands::Recipe::wild);
        t.visit(home,4);
        run("fresh",t.checkpoint(home));
    } else {
        run("grid",save::read(argv[1]));
        run("mesh",save::read(argv[2]));
    }
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
