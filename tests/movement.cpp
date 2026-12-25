#include "drift_air.hpp"
#include "condensed_air.hpp"
#include <iostream>
#include <source_location>

using namespace spatial;
namespace {
using Air=SharedAir;
using R=Air::Resolution;
constexpr double dt=.05,t=1./32;
constexpr Box world{{0,0,0},{8,4,4}};
constexpr Vec source{2.25,.75,1.25};
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok) throw std::runtime_error("Movement failure at line "+std::to_string(loc.line()));
}
void near(double a,double b,double eps=1e-10,std::source_location loc=std::source_location::current()) {
    check(std::abs(a-b)<eps,loc);
}
template<class F> void reject(F f) {
    try {f();} catch(const std::invalid_argument &) {return;}
    check(false);
}
Air::Policy policy(R mode) {
    Air::Policy p;
    p.pitch=.5;
    p.extended=true;
    p.movement=mode;
    return p;
}
// Independent finite-volume check on the published transfer tiles.
void balance(const Air &a,Box box) {
    for(double x=box.lo.x+.25;x<box.hi.x;x+=.5)
        for(double y=box.lo.y+.25;y<box.hi.y;y+=.5)
            for(double z=box.lo.z+.25;z<box.hi.z;z+=.5) {
                double net=a.flux({x+.25,y,z},0)-a.flux({x-.25,y,z},0)
                          +a.flux({x,y+.25,z},1)-a.flux({x,y-.25,z},1)
                          +a.flux({x,y,z+.25},2)-a.flux({x,y,z-.25},2);
                near(net,0);
            }
}
void prescribed(R mode) {
    Air a(8,4,world,{},policy(mode));
    auto w=a.advance(dt,.75);
    check(w.cells==1024);
    check(w.unknowns==(mode==R::fine?1024u:mode==R::twoMetres?16u:mode==R::core?256u:128u));
    for(double speed:{.75,-.75}) {
        a.advance(dt,speed);
        double total=0;
        for(double y=.25;y<4;y+=.5) for(double z=.25;z<4;z+=.5) {
            double q=a.flux({2,y,z},0);
            near(q,.25*speed);
            total+=q;
        }
        near(total,16*speed);
        balance(a,world);
    }
    // A clipped 2 m interval can contain three half-metre tiles.
    Box clipped{{.5,0,0},{7.5,3.5,4}};
    Air b(8,4,clipped,{},policy(mode));
    Air::Deposit cold[]={{source,{1,-1800}}};
    b.advance(dt,0,{},cold);
    auto step=b.advance(dt,.3);
    balance(b,clipped);
    near(b.inventory().joules+step.exported.joules,-1800);
    near(b.inventory().smoke+step.exported.smoke,1);
}
auto wall(bool hole) {
    Scene scene;
    auto slab=[&](double lo,double hi,double z,double end) {
        gridBox(scene,{{4-t,lo,z},{4+t,hi,end}},unsigned(scene.items.size()+1),0);
    };
    slab(0,4,0,1);
    slab(0,4,1.5,4);
    slab(0,.5,1,1.5);
    slab(hole?1:.5,4,1,1.5);
    return IndependentAir::panels(8,4,scene);
}
void closure(R mode) {
    Air a(8,4,world,{},policy(mode));
    auto opened=wall(true),closed=wall(false);
    Air::Deposit input[]={{{3.75,.75,1.25},{1,1200}}};
    a.advance(dt,.5,opened,input);
    auto w=a.advance(dt,.5,opened);
    double q=a.flux({4,.75,1.25},0);
    check(q>0 && w.unknowns<w.cells);
    Box right{{4,0,0},{8,4,4}};
    near(a.inventory(right).smoke,q*dt/.125);
    near(a.inventory(right).joules,1200*q*dt/.125);
    balance(a,world);
    auto id=a.operatorAt(source);
    auto saved=a;
    check(a.advance(dt,.5,closed).operators==1 && id!=a.operatorAt(source));
    near(saved.flux({4,.75,1.25},0),q);
    balance(a,world);
    for(double y=.25;y<4;y+=.5) for(double z=.25;z<4;z+=.5) near(a.flux({4,y,z},0),0);
    Air sealed(8,4,world,{},policy(mode));
    sealed.advance(dt,.5,closed,input);
    for(int i=0;i<40;++i) sealed.advance(dt,.5,closed);
    check(sealed.inventory(right)==Air::Contents{});
}
void relayout(R mode) {
    Air a(8,4,world,{},policy(mode));
    Air::Deposit hot[]={{source,{.01,1800}}},bad[]={{source,{0,1e8}}};
    auto before=a.advance(dt,0,{},hot);
    auto id=a.operatorAt(source);
    auto held=a;
    reject([&]{a.advance(dt,.8,{},bad);});
    check(a.operatorAt(source)==id && a.inventory()==hot[0].amount);
    auto active=a.advance(dt,0);
    check(active.unknowns>before.unknowns && active.operators==1 && !active.hits);
    check(id!=a.operatorAt(source) && id==held.operatorAt(source));
    near(held.flux({2.25,1,1.25},1),0);
    check(a.flux({2.25,1,1.25},1)>0);
    balance(a,world);
    auto p=policy(mode);
    p.fresh=true;
    Air fresh(8,4,world,{},p);
    fresh.advance(dt,0,{},hot);
    fresh.advance(dt,0);
    near(fresh.flux({2.25,1,1.25},1),a.flux({2.25,1,1.25},1));
    size_t hits=0;
    for(int i=0;i<80;++i) hits+=a.advance(dt,0).hits;
    check(hits>0);
}
void connected() {
    Box duct{{0,0,0},{32,2,4}};
    Air a(32,4,duct,{},policy(R::mixed));
    Scene s;
    for(double z:{1.5,2.5}) gridBox(s,{{4,0,z-t},{28,1,z+t}},1,0);
    gridBox(s,{{4,1-t,1.5},{28,1+t,2.5}},2,0);
    auto read=[&] {
        double net=0;
        for(double y:{.25,.75}) for(double z:{1.75,2.25}) net+=a.flux({6,y,z},0);
        return net;
    };
    auto w=a.advance(dt,.75,IndependentAir::panels(32,4,s));
    check(w.unknowns<w.cells);
    near(read(),.75);
    gridBox(s,{{26-t,0,1.5},{26+t,1,2.5}},3,0);
    a.advance(dt,.75,IndependentAir::panels(32,4,s));
    near(read(),0);
    balance(a,duct);
}
void pulses() {
    DriftAir a(8,4,world,R::mixed);
    double out=0,added=0,taken=0;
    Air::Deposit hot[]={{source,{0,630}}};
    for(int i=0;i<160;++i) {
        if(i%20==0) {
            a.release({{0,.5,1},{.5,1,1.5}},.1);
            added+=.1;
        }
        auto w=a.advance(dt,.75,{},std::span(hot).first(i<40?1:0));
        taken+=w.beforeG+w.crossedG;
        out+=w.exported().smoke;
        near(a.inventory().smoke+out,added);
    }
    check(taken>.5 && taken<=added+1e-12);
}
}
int main() {
    reject([]{Air a(8,4,world,{},policy(static_cast<R>(99)));});
    for(auto r:{R::fine,R::metre,R::twoMetres,R::mixed,R::core}) {
        prescribed(r);
        if(r!=R::fine) closure(r);
        if(r==R::mixed || r==R::core) relayout(r);
    }
    connected();
    pulses();
}
