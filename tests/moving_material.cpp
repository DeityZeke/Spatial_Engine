#include "moving_fixture.hpp"
#include "checkpoint.hpp"
#include <source_location>
#include <string>

using namespace spatial;
using namespace spatial::mechanics;
using examples::MovingFixture;

namespace {
constexpr double h=1./60;
constexpr Vec down{0,-9.81,0},up{0,1,0};
constexpr Box base{{-4,-.25,-4},{4,0,4}},cut{{0,0,-.25},{.25,.25,.25}};
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok) throw std::runtime_error("moving material test "+std::to_string(loc.line()));
}
void near(double a,double b,std::source_location loc=std::source_location::current()) {
    check(std::abs(a-b)<=1e-9*(1+std::abs(b)),loc);
}
void close(Vec a,Vec b,std::source_location loc=std::source_location::current()) {
    near(length(a-b),0.,loc);
}
void reject(auto op,std::source_location loc=std::source_location::current()) {
    try {op();} catch(const std::invalid_argument &) {return;}
    check(false,loc);
}
auto empty() {return Domains::paged(1,{});}
Domain deck(DomainId id,Box bounds,Rigid pose={}) {
    Scene s;
    s.items.push_back({1,alignedBox(bounds),0});
    return {id,0,pose,std::make_shared<const Obstacles>(s)};
}
MaterialAssembly prism(SolidGeometry provider=SolidGeometry::grid,Rigid pose={}) {
    return {provider,5,pose,{{{{-.5,0,-.25},{0,.25,.25}},600,1600,.12,20},
                             {{{0,0,-.25},{.25,.25,.25}},2400,800,1,35}},0};
}
Vec moment(const MovingMaterial &m,DomainId id) {
    return up*m.angular(id)+cross(m.centre(id),m.momentum(id));
}
void flight(SolidGeometry provider) {
    auto scene=empty();
    auto start=Rigid::rotation(up,.17,{-.5,2,1});
    auto assembly=prism(provider,start);
    auto retained=assembly.solid().body.snapshot();
    auto field=assembly.solid().body.field().revision;
    auto ledger=assembly.budget();
    Vec v{1,.2,-.1};
    double rate=.75;
    MovingMaterial m(std::move(assembly),v,rate);
    near(m.mass(5).kg,112.5);
    close(m.centre(5),start.point({0,.125,0}));
    auto centre=m.centre(5);
    for(int i=0;i<24;++i) m.step(m.revision(),h,down,scene,Journal{});
    double elapsed=.4;
    close(m.centre(5),centre+v*elapsed+down*(elapsed*elapsed*.5));
    close(m.velocity(5),v+down*elapsed);
    const auto &owner=m.stock().solid().body;
    close(owner.pose().x,Rigid::rotation(up,.17+rate*elapsed).x);
    check(owner.field().revision==field && owner.snapshot()->get(5).geometry==retained->get(5).geometry);
    close(retained->world(5).origin,start.origin);
    auto hit=owner.snapshot()->obstacles().first(owner.pose().point({-.25,1,0}),up*(-1),2);
    check(hit.complete && hit.closestKnown && hit.closestKnown->domain==5);
    near(hit.closestKnown->metres,.75);
    check(owner.journal().affects(owner.journal().revision()-1,5,{Channel::pose}));

    auto p=m.momentum(5),l=moment(m,5);
    auto old=m.checkpoint();
    reject([&]{m.cut(m.revision()-1,5,cut,6);});
    reject([&]{m.cut(m.revision(),5,cut,6,{.stagingBytes=1});});
    reject([&]{m.cut(m.revision(),5,{{0,0,-.25},{.25,.125,.25}},6);}); // stepped prism
    check(m.checkpoint()==old);
    double energy=m.kinetic();
    auto before=m.centre(5);
    v=m.velocity(5);
    m.cut(m.revision(),5,cut,6);
    close(m.momentum(5)+m.momentum(6),p);
    close(moment(m,5)+moment(m,6),l);
    near(m.kinetic(),energy);
    near(m.mass(5).kg,37.5);
    near(m.mass(6).kg,75);
    near(m.stock().budget().stored,ledger.stored);
    check(m.stock().budget().balanced());
    for(auto id:{5u,6u}) {
        close(m.velocity(id),v+cross(up*rate,m.centre(id)-before));
        near(m.yawRate(id),rate);
    }
    auto startSnapshot=m.stock().solid().body.snapshot();
    auto version=startSnapshot->revision();
    auto restored=MovingMaterial::restore(m.checkpoint());
    for(int i=0;i<10;++i) {
        m.step(m.revision(),h,down,scene,Journal{});
        restored.step(restored.revision(),h,down,scene,Journal{});
        check(m.checkpoint()==restored.checkpoint());
    }
    auto &now=m.stock().solid().body;
    check(m.revision()==version+10 && now.snapshot()==m.stock().piece()->body.snapshot());
    for(auto id:{5u,6u}) {
        check(now.journal().affects(now.journal().revision()-1,id,{Channel::pose}));
        check(startSnapshot->get(id).geometry==now.snapshot()->get(id).geometry);
    }
}
void asymmetric() {
    // Nonzero product of inertia in the horizontal plane. Integrate a
    // torque and force about the compound centre and compare a point.
    MaterialAssembly stock(SolidGeometry::boxes,5,{},
        {{{{-.5,0,-.5},{0,.5,.5}},1000,800,1,20},
         {{{0,0,-.5},{.5,.5,0}},2000,800,1,20}},0);
    MovingMaterial m(std::move(stock),{},0);
    close(m.centre(5),{0,.25,-.125});
    auto &tensor=m.mass(5);
    near(tensor.xz,15.625);
    double inertia=250.*((.25+1)/12+(.25+.25)/12+2*(.25*.25+.125*.125));
    near(tensor.diagonal.y,inertia);
    AppliedLoad load{5,{{500,0,0},{0,inertia,0}}};
    auto scene=empty();
    for(int i=0;i<60;++i) m.step(m.revision(),h,{},scene,Journal{},{&load,1});
    close(m.centre(5),{.5,.25,-.125});
    near(m.yawRate(5),1);
    close(m.stock().solid().body.pose().x,Rigid::rotation(up,.5).x);
    auto old=m.checkpoint();
    load.load.moment.x=1;
    reject([&]{m.step(m.revision(),h,{},scene,Journal{},{&load,1});});
    check(old==m.checkpoint());
}
void supported() {
    auto foot=deck(30,base);
    auto scene=Domains::paged(1,{&foot,1});
    Journal history;
    MovingMaterial m(prism(),{},0);
    auto step=[&]{return m.step(m.revision(),h,down,scene,history);};
    near(step().normalImpulse,112.5*9.81*h);
    check(step().reused==1 && m.revision()==1);
    auto buoyant=m;
    AppliedLoad lift{5,{up*(buoyant.mass(5).kg*11),{}}};
    auto loaded=buoyant.step(buoyant.revision(),h,down,scene,history,{&lift,1});
    check(loaded.contacts==0 && loaded.solved==1 && buoyant.centre(5).y>.125);
    near(buoyant.velocity(5).y,(11.-9.81)*h);
    auto remote=deck(31,base,{{20,0,0}});
    auto edit=[&](const Domain &d,Change c) {
        auto rev=scene->revision();
        scene=scene->updated(rev,{&d,1});
        history=history.stage(rev,1,{c});
    };
    edit(remote,{31,Channel::geometry,{},Support{base,remote.local}});
    check(step().reused==1);
    auto untouched=m.checkpoint();
    auto stale=scene;
    auto oldLog=history;
    Scene unavailable;
    unavailable.unavailable.push_back(base);
    edit({30,0,{},std::make_shared<const Obstacles>(unavailable)},
         {30,Channel::availability,Support{base,{}},Support{base,{}}});
    reject(step);
    reject([&]{m.step(m.revision(),h,down,scene,oldLog);});
    check(untouched==m.checkpoint());
    edit(foot,{30,Channel::availability,Support{base,{}},Support{base,{}}});
    check(step().solved==1);
    reject([&]{m.step(m.revision(),h,down,stale,oldLog);});
    m.cut(m.revision(),5,cut,6);
    check(step().contacts==2 && step().reused==2);
    auto rev=scene->revision();
    scene=scene->updated(rev,{},std::array<DomainId,1>{30});
    history=history.stage(rev,1,{{30,Channel::geometry,Support{base,{}},{}}});
    auto q=step();
    check(q.solved==2 && q.contacts==0);
    for(auto id:{5u,6u}) close(m.velocity(id),down*h);
}
void coordinatedPlacement() {
    auto stock=prism();
    stock.cut(cut,6);
    auto before=stock.solid().body.snapshot();
    std::array<std::pair<DomainId,Rigid>,2> moves{{{5,{{.1,0,0}}},{6,{{-.1,0,0}}}}};
    reject([&]{stock.placeBatch(2,moves);}); // overlap
    moves[1].first=5;
    reject([&]{stock.placeBatch(2,moves);});
    moves[1]={6,{{.1,0,0}}};
    reject([&]{stock.placeBatch(1,moves);});
    check(before==stock.solid().body.snapshot());
    // Moving the root first would overlap its neighbour.
    stock.placeBatch(2,moves);
    check(stock.solid().body.snapshot()->revision()==3);
    check(stock.piece()->body.snapshot()==stock.solid().body.snapshot());
    check(before->world(5).origin==Vec{});
}
void fixture() {
    for(unsigned preset=0;preset<3;++preset) for(int cutAt:{0,12,46,118,149}) {
        MovingFixture lab(preset);
        for(unsigned t=0;t<MovingFixture::duration;++t) {
            if(t==unsigned(cutAt)) lab.key('B');
            if(t==30) lab.key('X');
            if(t==unsigned(cutAt) || t==42) {
                auto saved=lab.checkpoint();
                auto restored=MovingFixture::restore(saved);
                check(restored.checkpoint()==saved);
                saved.back()^=1;
                reject([&]{MovingFixture::restore(saved);});
            }
            lab.advance();
        }
        check(lab.finished() && !lab.supported() && lab.split());
        double kg=lab.motion().mass(1).kg+lab.motion().mass(2).kg;
        near(lab.lossJ(),.75*9.81*kg);
        near(lab.motion().centre(1).y,.21875);
        near(lab.motion().centre(2).y,.21875);
    }
}
}
int main() {
    for(auto provider:{SolidGeometry::boxes,SolidGeometry::grid,SolidGeometry::mesh}) flight(provider);
    asymmetric();
    supported();
    coordinatedPlacement();
    fixture();
}
