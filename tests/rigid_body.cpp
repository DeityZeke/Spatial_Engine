#include "rigid_body.hpp"
#include "surface_force.hpp"
#include <numbers>
#include <source_location>
#include <string>

using namespace spatial;
using namespace spatial::mechanics;
namespace {
constexpr Vec up{0,1,0},g{0,-9.81,0};
constexpr double pi=std::numbers::pi;
void check(bool ok,std::source_location line=std::source_location::current()) {
    if(!ok) throw std::runtime_error("M3a line "+std::to_string(line.line()));
}
void reject(auto test) {
    try {test();} catch(const std::invalid_argument &) {return;}
    check(false);
}
Body3 ball(DomainId id,double kg,Vec p={},Vec v={}) {
    return {id,1,Solid::ball,{.5,0,0},kg*6/pi,{p},v};
}
Vec linear(const Body3 &b) {return b.velocity*b.mass();}
Vec angular(const Body3 &b) {return b.spinMomentum+cross(b.pose.origin,linear(b));}
void freeMotion() {
    auto a=ball(1,2),b=ball(2,100);
    for(int i=0;i<240;++i) {
        a.fly(1./240,g);
        b.fly(1./240,g);
    }
    check(a.pose.origin==b.pose.origin && length(a.pose.origin-g*.5)<1e-12);
    Body3 block{3,2,Solid::box,{1,2,3},2};
    check(block.mass()==12 && block.principal()==Vec{13,10,5});
    for(int axis=0;axis<3;++axis) {
        auto sample=block;
        sample.pose=Rigid::rotation({2,8,-4},.63,{5,2,-1});
        auto n=axis==0?sample.pose.x:axis==1?sample.pose.y:sample.pose.z;
        sample.fly(.1,{},{{},n*3});
        check(length(sample.omega()-n*(.3/block.principal()[axis]))<1e-12);
    }
    block.spinMomentum={3,5,-1};
    double initial=block.kinetic();
    auto turn=Rigid::rotation({1,2,3},.8,{7,4,-2});
    auto other=block;
    other.pose=turn;
    other.spinMomentum=turn.direction(block.spinMomentum);
    for(int i=0;i<2400;++i) {
        block.fly(1./240,{});
        other.fly(1./240,{});
    }
    check(std::abs(block.kinetic()-initial)<1e-10 && block.spinMomentum==Vec{3,5,-1});
    check(length(turn.direction(block.pose.y)-other.pose.y)<1e-10);
    auto copy=Body3::restore(block.checkpoint());
    block.fly(.3,g);
    copy.fly(.3,g);
    check(block.checkpoint()==copy.checkpoint());
    auto bad=block.checkpoint();
    bad[17]^=1;
    reject([&]{Body3::restore(bad);});
    auto before=block.checkpoint();
    reject([&]{block.fly(-1,g);});
    reject([&]{block.impulse({NAN,0,0});});
    check(before==block.checkpoint());
}
void pairs() {
    for(double m:{1.,3.}) for(double e:{0.,.35,1.}) {
        auto a=ball(1,1,{-2,1,0},{1000,0,0}),b=ball(2,m,{2,1,0});
        auto q=collideBalls(a,b,.01,g,{e});
        double v=1000*(1+e)/(1+m);
        check(q.hits==1 && std::abs(b.velocity.x-v)<1e-9);
        check(std::abs(a.velocity.x-(1000-v*m))<1e-9);
        check(std::abs(q.lossJ-.5e6*m/(1+m)*(1-e*e))<1e-8);
        check(b.pose.origin.x>=a.pose.origin.x+1-1e-9);
    }
    auto a=ball(1,2,{-2,0,.5},{8,.5,0}),b=ball(2,3);
    auto p=linear(a),l=angular(a);
    double k=a.kinetic();
    auto q=collideBalls(a,b,.4,{},{.5,.4,.3});
    check(q.hits==1 && length(a.omega())>.1 && length(b.omega())>.1);
    check(length(linear(a)+linear(b)-p)<1e-10 && length(angular(a)+angular(b)-l)<1e-10);
    check(std::abs(a.kinetic()+b.kinetic()+q.lossJ-k)<1e-10);
    // Elastic off-centre normal impulse, common point on two box faces.
    Body3 x{1,1,Solid::box,{1,1,1},1,{{-.5,0,0}},{1,0,0}};
    auto y=x;
    y.id=2;y.pose.origin.x=.5;y.velocity={};
    auto hit=strike(x,y,{0,.25,0},{-1,0,0},1);
    check(std::abs(hit.normalImpulse-2/2.75)<1e-12 && std::abs(hit.lossJ)<1e-12);
    check(x.omega().z>0 && y.omega().z<0 && length(angular(x)+angular(y))<1e-12);
    auto before=x.checkpoint();
    reject([&]{collideBalls(x,y,.1,g,{});});
    reject([&]{strike(x,x,{},{1,0,0},.4);});
    check(before==x.checkpoint());
}
void plane() {
    for(auto shape:{Solid::ball,Solid::box,Solid::cylinder}) for(double e:{0.,.4,1.}) {
        auto a=ball(1,1,{0,1.5,0});
        a.shape=shape;
        if(shape!=Solid::ball) a.size.y=1;
        if(shape==Solid::box) a.size.z=1;
        double t=std::sqrt(2/9.81)*(1+e);
        auto q=a.onPlane(t+1e-9,g,up,0,{e});
        check(q.hits==1 && std::abs(a.pose.origin.y-.5-e*e)<1e-9);
        check(std::abs(q.lossJ-a.mass()*9.81*(1-e*e))<1e-9);
    }
    auto drop=ball(1,1,{0,1.5,0});
    double energy=drop.mass()*9.81*1.5;
    for(int i=0;i<1000;++i) {
        auto q=drop.onPlane(.01,g,up,0,{.65,.5,.4});
        energy-=q.lossJ+q.captureJ;
        check(std::abs(energy-drop.kinetic()-drop.mass()*9.81*drop.pose.origin.y)<1e-8);
    }
    check(drop.velocity==Vec{} && drop.pose.origin.y==.5);
    auto fast=ball(1,1,{0,5,0},{0,-500,0});
    auto crash=fast.onPlane(.02,{},up,0,{1});
    check(crash.hits==1 && std::abs(fast.pose.origin.y-6)<1e-10);
    Body3 block{2,1,Solid::box,{1,1,1},1,{{0,.5,0}}};
    check(block.onPlane(.1,g,up,0,{0,.5,.4},{{4,0,0}}).supported);
    check(length(block.velocity)<1e-12);
    block.onPlane(.1,g,up,0,{0,.5,.4},{{6,0,0}});
    check(std::abs(block.velocity.x-(6-.4*9.81)*.1)<1e-12);
    Body3 tall{2,1,Solid::box,{.1,1,.1},100,{{0,.5,0}}};
    auto before=tall.checkpoint();
    reject([&]{tall.onPlane(.1,g,up,0,{0,.5,.4},{{4,0,0}});});
    check(tall.checkpoint()==before);
    auto skid=ball(1,1,{0,.5,0},{2,0,0});
    double k=skid.kinetic();
    auto q=skid.onPlane(.5,g,up,0,{0,.6,.4});
    check(std::abs(skid.velocity.x-10./7)<1e-11 && length(skid.velocityAt(up*(-.5)))<1e-11);
    check(std::abs(q.lossJ+skid.kinetic()-k)<1e-10);
    Vec n{.6,.8,0};
    auto slope=ball(1,1,n*.5);
    slope.onPlane(.5,g,n,0,{0,.6,.4});
    check(std::abs(length(slope.velocity)-.5*9.81*.6*5/7)<1e-11);
    check(length(slope.velocityAt(n*(-.5)))<1e-10);
}
void sweep() {
    std::vector<Body3> line;
    for(unsigned i=0;i<16;++i)
        line.push_back(ball(i+1,1,{2.*i,0,0},{i?0.:20.,0,0}));
    auto next=line;
    std::reverse(next.begin(),next.end());
    auto q=sweepBalls(line,.76,g,{1});
    check(q.hits==15 && q.passes==16 && q.lossJ<1e-8);
    check(std::abs(line.back().velocity.x-20)<1e-10);
    sweepBalls(next,.76,g,{1});
    for(size_t i=0;i<line.size();++i)
        check(line[i].checkpoint()==next[line.size()-1-i].checkpoint());
    std::array simultaneous={ball(1,1,{-2,0,0},{2,0,0}),ball(2,1),ball(3,1,{2,0,0},{-2,0,0})};
    auto old=simultaneous;
    reject([&]{sweepBalls(simultaneous,.7,{},{1,.3,.2});});
    for(size_t i=0;i<old.size();++i) check(old[i].checkpoint()==simultaneous[i].checkpoint());
    auto shared=sweepBalls(simultaneous,.7,{},{1});
    check(shared.hits==2 && shared.islands==1 && shared.largestIsland==3 && shared.lossJ<1e-10);
    for(size_t i=0;i<old.size();++i)
        check(length(old[i].velocity+simultaneous[i].velocity)<1e-10);
    // Mixing a valid first impact with a later unsupported island must
    // leave even the independent pair and its clock unchanged.
    std::vector<Body3> mixed={ball(4,1,{-1,2,0},{2,0,0}),ball(5,1,{.5,2,0})};
    mixed.insert(mixed.end(),old.begin(),old.end());
    auto before=mixed;
    reject([&]{sweepBalls(mixed,.7,g,{.5,.4,.2});});
    for(size_t i=0;i<mixed.size();++i) check(before[i].checkpoint()==mixed[i].checkpoint());
    // Unequal masses, scrambled identities and an initially separating
    // last member. Only the first three share the incoming momentum.
    auto split=std::array{ball(4,1,{-1,0,0},{6,0,0}),ball(2,2),ball(1,3,{1,0,0}),
                          ball(3,1,{2,0,0},{4,0,0})};
    auto stopped=sweepBalls(split,.1,{},{});
    check(stopped.hits==2 && stopped.contacts==3 && std::abs(stopped.lossJ-15)<1e-10);
    for(size_t i=0;i<4;++i) check(std::abs(split[i].velocity.x-(i==3?4:1))<1e-10);
    // A rigid, touching train has one simultaneous compression. The
    // separated control above has successive independent collisions.
    for(double e:{0.,.75,1.}) {
        for(unsigned i=0;i<line.size();++i)
            line[i]=ball(i+1,1,{double(i),0,0},{i?0.:16.,0,0});
        auto packet=sweepBalls(line,.01,g,{e});
        check(packet.hits==15 && packet.largestIsland==16 && packet.islands==1);
        for(size_t i=0;i<line.size();++i)
            check(std::abs(line[i].velocity.x-(1+e-(i?0:16*e)))<1e-10);
        check(std::abs(packet.lossJ-120*(1-e*e))<1e-9);
    }
    std::vector<Body3> pairs;
    for(unsigned i=0;i<50;++i) {
        pairs.push_back(ball(2*i+1,1,{-1,0,2.*i},{2,0,0}));
        pairs.push_back(ball(2*i+2,1,{1,0,2.*i},{-2,0,0}));
    }
    auto lanes=pairs;
    auto many=sweepBalls(pairs,.5,g,{1});
    check(many.hits==50 && many.passes==2 && many.axisCandidates>many.sweptPairs);
    auto sparse=sweepBalls(lanes,.5,g,{1},SweepAxis::adaptive);
    check(sparse.axisCandidates<many.axisCandidates && sparse.hits==many.hits);
    for(size_t i=0;i<pairs.size();++i) check(pairs[i].checkpoint()==lanes[i].checkpoint());
    // Exercise the third choice of axis with unequal masses, a changing
    // search order and tangential impulse.
    auto row=std::array{ball(3,1,{0,20,0}),ball(1,1,{1,.2,0},{-2,0,0}),ball(2,2,{-1,0,0},{2,0,0})};
    auto vertical=row;
    sweepBalls(row,.5,g,{.8,.4,.3});
    sweepBalls(vertical,.5,g,{.8,.4,.3},SweepAxis::adaptive);
    for(size_t i=0;i<row.size();++i) check(row[i].checkpoint()==vertical[i].checkpoint());
    pairs[0].id=pairs[1].id;
    reject([&]{sweepBalls(pairs,.1,g,{});});
}
void drag() {
    // 1 kg sheet, 1 m², Cn=1, rho=1.2. Explicit force sampling.
    Body3 sheet{1,3,Solid::box,{1,.1,1},10};
    Panel panel{{},{1,0,0},{0,0,1},.1,10,1};
    for(int i=0;i<1200;++i) {
        auto q=surfaceLoad({&panel,1},sheet.pose,sheet.velocity,sheet.omega(),
                          [](Vec){return Air{{},1.2};});
        sheet.fly(1./240,g,{q.force,q.moment});
    }
    check(std::abs(sheet.velocity.y+std::sqrt(9.81/.6))<1e-8);
    Wrench w;
    w.add({0,0,10},{.3,0,0});
    sheet.fly(.1,g,w);
    check(std::abs(sheet.spinMomentum.y+.3)<1e-12);
}
}
int main() {freeMotion();pairs();plane();sweep();drag();}
