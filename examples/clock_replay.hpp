#pragma once
#include "mechanics.hpp"
#include "pendulum.hpp"

namespace clock_trial {
using namespace spatial;
using namespace spatial::mechanics;
constexpr double pi=std::numbers::pi,g=9.81;
struct Design {
    unsigned teeth;
    double bob,length,drag,radius,diskKg,crutch,weight,drum,travel;
    double pitch() const {return 2*pi/teeth;}
    double inertia() const {return .5*diskKg*radius*radius+weight*drum*drum;}
    double torque() const {return weight*g*drum;}
    double flight() const {return std::sqrt(inertia()*pitch()/torque());}
    Suspension arm() const {return {length,bob,0,g,drag};}
    // Locking rays sit an odd number of half-pitches apart. One pin
    // withdraws on the crossing, the other receives the advancing tooth.
    double pin(bool right) const {return right?(teeth/4+.5)*pitch():0;}
    static Design caseClock() {return {30,2,.9934,.055,.06,.3,.15,2,.004,1.15};}
    static Design tower() {return {20,8,2.2349,.354,.135,1.3,.30,9,.009,2.45};}
};

class Escapement {
    Design d;
    Rigid frame;
    Pendulum bob;
    unsigned caught{};
    bool released{};
    Motion wheel;
    double collision{},lock{};
    void catchTooth() {
        // Inelastic normal impulse at the crutch, then the stationary
        // lock takes the remaining wheel momentum. Both losses stay visible.
        double sign=caught%2?1:-1;
        double Ip=d.arm().inertia(),Iw=d.inertia(),r=d.radius;
        double lever=d.crutch*std::cos(bob.radians());
        double closing=r*wheel.omega-lever*sign*bob.omega();
        records::valid(sign*bob.omega()>0 && lever>0 && closing>0);
        double impulse=closing/(r*r/Iw+lever*lever/Ip);
        bob.impulse(sign*lever*impulse);
        double final=wheel.omega-r*impulse/Iw;
        collision+=.5*impulse*closing;
        lock+=.5*Iw*final*final;
        ++caught;
        released=false;
        wheel={};
    }
    void run(double dt) {
        while(dt>1e-12) {
            if(released) {
                double left=d.flight()-wheel.time;
                double elapsed=std::min(dt,left);
                bob.advance(elapsed);
                wheel=evolve(wheel,d.inertia(),{d.torque()},dt>=left?d.flight():wheel.time+elapsed);
                if(dt>=left)catchTooth();
                dt-=elapsed;
                continue;
            }
            auto next=bob;
            next.advance(dt);
            double sign=caught%2?1:-1;
            auto displacement=[&](const Pendulum &p){return sign*d.crutch*std::sin(p.radians());};
            if(displacement(bob)>=0 || displacement(next)<0 || exhausted()) {
                bob=next;
                return;
            }
            double lo=0,hi=dt;
            for(int i=0;i<32;++i) {
                double mid=.5*(lo+hi);
                auto seek=bob;
                seek.advance(mid);
                if(displacement(seek)<0)lo=mid;else hi=mid;
            }
            bob.advance(hi);
            dt-=hi;
            // Validate the locked tooth and the vacant path to the other pin.
            double gap=std::remainder(d.pin(!(caught%2))-phase(),d.pitch());
            records::valid(std::abs(std::remainder(d.pin(caught%2)-phase(),d.pitch()))<1e-9 &&
                           std::abs(std::abs(gap)-d.pitch()*.5)<1e-9);
            released=true;
        }
    }
public:
    explicit Escapement(Design setup,Rigid placement,double release=.08):
        d(setup),frame(placement),bob(d.arm(),release) {
        frame.validate();
        records::valid(length(frame.y-Vec{0,1,0})<1e-12);
        records::valid(d.teeth>=8 && d.teeth<=120 && d.radius>0 && d.diskKg>0 && d.crutch>0 &&
                       d.weight>0 && d.drum>0 && d.travel>0 && release>=0 && release<=.25 &&
                       d.flight()>.01 && d.flight()<.2);
    }
    void advance(double dt) {
        records::valid(dt>0 && dt<=.01);
        auto trial=*this;
        trial.run(dt);
        records::valid(trial.drop()<=d.travel+1e-12 &&
                       std::abs(trial.balance())<1e-6*(1+trial.drop()*d.weight*g));
        *this=trial;
    }
    const Pendulum &swing() const {return bob;}
    const Rigid &mount() const {return frame;}
    Vec weightPosition() const {return frame.point({3*d.radius,-drop(),.125});}
    Vec bobPosition() const {
        return frame.point({d.length*std::sin(bob.radians()),-d.length*std::cos(bob.radians()),0});
    }
    unsigned beats() const {return caught;}
    bool moving() const {return released;}
    double phase() const {return d.pitch()*.5*caught+wheel.radians;}
    double drop() const {return phase()*d.drum;}
    bool exhausted() const {return (caught+1)*d.pitch()*.5*d.drum>d.travel;}
    double contactLoss() const {return collision;}
    double lockLoss() const {return lock;}
    double balance() const {
        return drop()*d.weight*g-wheel.energy(d.inertia())-bob.externalWork()-collision-lock;
    }
    // Two compound reductions. Each external mesh reverses the sense.
    double minutes() const {return phase()*(-12./72)*(-12./120);}
    double hours() const {return minutes()*(-12./48)*(-12./36);}
};
}
