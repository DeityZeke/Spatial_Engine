#include "gears.hpp"
#include <numbers>
#include <iostream>
using namespace spatial::mechanics;
namespace {
constexpr double pi=std::numbers::pi;
void check(bool x) {if(!x) throw std::runtime_error("gear check failed");}
void near(double x,double expected,double eps=1e-9) {
    if(!(std::abs(x-expected)<eps)) {
        std::cerr<<x<<" expected "<<expected<<'\n';
        throw std::runtime_error("gear discrepancy");
    }
}
template<class F> void rejects(F f) {
    try {f();} catch(const std::invalid_argument &) {return;}
    throw std::runtime_error("invalid gear accepted");
}
GearPair fixture(unsigned a=18,unsigned b=27) {
    spatial::mechanics::Mount s{1,{},1,1,1,.025,7870,{{{2,-.39,.07},{3,.39,.07}}}};
    Gear first{s,4,1,a,.025,0,.04,7870};
    s.id=2;
    s.frame.origin.x=.0125*(a+b);
    return {first,{s,4,1,b,.025,0,.04,7870},.09};
}
// Independent geometric check. Rotate the actual polygon edges over one
// periodic pitch, and reject any proper crossing between tooth profiles.
void clearance(const GearPair &g) {
    auto a=g.shapeA().outline,b=g.shapeB().outline;
    auto place=[](const auto &local,auto &world,double t,double x) {
        double c=std::cos(t),s=std::sin(t);
        for(size_t i=0;i<local.size();++i)
            world[i]={x+c*local[i].x-s*local[i].y,c*local[i].y+s*local[i].x,0};
    };
    double spacing=g.driver().pitchRadius()+g.driven().pitchRadius();
    for(int j=0;j<128;++j) {
        double angle=2*pi*j/(128*g.driver().teeth);
        place(g.shapeA().outline,a,angle,0);
        place(g.shapeB().outline,b,pi-pi/g.driven().teeth+angle*g.speedRatio(),spacing);
        for(size_t i=0;i<a.size();++i) {
            auto p=a[i],q=a[(i+1)%a.size()];
            if(std::max(p.x,q.x)<spacing-g.driven().tip()) continue;
            for(size_t k=0;k<b.size();++k) {
                auto x=b[k],y=b[(k+1)%b.size()];
                if(std::min(x.x,y.x)>std::max(p.x,q.x)) continue;
                check(cross(q-p,x-p).z*cross(q-p,y-p).z>=0 ||
                      cross(y-x,p-x).z*cross(y-x,q-x).z>=0);
            }
        }
    }
}

void run(unsigned n,unsigned m) {
    auto gears=fixture(n,m);
    clearance(gears);
    double ia=gears.shapeA().rotor.inertia,ib=gears.shapeB().rotor.inertia;
    double k=double(n)/m,i=ia+k*k*ib;
    near(gears.speedRatio(),-k);
    near(gears.inertia(),i);
    gears.set(0,{{6,0,1},{0,0,2}});
    auto p=gears.sample(3.125);
    double alpha=(6-1-2*k)/i;
    near(p.a.omega,alpha*3.125);
    near(p.speedB,-k*p.a.omega);
    near(p.angleB,pi-pi/m-k*p.a.radians);
    near(gears.phaseError(p),0);
    near(p.a.useful,p.a.radians*(1+2*k));
    auto r=gears.read(p);
    near(r.torqueB,-ib*k*alpha-2);
    near(r.torqueA*p.a.omega+r.powerB,0);
    near(r.residual,0);
    near(r.alphaA,alpha);
    gears.set(3.125,{{3*k},{0,0,3}});
    p=gears.sample(5);
    r=gears.read(p);
    near(r.alphaA,0);
    near(r.torqueB,-3);
    near(r.powerB,3*k*p.a.omega);
    gears.set(5,{{-7,.5,1,.1,.2},{0,1,.5,.2,.3}});
    auto snap=gears;
    auto other=GearPair::restore(gears.checkpoint());
    for(double t:{99.,5.1,18.,8.75}) {
        auto q=gears.sample(t);
        near(gears.read(q).residual,0,1e-7);
        check(q==other.sample(t));
    }
    check(gears.sample(18).speedB>0);
    auto before=gears.sample(8.75);
    check(gears.connect(8.75,false));
    check(gears.sample(8.75).speedB==before.speedB);
    near(gears.read(gears.sample(9)).powerB,0);
    check(gears.sample(9).speedB!=snap.sample(9).speedB);
    auto saved=gears.checkpoint();
    check(!gears.connect(9,true,true));
    rejects([&]{gears.set(8,{});});
    rejects([&]{gears.set(9,{{},{1}});});
    check(saved==gears.checkpoint());
    other=GearPair::restore(saved);
    check(other.sample(15)==gears.sample(15));
    saved[80]^=1;
    rejects([&]{gears=GearPair::restore(saved);});
    gears.set(10,{{0,12},{0,12}});
    check(gears.connect(20,true,true));
    near(gears.phaseError(gears.accepted()),0);
    near(gears.read(gears.accepted()).residual,0);
    gears.set(20,{{2},{0,0,10}});
    check(!gears.sample(28).a.omega);
    near(gears.read(gears.sample(28)).torqueB,-2/k);
}
void capture() {
    auto g=fixture();
    g.connect(0,false);
    double ia=g.shapeA().rotor.inertia,ib=g.shapeB().rotor.inertia,k=2./3;
    // A completes one tooth pitch in a second, B remains at rest.
    double speed=4*pi/18;
    g.set(0,{{ia*speed},{}});
    check(g.connect(1,true));
    auto p=g.accepted();
    near(p.a.omega,ia*speed/(ia+ib*k*k));
    near(p.engagementHeat,.5*ia*speed*speed-.5*(ia+ib*k*k)*p.a.omega*p.a.omega);
    check(p.engagementHeat>0);
    near(g.read(p).residual,0);
    auto a=g.driver(),b=g.driven();
    rejects([&]{GearPair(a,b,.02);});
    rejects([&]{GearPair(a,b,.4);});
    auto bad=b;
    bad.module+=.001;
    rejects([&]{GearPair(a,bad,.09);});
    bad=b;
    bad.mount.frame.origin.x+=.001;
    rejects([&]{GearPair(a,bad,.09);});
    bad=b;
    bad.centre=.02;
    rejects([&]{GearPair(a,bad,.09);});
    bad=b;
    bad.mount.frame=spatial::Rigid::rotation({1,0,0},.2,b.mount.frame.origin);
    rejects([&]{GearPair(a,bad,.09);});
}
}
int main() {
    run(18,27);
    run(22,22);
    run(27,18);
    capture();
}
