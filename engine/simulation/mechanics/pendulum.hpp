#pragma once
#include "records.hpp"
#include <numbers>
#include <utility>

namespace spatial::mechanics {
// One vertical plane. A uniform slender rod carries a point bob at
// distance length from a fixed pivot. Angles are measured from down.
struct Suspension {
    double length=1,bobKg=1,rodKg=0,gravity=9.81,viscous=0;
    double inertia() const {return (bobKg+rodKg/3)*length*length;}
    double moment() const {return (bobKg+rodKg/2)*gravity*length;}
};
class Pendulum {
    Suspension arm;
    struct State {
        double angle{},speed{},heat{};
        State shifted(State d,double h) const {
            return {angle+h*d.angle,speed+h*d.speed,heat+h*d.heat};
        }
    } s;
    double release{},time{},input{};
    double potential(double a) const {
        double v=std::sin(.5*a);
        return 2*arm.moment()*v*v;
    }
    State derivative(State p) const {
        double drag=arm.viscous*p.speed;
        return {p.speed,(-arm.moment()*std::sin(p.angle)-drag)/arm.inertia(),drag*p.speed};
    }
    void integrate(double h) {
        // RK4 on both the motion and the integral of bearing power.
        auto a=derivative(s);
        auto b=derivative(s.shifted(a,h/2));
        auto c=derivative(s.shifted(b,h/2));
        auto d=derivative(s.shifted(c,h));
        s=s.shifted(a,h/6).shifted(b,h/3).shifted(c,h/3).shifted(d,h/6);
    }
    void validate() const {
        records::valid(time>=0 && std::isfinite(time+s.heat+std::abs(input)) && s.heat>=0 &&
                       std::isfinite(s.angle) && std::abs(s.speed)<=50 &&
                       std::abs(residual())<1e-5*(1+potential(release)+std::abs(input)+s.heat));
    }
public:
    Pendulum(Suspension setup,double fromRest):arm(setup),s{fromRest},release(fromRest) {
        records::valid(arm.length>=.1 && arm.length<=10 && arm.bobKg>=.001 && arm.bobKg<=10000 &&
                       arm.rodKg>=0 && arm.rodKg<=10000 &&
                       arm.gravity>0 && arm.gravity<=30 && arm.viscous>=0 &&
                       arm.viscous<=10*arm.inertia() && std::abs(release)<=std::numbers::pi);
        validate();
    }
    double radians() const {return s.angle;}
    double omega() const {return s.speed;}
    double seconds() const {return time;}
    double bearingHeat() const {return s.heat;}
    double externalWork() const {return input;}
    double energy() const {return potential(s.angle)+.5*arm.inertia()*s.speed*s.speed;}
    double residual() const {return potential(release)+input-energy()-s.heat;}

    void impulse(double angularMomentum) {
        auto next=*this;
        next.s.speed+=angularMomentum/arm.inertia();
        next.input+=next.energy()-energy();
        next.validate();
        *this=next;
    }
    void advance(double dt) {
        records::valid(dt>0 && dt<=1 && time+dt>time);
        auto next=*this;
        // Limit phase advance as well as physical interval for short arms.
        double rate=std::max({240.,50*std::sqrt(arm.moment()/arm.inertia()),50*std::abs(s.speed)});
        int n=int(std::ceil(rate*dt));
        for(int i=0;i<n;++i) next.integrate(dt/n);
        next.time+=dt;
        next.validate();
        *this=next;
    }
    save::Bytes checkpoint() const {
        records::Writer w;
        w.put(0x31444e50); // PND1
        for(double x:{arm.length,arm.bobKg,arm.rodKg,arm.gravity,arm.viscous,
                      release,time,input,s.angle,s.speed,s.heat}) w.real(x);
        w.put(records::checksum(w.data));
        return std::move(w.data);
    }
    static Pendulum restore(records::View bytes) {
        records::valid(bytes.size()==96 && records::checksum(bytes.first(92))==records::Reader{bytes.last(4)}.get());
        records::Reader r{bytes};
        records::valid(r.get()==0x31444e50);
        Suspension setup{r.real(),r.real(),r.real(),r.real(),r.real()};
        Pendulum p(setup,r.real());
        p.time=r.real();
        p.input=r.real();
        p.s={r.real(),r.real(),r.real()};
        p.validate();
        return p;
    }
};
} // namespace spatial::mechanics
