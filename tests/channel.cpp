#include "reach.hpp"
#include "natural_water.hpp"
#include "channel_flux.hpp"
#include <source_location>
#include <string>

using namespace spatial;
using spatial::examples::Reach;
namespace {
void check(bool ok,std::source_location p=std::source_location::current()) {
    if(!ok) throw std::runtime_error("channel check at "+std::to_string(p.line()));
}
void near(double a,double b,double error=1e-8,std::source_location p=std::source_location::current()) {
    check(std::abs(a-b)<error,p);
}
void reject(auto action) {
    try {action();} catch(const std::invalid_argument &) {return;}
    check(false);
}
Liquid batch(double kg,double c=12.) {return {kg,kg*c*4180};}
Domains bed(std::vector<double> levels,Rigid frame={},int gap=-1) {
    Scene s;
    for(unsigned i=0;i<levels.size();++i) {
        Box box{{double(i),-2,-1},{i+1.,levels[i],1}};
        if(int(i)==gap) s.unavailable.push_back(box);
        else s.items.push_back({1+i,box,0});
    }
    Domain d{7,0,frame,std::make_shared<const Obstacles>(s)};
    return Domains(1,{&d,1});
}
void recedingFront() {
    // In a receding film the wave speed can vanish when added to the
    // velocity. The small remaining flux is still 1/2 h sqrt(g h).
    double h=1e-36,u=.125;
    double q=.5*h*std::sqrt(shallow::g*h);
    auto a=shallow::interfaceFlux(0,h,0,u,0,1);
    auto b=shallow::interfaceFlux(h,0,-u,0,0,1);
    near(a.q/q,-1.,1e-13);
    near(b.q/q,1.,1e-13);
    near(a.left/q,-u,1e-13);
    near(b.right/q,-u,1e-13);
}
void equilibrium() {
    auto pose=Rigid::rotation({0,1,0},.7,{-22,0,11});
    auto t=bed({0,.5,.25,2},pose);
    OpenChannel a(4,1,t,pose);
    for(unsigned i=0;i<3;++i) a.pour(i,batch(1000*(1-a.floor(i)),20*i));
    a.advance();
    check(a.resting());
    for(unsigned k=0;k<120;++k) a.advance();
    check(a.level(3)==2 && a.depth(3)==0);
    for(unsigned i=0;i<3;++i) {
        near(a.level(i),1.);
        near(a.temperature(i),20*i);
        check(!a.velocity(i) && !a.discharge(i));
    }
    auto before=a.checkpoint();
    reject([&]{a.drain(0,1e9);});
    reject([&]{a.pour(1,batch(1),1e6);});
    reject([&]{a.gate(2,1.1);});
    reject([&]{a.gate(0,1.);});
    reject([&]{OpenChannel(4,1,bed({0,.5,.25,2},pose,1),pose);});
    reject([&]{OpenChannel(4,1,bed({0,.5,.25},pose),pose);});
    check(a.checkpoint()==before);
    auto b=OpenChannel::restore(before,OpenChannel(4,1,t,pose));
    check(b.checkpoint()==before && b.resting());
    reject([&]{OpenChannel::restore(before,OpenChannel(4,1,bed({0,.25,.25,2},pose),pose));});
    reject([&]{OpenChannel::restore(before,OpenChannel(4,1,bed({0,.5,.25,2})));});
    // Give a dry section momentum. Reject even with a valid checksum.
    before[172+40*3+24+7]=64;
    before.resize(before.size()-4);
    records::Writer forged{before};
    records::seal(forged);
    reject([&]{OpenChannel::restore(forged.data,a);});
}
void gates() {
    auto t=bed({0,0,0,0});
    OpenChannel w(4,2,t);
    for(unsigned i=0;i<4;++i) w.pour(i,batch(i<2?2000:1000,i<2?30:5));
    w.gate(2,0);
    near(w.gateForce(),9810*.75);
    for(int k=0;k<240;++k) w.advance();
    check(w.resting() && w.temperature(2)==5);
    auto narrow=w;
    narrow.gate(2,.25);
    w.gate(2,1.);
    w.advance();narrow.advance();
    near(w.discharge(1),4*narrow.discharge(1));
    near(narrow.momentum(),.25*w.momentum());
    check(w.temperature(2)>5 && w.temperature(2)<30);
    near(w.storedKg(1),2000-w.discharge(1)*1000/60);
    // At uniform depth the constant signed velocity must survive and carry
    // material across the gauge before the end-wall response can reach it.
    for(double speed:{-.7,.7}) {
        OpenChannel current(4,2,t);
        for(unsigned i=0;i<4;++i) current.pour(i,batch(2000),speed);
        double initial=current.momentum(),energy=current.energy();
        auto reaction=current.advance();
        near(current.velocity(1),speed);
        near(current.velocity(2),speed);
        near(current.discharge(1),2*speed);
        near(current.momentum()-initial,reaction);
        check(current.energy()<energy);
        auto removed=current.drain(1,500);
        near(removed.kg,500);
        near(current.velocity(1),speed);
        near(current.momentum(),initial+reaction-500*speed);
    }
    // Both edges of this pocket are dry above its head. The exposed
    // vertical risers still have to oppose an incoming current.
    OpenChannel pocket(3,1,bed({2,0,2}));
    pocket.pour(1,batch(1000),1.);
    pocket.advance();
    check(pocket.momentum()<1000 && pocket.storedKg(1)==1000);
}
void front() {
    auto t=bed(std::vector<double>(64));
    OpenChannel w(64,1,t);
    NaturalWater flat(64,1,t);
    auto hot=batch(4000,24);
    w.pour(0,hot);flat.pour(0,hot);
    check(flat.level(32)==.0625 && w.level(32)==0.);
    for(unsigned k=1;k<=1200;++k) {
        w.advance();
        if(k<32) check(w.level(32)==0.);
        if(k==200) {
            auto before=w.checkpoint();
            w=OpenChannel::restore(before,OpenChannel(64,1,t));
            check(w.checkpoint()==before);
        }
    }
    check(w.depth(32)>.01);
    near(w.temperature(32),24.);
    near(w.inventory().kg,hot.kg);
    near(w.inventory().joules,hot.joules,1e-4);
    // Small long-wave limit. The reflected half of an initial perturbation
    // starts at -x, so the combined centroid travels sqrt(g*h) * t.
    for(double dx:{1.,.5,.25,.125}) {
        unsigned n=unsigned(64/dx);
        OpenChannel a(n,1,t,{},dx);
        for(unsigned i=0;i<n;++i) a.pour(i,batch(1000*dx*(i*dx<4?1.0001:1.)));
        for(unsigned k=0;k<480;++k) a.advance();
        double mass=0,moment=0;
        for(unsigned i=0;i<n;++i) {
            double d=(a.depth(i)-1)*dx;
            mass+=d;
            moment+=(i+.5)*dx*d;
        }
        near(mass,.0004);
        near(moment/mass,8*std::sqrt(9.81),.02);
    }
}
void reflected() {
    Reach lab;
    auto &w=lab.water;
    near(w.m3(),66);
    check(std::abs(w.seconds()-2)<1e-12 && !lab.closed());
    lab.key('D');
    auto thermal=w.inventory().joules;
    auto copy=Reach::restore(lab.checkpoint());
    double initial=w.energy();
    for(int k=1;k<=600;++k) {
        auto p=w.momentum();
        double receipt=w.advance();
        near(w.momentum()-p,receipt);
        near(w.m3(),66.);
        near(w.inventory().joules,thermal,.0001);
        check(!w.discharge(26) && w.energy()<=initial+1e-7);
        initial=w.energy();
        if(k==120) check(w.discharge(18)>3);
        if(k==240) check(w.discharge(18)>1 && w.level(19)>w.level(18) && w.gateForce()>18000);
        if(k==420) check(w.discharge(18)<-1 && w.velocity(18)<-.5);
        copy.advance();
        check(copy.checkpoint()==lab.checkpoint());
        if(k==250) copy=Reach::restore(lab.checkpoint());
    }
    lab.key('B');
    near(w.m3(),74);
    check(w.temperature(35)<8 && !w.discharge(26));
    lab.key('D');
    lab.key('A');
    near(w.m3(),82);
    lab.key('R');
    near(w.m3(),74);
    auto bad=lab.checkpoint();
    bad.back()^=1;
    reject([&]{Reach::restore(bad);});
}
void interventions() {
    Reach lab;
    unsigned seed=47;
    for(unsigned i=0;i<6000;++i) {
        seed=1664525u*seed+1013904223;
        if(i%19==0) lab.key("ABDRR"[seed%5]);
        lab.advance();
        if(i%41==0) {
            auto before=lab.checkpoint();
            lab=Reach::restore(before);
            check(before==lab.checkpoint());
        }
    }
}
}
int main() {recedingFront();equilibrium();gates();front();reflected();interventions();}
