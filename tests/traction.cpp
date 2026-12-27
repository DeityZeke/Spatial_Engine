#include "traction.hpp"
#include "cylinder_contact.hpp"
#include <cstdio>
#include <numbers>
#include <random>

using namespace spatial;
using namespace spatial::mechanics;

namespace {
void check(bool ok) {if(!ok) throw std::runtime_error("traction control failed");}
void near(double a,double b,double eps=1e-10) {
    if(!(std::abs(a-b)<=eps)) {
        std::fprintf(stderr,"%.17g expected %.17g, tolerance %.3g\n",a,b,eps);
        check(false);
    }
}
void reject(auto f) {
    try {f();} catch(const std::invalid_argument &) {return;}
    check(false);
}
// Compare reported forces (including impulses) with independent impulse
// and angular momentum balances at the centre. No wall moment.
TractionStep advance(DiscRig &a,double h) {
    auto d=a.body();
    auto u=a.settings();
    auto q=a.advance(h);
    auto &b=a.body();
    near(d.mass()*(b.vx-d.vx),(q.wall+q.friction+u.force)*h,1e-8);
    near(d.mass()*(b.vy-d.vy),(q.support-d.mass()*u.gravity)*h,1e-8);
    near(d.inertia()*(b.omega-d.omega),(u.torque+d.radius*q.friction)*h,1e-8);
    near(q.work,u.force*(b.x-d.x)+u.torque*(b.angle-d.angle),1e-8);
    near(q.residual,0,1e-8);
    check(q.slidingLoss>=0 && q.impactLoss>=0);
    return q;
}
}

int main() {
    Disc d;
    Traction t;
    double r=d.radius,m=std::numbers::pi*.17*.17*.09*2600,I=.5*m*r*r;
    near(d.mass(),m);
    near(d.inertia(),I);
    // Translation from axle force, translation from torque and weak
    // forces have the same rolling constraint below the traction cap.
    for(double width:{.09,.144}) for(double force:{1e-10,20.,-20.}) for(double torque:{0.,-4.,4.}) {
        auto b=d;
        b.width=width;
        auto u=t;
        u.force=force;
        u.torque=torque;
        DiscRig a(b,u);
        double acc=(force-torque/r)/(1.5*m*width/.09);
        auto q=advance(a,.8);
        near(a.body().vx,.8*acc);
        near(a.body().x,.32*acc);
        check(!a.resting() && a.body().vx!=0 && !a.body().slip() && !q.slidingLoss);
        near(q.friction,-(force+2*torque/r)/3);
        // The reference uses an outward-pointing radial axle. A straight
        // track along +X has the opposite sign. This compares tread phase.
        OrbitWheel ref{.32,r,width,2600};
        near(-a.body().angle,ref.roll(a.body().x/ref.orbit));
    }
    {
        // Unwrap one exact orbit from rest. Exclude transverse steering
        // from the circular reference for the matching straight-line work.
        OrbitWheel reference{.32,r,d.width,d.density};
        DiscRig a(d,{.force=20});
        double distance=2*std::numbers::pi*reference.orbit;
        double duration=std::sqrt(3*m*distance/20);
        for(int k=0;k<10;++k) advance(a,duration/10);
        near(a.body().x,distance);
        near(-a.body().angle,reference.roll(2*std::numbers::pi));
        double speed=a.body().vx/reference.orbit;
        double transverse=m*(r*r/4+d.width*d.width/12);
        near(a.body().kinetic(),.5*(reference.reflectedInertia()-transverse)*speed*speed);
    }
    {
        // Airborne angular momentum follows only the applied couple.
        DiscRig a({.y=2,.vx=.4,.omega=9},{.force=-30,.torque=-.2});
        auto q=advance(a,.05);
        near(I*(a.body().omega-9),-.2*.05);
        near(m*(a.body().vx-.4),-30*.05);
        check(!q.support && !q.friction);
    }
    // Over the static limit, resistance drops to the kinetic value.
    for(double sign:{-1.,1.}) {
        auto u=t;
        u.force=sign*3*t.grip*m*t.gravity*1.01;
        DiscRig a(d,u);
        auto q=advance(a,.1);
        near(q.friction,-sign*t.slide*m*t.gravity);
        check(q.slidingLoss>0 && a.body().slip()*sign>0);

        auto b=d;
        b.vx=sign*2;
        DiscRig skid(b);
        double catchTime=2/(3*t.slide*t.gravity);
        auto z=advance(skid,.5);
        near(skid.body().vx,sign*4./3);
        near(skid.body().omega,-sign*4/(3*r));
        near(skid.body().x,sign*(4./3*.5+catchTime/3));
        near(z.slidingLoss,m*4/6);
        check(z.intervals==2 && !skid.body().slip());
        near(advance(skid,.5).slidingLoss,0);
    }
    {
        auto b=d;
        b.y+=.5;
        b.vx=1;
        DiscRig fall(b);
        auto q=advance(fall,.2);
        near(fall.body().y,b.y-.5*t.gravity*.04);
        near(fall.body().vy,-.2*t.gravity);
        check(!q.support && !q.friction);
        q=advance(fall,.2);
        check(q.impacts==1);
        near(q.impactLoss,.5*m*t.gravity);
        near(fall.body().vx,2./3);
        near(fall.body().omega,-2/(3*r));
        near(q.slidingLoss,m/6);
        // The impulse passes through the floor point. About this point
        // angular momentum is I*w - m*r*vx, preserved through the strike.
        near(I*fall.body().omega-m*r*fall.body().vx,-m*r);
        auto smooth=t;
        smooth.grip=smooth.slide=0;
        DiscRig free(b,smooth);
        advance(free,.4);
        near(free.body().vx,1);
        near(free.body().omega,0);
    }
    {
        auto b=d;
        b.vx=3;
        b.omega=-3/r;
        auto u=t;
        u.limit=r+.3;
        DiscRig end(b,u);
        auto q=advance(end,.2);
        check(q.impacts==1 && q.wall<0 && end.body().vx==0 && end.body().omega<0);
        near(end.body().x,.3);
        advance(end,1.);
        check(end.resting());
        auto prev=end.checkpoint();
        reject([&]{end.configure({.limit=.2});});
        reject([&]{end.advance(0);});
        check(prev==end.checkpoint());
        auto restored=DiscRig::restore(prev);
        check(restored.resting() && advance(restored,.1).retained);
        restored.restUntil(80);
        near(restored.seconds(),80);
        u.force=-1;
        restored.configure(u);
        check(!restored.resting());
        reject([&]{restored.restUntil(81);});
        advance(restored,.25);
        check(restored.body().vx<0);
    }
    {
        auto u=t;
        u.force=50;
        u.torque=r*u.force;
        DiscRig a(d,u);
        near(advance(a,.4).friction,-50);
        check(a.resting());
        auto q=advance(a,.1);
        near(q.friction,-50);
        check(q.retained && !q.intervals);
        u.grip=u.slide=.05;
        a.configure(u);
        advance(a,.1);
        check(a.body().vx>0 && a.body().omega>0);
        auto bytes=a.checkpoint();
        auto replay=DiscRig::restore(bytes);
        advance(replay,.2);
        advance(a,.2);
        check(a.checkpoint()==replay.checkpoint());
        // A valid checksum cannot authorize retained rest on a moving state.
        auto fake=bytes;
        fake.resize(fake.size()-4);
        fake[12]=1;
        records::Writer w;
        w.data=std::move(fake);
        w.put(records::checksum(w.data));
        reject([&]{DiscRig::restore(w.data);});
        bytes.back()^=1;
        reject([&]{DiscRig::restore(bytes);});
    }
    {
        // A late failure must leave the caller's prior accepted state unchanged.
        auto fast=d;
        fast.vx=1e4;
        auto u=t;
        u.gravity=0;
        u.force=1e8;
        u.limit=.25;
        DiscRig a(fast,u);
        u.torque=1e8;
        a.configure(u);
        auto bytes=a.checkpoint();
        reject([&]{a.advance(1);});
        check(a.checkpoint()==bytes);
        reject([&]{DiscRig(d,{.grip=.2,.slide=.3});});
        reject([&]{DiscRig({.radius=.25},t);});
    }
    {
        // Ground and stop arrival on the same tick boundary. The floor
        // impulse is friction-limited, then the wall arrests the centre.
        DiscRig a({.radius=.25,.y=.5,.vx=8,.vy=-1},{.gravity=0,.limit=2.25});
        auto q=advance(a,.25);
        check(q.impacts==2 && a.body().vx==0 && a.body().vy==0);
        near(q.friction,-q.support*t.slide);
        near(a.body().omega,-2*t.slide/.25);
        near(a.body().x,2);
    }
    // Event-time integration against a finer time partition. Include
    // both directions, spin, free fall, braking at the stops and release.
    std::mt19937 rng(317);
    auto x=[&](){return double(rng())/rng.max()*2-1;};
    for(int i=0;i<1000;++i) {
        auto b=d;
        b.y+=std::abs(x())*.5;
        b.x=x()*.8;
        b.vx=x()*4;
        b.vy=x()*2;
        b.omega=x()*30;
        auto u=t;
        u.limit=1;
        u.force=x()*330;
        u.torque=x()*30;
        DiscRig coarse(b,u),fine(b,u);
        advance(coarse,.7);
        for(int k=0;k<70;++k) advance(fine,.01);
        auto p=coarse.body(),v=fine.body();
        near(p.x,v.x,1e-8);
        near(p.vx,v.vx,1e-8);
        near(p.angle,v.angle,1e-8);
        near(p.omega,v.omega,1e-8);
    }
}
