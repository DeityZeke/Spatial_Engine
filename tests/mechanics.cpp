#include "mechanics.hpp"
#include <iostream>
#include <numbers>
using namespace spatial;
using namespace spatial::mechanics;

namespace {
void check(bool ok) {
    if (!ok) throw std::runtime_error("mechanical control failed");
}
void near(double a,double b,double tolerance=1e-10) {
    if (!(std::abs(a-b)<=tolerance)) {
        std::cerr<<a<<" expected "<<b<<'\n';
        throw std::runtime_error("mechanical discrepancy");
    }
}
void reference() {
    for (double dt:{.001,.125,.37,3.,20.}) for (double sign:{-1.,1.}) {
        Motion m;
        auto run=[&](Inputs u,double t) {
            while (m.time<t) {
                m=evolve(m,2,u,std::min(t,m.time+dt));
                near(m.residual(2),0);
            }
        };
        run({4*sign},3);
        near(m.omega,6*sign);
        near(m.radians,9*sign);
        near(m.supplied,36);
        near(m.energy(2),36);
        run({0,2},12);
        check(m.omega==0);
        near(m.brakeHeat,36);
        near(m.radians,27*sign);
        run({sign,2},14);
        check(m.omega==0);
        near(m.brakeHeat,36);
        run({4*sign,2},15);
        near(m.omega,sign);
    }
    auto m=evolve({},2,{4},3);
    check(evolve(m,2,{0,2},9).omega==0);
    near(evolve(m,2,{},2000).energy(2),36);
    auto reverse=evolve(m,2,{-4,1,1},8);
    near(reverse.omega,-3);
    near(reverse.radians,10.5);
    near(reverse.supplied,54);
    near(reverse.returned,24);
    near(reverse.useful,10.5);
    near(reverse.residual(2),0);
    auto loaded=evolve(m,2,{4,1,2,1},8);
    near(loaded.omega,6);
    near(loaded.useful,60);
    near(loaded.bearingHeat,30);
    near(evolve(m,2,{3,0,4},8).omega,3.5);
    auto viscous=evolve(m,2,{0,0,0,0,1},5);
    near(viscous.omega,6/std::numbers::e);
    near(viscous.bearingHeat,36*(1-std::exp(-2.)));
    auto stop=evolve(m,2,{0,2,0,0,1},12);
    check(stop.omega==0);
    near(stop.radians,9+12-4*std::log(4.));
    near(stop.residual(2),0);
    for (double drag:{0.,1e-12,.003,.5,12.,150.}) {
        Inputs u{-5,1,1,.5,drag};
        auto one=evolve(m,2,u,15);
        for (auto split=m;split.time<15;) {
            split=evolve(split,2,u,std::min(15.,split.time+.013));
            near(split.residual(2),0,1e-8);
            if (split.time==15) {
                near(split.omega,one.omega);
                near(split.radians,one.radians);
                near(split.bearingHeat,one.bearingHeat,1e-8);
            }
        }
        near(one.residual(2),0,1e-8);
    }
}
void assembly() {
    Mount mount{30,Rigid::rotation({0,1,0},.2,{1,2,3}),1,20,1,.05,7800,{{{2,-.4,.1},{3,.4,.1}}}};
    Wheel a{4,21,-.1,.1,.25,2700}, b{5,22,.1,.15,.30,7870};
    Assembly body(mount,{});
    double shaft=7800*std::numbers::pi*.05*.05;
    near(body.properties().kg,shaft);
    double i=shaft*.05*.05/2;
    near(body.properties().inertia,i);
    body.refit(0,{a});
    double ring=2700*std::numbers::pi*.06*.1;
    near(body.properties().inertia,i+ring*.065/2);
    double light=body.properties().inertia;
    body.refit(0,{a,b});
    double heavy=body.properties().inertia;
    check(heavy>light && evolve({},heavy,{4},3).omega<evolve({},light,{4},3).omega);
    Motion sameSpeed{0,0,4};
    near(sameSpeed.energy(heavy)/sameSpeed.energy(light),heavy/light);
    auto reject=[&](auto fn) {
        auto old=body.checkpoint();
        try { fn(); } catch(const std::invalid_argument &) {
            check(body.checkpoint()==old);
            return;
        }
        throw std::runtime_error("bad input accepted");
    };
    Wheel thin{6,21,.001,.001,.25,2700}, thin2{7,21,.003,.001,.25,2700};
    body.refit(0,{thin,thin2}); // distinct pieces within one occupancy bit
    thin2.centre=.0011;
    reject([&]{body.refit(1,{thin,thin2});});
    reject([&]{body.refit(1,{a,a});});
    thin.centre=.4;
    reject([&]{body.refit(1,{thin});});
    body.refit(0,{a,b});
    auto resume=[&](double t,Inputs next) {
        auto saved=body.checkpoint();
        auto other=Assembly::restore(saved);
        check(other.checkpoint()==saved);
        check(other.sample(t)==body.sample(t));
        body.set(t,next);
        other.set(t,next);
        check(other.sample(t+3.1)==body.sample(t+3.1));
    };
    resume(.25,{2*heavy});
    auto snapshot=body;
    resume(1.125,{2*heavy});
    resume(3.25,{});
    near(body.accepted().omega,6);
    resume(4,{0,heavy});
    resume(6,{0,heavy});
    resume(9.999,{0,heavy});
    resume(10.25,{-heavy});
    check(body.accepted().omega==0);
    body.refit(10.25,{b});
    resume(11,{heavy*2});
    resume(11.6,{heavy});
    check(body.accepted().omega>0);
    resume(12,{});
    near(snapshot.sample(4).omega,7.5);
    near(body.accepted().residual(body.properties().inertia),0);
    reject([&]{body.set(15,{2,-1});});
    reject([&]{body.set(10,{});});
    reject([&]{body.set(15,{NAN});});
    reject([&]{body.refit(15,{a});});
    auto data=body.checkpoint();
    data[15]^=1;
    reject([&]{body=Assembly::restore(data);});
    data.resize(21);
    reject([&]{body=Assembly::restore(data);});
}
}
int main() {
    reference();
    assembly();
}
