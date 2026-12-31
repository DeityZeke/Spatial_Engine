#pragma once
#include "pendulum.hpp"
#include "rigid_body.hpp"

namespace frame_trial {
using namespace spatial;
using namespace spatial::mechanics;
constexpr double g=9.81;
constexpr Vec z{0,0,1},up{0,1,0};

// A rigid span pinned at one end and suspended from a brittle vertical
// tie. Static loads only. The surviving pin carries either sign of reaction.
struct Tie {
    double width,thickness,strength;
    bool broken{};
    double load{};
    void apply(const Body3 &deck,double station,double endForce) {
        records::valid(deck.shape==Solid::box && station>0 && station<=deck.size.x &&
                       endForce>=0 && width>0 && thickness>0 && strength>0);
        double demand=deck.size.x*(deck.mass()*g*.5+endForce)/station;
        records::valid(std::isfinite(demand));
        broken|=demand>strength*width*thickness;
        load=broken?0:demand;
    }
};
struct Impact {
    Vec point;
    double seconds,angle,omega,impulse,loss;
};
// One revolute degree of freedom from rest to first inelastic floor
// strike. A vertical dead load at twice the centre arm adds torque only.
inline Impact release(const Body3 &box,Vec pin,Vec centre,double angle,double floor,
                      double pull=0,double dt=1./240) {
    box.validate();
    records::valid(box.shape==Solid::box && centre.z==0 && pull>=0 && dt>0 && dt<=.01);
    double inertia=box.principal().z+box.mass()*dot(centre,centre);
    double moment=(box.mass()*g+2*pull)*length(centre);
    double arm=inertia*g/moment;
    Vec initial=Rigid::rotation(z,angle).direction(centre);
    double start=std::atan2(initial.x,-initial.y);
    Pendulum joint({arm,inertia/(arm*arm)},start);
    auto orientation=[&](const Pendulum &q) {return angle+(q.radians()-start);};
    auto low=[&](const Pendulum &q) {
        Rigid frame=Rigid::rotation(z,orientation(q),pin);
        Vec p{0,1e20,0};
        for(double x:{-.5,.5})for(double y:{-.5,.5}) {
            auto r=centre+Vec{x*box.size.x,y*box.size.y,0};
            if(r==Vec{})continue; // stationary edge at a floor pivot
            auto point=frame.point(r);
            if(point.y<p.y)p=point;
        }
        return p;
    };
    records::valid(low(joint).y>floor);
    while(joint.seconds()<5) {
        auto next=joint;
        next.advance(dt);
        if(low(next).y>floor) {joint=next;continue;}
        double lo=0,hi=dt;
        for(int n=0;n<36;++n) {
            double mid=(lo+hi)*.5;
            auto trial=joint;
            trial.advance(mid);
            if(low(trial).y>floor)lo=mid;else hi=mid;
        }
        joint.advance(hi);
        Vec p=low(joint);
        double lever=p.x-pin.x;
        records::valid(lever*joint.omega()<0);
        double impulse=-joint.omega()*inertia/lever;
        return {p,joint.seconds(),orientation(joint),joint.omega(),impulse,.5*inertia*joint.omega()*joint.omega()};
    }
    throw std::invalid_argument("No pinned strike within five seconds");
}

// Stage the connection failure and the resulting complete swing together.
inline std::optional<Impact> loadSpan(Tie &tie,const Body3 &deck,Vec pin,double station,
                                     double endForce,double floor) {
    deck.validate();
    records::valid(!tie.broken && deck.pose.origin==pin+Vec{deck.size.x*.5,0,0} &&
                   deck.pose.y==up && deck.pose.z==z && deck.velocity==Vec{} &&
                   deck.spinMomentum==Vec{} && deck.pose.origin.y-deck.size.y*.5>floor);
    auto next=tie;
    next.apply(deck,station,endForce);
    std::optional<Impact> strike;
    if(next.broken)strike=release(deck,pin,deck.pose.origin-pin,0,floor,endForce);
    tie=next;
    return strike;
}

// Isolated vertex strike against a stationary plane. Certify descending
// vertices throughout flight via an upper bound on the angular velocity.
struct Strike {Vec point;double time,speed,impulse,loss;};
inline Strike drop(Body3 &body,double floor,double bounce,double step) {
    body.validate();
    auto b=body;
    auto I=b.principal();
    double spin=length(b.spinMomentum)/std::min({I.x,I.y,I.z});
    records::valid(b.shape==Solid::box && bounce>=0 && bounce<=1 &&
                   step>=1e-5 && step<=.01 && b.velocity.y<-.5*length(b.size)*spin);
    auto witness=[](const Body3 &a) {
        auto sign=[](Vec v){return v.y>0?-.5:.5;};
        auto &r=a.pose;
        return r.point({sign(r.x)*a.size.x,sign(r.y)*a.size.y,sign(r.z)*a.size.z});
    };
    records::valid(witness(b).y>floor);
    while(b.time-body.time<2) {
        auto next=b;
        next.fly(step,up*(-g));
        if(witness(next).y>floor) {b=next;continue;}
        double lo=0,hi=step;
        while(hi-lo>1e-9) {
            auto trial=b;
            double mid=.5*(hi+lo);
            trial.fly(mid,up*(-g));
            if(witness(trial).y>floor)lo=mid;else hi=mid;
        }
        if(lo>=1e-9)b.fly(lo,up*(-g));
        auto &r=b.pose;
        records::valid(std::min({std::abs(r.x.y),std::abs(r.y.y),std::abs(r.z.y)})>1e-5);
        Vec point=witness(b),arm=point-r.origin;
        double vn=b.velocityAt(arm).y;
        auto probe=b;
        probe.impulse(up,arm);
        double j=-(1+bounce)*vn/(probe.velocityAt(arm).y-vn);
        records::valid(vn<0 && j>0);
        double energy=b.kinetic();
        b.impulse(up*j,arm);
        body=b;
        return {point,b.time,vn,j,energy-b.kinetic()};
    }
    throw std::invalid_argument("No descending strike within two seconds");
}
}
