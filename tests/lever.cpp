#include "lever.hpp"
#include <cstdio>
#include <source_location>
#include <string>
#include <random>

using namespace spatial;
using namespace spatial::mechanics;
namespace {
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok) throw std::runtime_error("lever line "+std::to_string(loc.line()));
}
void near(double a,double b,double eps=1e-10) {
    if(!(std::abs(a-b)<=eps)) {
        std::fprintf(stderr,"%.17g expected %.17g, tolerance %.3g\n",a,b,eps);
        check(false);
    }
}
void reject(auto f,std::source_location loc=std::source_location::current()) {
    try {f();} catch(const std::invalid_argument &) {return;}
    check(false,loc);
}
constexpr Lever standard{.8,.8,.08,.10,600,.52};
constexpr Lever longArm{.5,1,.08,.10,600,.52};
void support(const LeverRig &a,LeverState before,LeverStep q) {
    auto s=a.state();
    auto b=a.beam();
    auto m=a.loads();
    double dt=s.time-before.time;
    auto rate=[](LeverState v){return std::cos(v.angle)*v.omega;};
    auto horizontal=[](LeverState v){return -std::sin(v.angle)*v.omega;};
    double dv=rate(s)-rate(before);
    near((q.leftSupport-m.left*m.gravity)*dt,-m.left*b.left*dv);
    near((q.rightSupport-m.right*m.gravity)*dt,m.right*b.right*dv);
    near(q.pivot.x*dt,b.mass()*b.centre()*(horizontal(s)-horizontal(before)));
    near((q.pivot.y-(b.mass()+m.left+m.right)*m.gravity)*dt,
         (b.mass()*b.centre()+m.right*b.right-m.left*b.left)*dv);
}
}
int main() {
    {
        LeverRig a(longArm,{9.6,3});
        near(a.beam().mass(),7.2);
        near(a.beam().centre(),.25);
        near(a.beam().inertia(),7.2*(.25+.08*.08/12));
        near(a.inertia(),a.beam().inertia()+9.6*.25+3);
        near(a.drive(),0);
        auto q=a.advance();
        check(a.resting() && !q.retained);
        near(q.pivot.y,(7.2+9.6+3)*9.81);
        auto bytes=a.checkpoint();
        auto copy=LeverRig::restore(bytes);
        auto held=copy.advance();
        check(held.retained && !held.intervals && copy.resting());
        near(held.pivot.y,q.pivot.y);
        copy.restUntil(60);
        near(copy.state().time,60);
        // Equal carriage moments alone leave the beam's own weight.
        near(copy.configure({6,3}),0);
        check(!copy.resting());
        near(copy.drive(),-1.8*9.81);
        reject([&]{copy.restUntil(61);});
        copy.advance();
        check(copy.state().omega<0);
    }
    for(double sign:{-1.,1.}) {
        // A constant-speed arrival exactly at the request boundary
        // includes the stop impulse before publication.
        LeverRig coast(standard,{0,0},{0,sign});
        auto end=coast.advance(standard.limit);
        check(end.impacts==1 && coast.resting());
        near(end.stopLoss,.5*standard.inertia());
        LeverRig tiny(standard,{0,0,-sign*standard.inertia()},{0,sign*1e-18});
        tiny.advance(.75);
        near(tiny.state().omega,-sign*.75);
        // Symmetric bare bar with constant torque has constant inertia.
        double torque=sign*7;
        LeverRig a(standard,{0,0,torque});
        double alpha=torque/a.inertia();
        a.advance(.2);
        near(a.state().omega,alpha*.2);
        near(a.state().angle,alpha*.02);
        near(a.momentum(),torque*.2);
        auto before=a.momentum();
        auto q=a.advance(.6);
        check(q.impacts==1 && a.resting());
        near(a.state().angle,sign*standard.limit);
        near(q.stopLoss,7*standard.limit);
        near(a.momentum()-before,.6*torque+q.stopImpulse);
        auto held=a.advance(.5);
        check(held.retained && !held.stopLoss && held.work==0);
        near(held.stopImpulse,-torque*.5);
        a.configure({0,0,-torque});
        a.advance(.1);
        near(a.state().omega,-alpha*.1);
        // An initially outward velocity is arrested, then immediately
        // released by the inward torque within the same interval.
        LeverRig b(standard,{0,0,-torque},{sign*standard.limit,sign*1.5});
        auto z=b.advance(.1);
        near(z.stopLoss,.5*b.inertia()*1.5*1.5);
        near(z.stopImpulse,-sign*1.5*b.inertia());
        near(b.state().angle,a.state().angle);
        near(b.state().omega,a.state().omega);
    }
    {
        // With sliding masses and no external drive, integrate reciprocal
        // speed over angle as an independent clock from constant energy.
        LeverRig a(longArm,{9.6,3,0,0},{.03,1});
        double start=a.kinetic();
        auto before=a.state();
        auto q=a.advance(.36);
        support(a,before,q);
        constexpr int slices=1024;
        double dx=(a.state().angle-.03)/slices;
        double elapsed=0;
        for(int i=0;i<=slices;++i) {
            double c=std::cos(.03+i*dx);
            double inertia=7.2*(.25+.08*.08/12)+5.4*c*c;
            double weight=(i==0 || i==slices)?1:i%2?4:2;
            elapsed+=std::sqrt(inertia/(2*start))*weight*dx/3;
        }
        near(elapsed,.36);
        near(a.kinetic(),start);
        check(a.state().omega>1);
        // Add 2 kg travelling with the right carriage. Its change in
        // kinetic and gravitational energy is an explicit external input.
        auto s=a.state();
        auto next=a.loads();
        next.gravity=9.81;
        near(a.configure(next),0);
        next.right+=2;
        double v=s.omega*std::cos(s.angle);
        near(a.configure(next),v*v+2*9.81*std::sin(s.angle));
        near(a.state().angle,s.angle);
        near(a.state().omega,s.omega);
        near(a.state().time,s.time);
        auto bytes=a.checkpoint();
        auto reloaded=LeverRig::restore(bytes);
        for(int i=0;i<100;++i) {a.advance();reloaded.advance();}
        check(a.checkpoint()==reloaded.checkpoint());
        // False rest with an otherwise valid integrity field.
        bytes[4]=1;
        bytes.resize(bytes.size()-4);
        records::Writer w;
        w.data=bytes;
        w.put(records::checksum(w.data));
        reject([&]{LeverRig::restore(w.data);});
        reject([&]{LeverRig::restore(bytes);});
    }
    {
        LeverRig a(standard,{9,8});
        auto z=a.advance(1e-6);
        near(a.state().omega/1e-6,.8*9.81/a.inertia(),1e-9);
        auto before=a.state();
        auto q=a.advance(.6);
        support(a,before,q);
        check(!q.impacts && q.work==0 && z.work==0);
        near(a.kinetic(),.8*9.81*std::sin(a.state().angle),1e-9);
        q=a.advance(1.);
        check(q.impacts==1 && a.resting());
        near(q.stopLoss,.8*9.81*std::sin(standard.limit),1e-8);
        auto first=a.checkpoint();
        reject([&]{a.configure({-1,2});});
        reject([&]{a.advance(0);});
        check(a.checkpoint()==first);
        // Swap the mass advantage at rest and drive the opposite way.
        near(a.configure({8,9}),1.6*9.81*std::sin(standard.limit));
        a.advance();
        check(a.state().omega<0);
        LeverRig weak(standard,{8,8,1e-12});
        weak.advance();
        check(weak.state().omega>0 && !weak.resting());
    }
    {
        reject([]{LeverRig b(standard,{},{.53});});
        reject([]{LeverRig b({.limit=1.6});});
        // Reject a transient speed beyond the supported range before reaching a stop.
        LeverRig b({.01,.01,.01,.01,1,.5},{0,0,1e7});
        auto initial=b.checkpoint();
        reject([&]{b.advance(.1);});
        check(initial==b.checkpoint());
    }
    // Compare a single advance with many smaller calls over equal time.
    std::mt19937 rng(1982);
    auto x=[&](){return double(rng())/rng.max()*2-1;};
    for(int i=0;i<256;++i) {
        LeverRig coarse(i%2?standard:longArm,{10+8*x(),10+8*x(),50*x()},{x()*.5,x()*3});
        auto fine=coarse;
        auto before=coarse.state();
        auto q=coarse.advance(.5);
        support(coarse,before,q);
        double loss=0;
        for(int k=0;k<512;++k) loss+=fine.advance(1./1024).stopLoss;
        near(coarse.state().angle,fine.state().angle,1e-8);
        near(coarse.state().omega,fine.state().omega,1e-8);
        near(q.stopLoss,loss,1e-7);
        near(q.residual,0,1e-7);
    }
}
