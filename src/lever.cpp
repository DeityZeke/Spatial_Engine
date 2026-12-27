#include "lever.hpp"

namespace spatial::mechanics {
namespace {
using records::valid;
double square(double x) {return x*x;}
// One angular coordinate. A slot absorbs horizontal pin travel. Thus
// only each pin's vertical velocity contributes load kinetic energy.
struct Dynamics {
    double beam,slides,weight,torque;
    Dynamics(const Lever &b,const LeverLoads &u)
        :beam(b.inertia()),slides(u.left*square(b.left)+u.right*square(b.right)),
         weight(u.gravity*(u.left*b.left-(u.right*b.right+b.mass()*b.centre()))),
         torque(u.torque) {}
    double inertia(double cosine) const {return beam+slides*cosine*cosine;}
    double drive(double cosine) const {return torque+weight*cosine;}

    // Lagrange equation: I*alpha + .5*dI/dangle*omega² = applied moment.
    double acceleration(double angle,double omega) const {
        double c=std::cos(angle);
        return (drive(c)+slides*c*std::sin(angle)*square(omega))/inertia(c);
    }
    LeverState integrate(LeverState s,double h) const {
        double x=s.angle,v=s.omega;
        double a=acceleration(x,v);
        double v2=v+h*.5*a, b=acceleration(x+h*.5*v,v2);
        double v3=v+h*.5*b, c=acceleration(x+h*.5*v2,v3);
        double v4=v+h*c, d=acceleration(x+h*v3,v4);
        s.angle+=h/6*(v+2*(v2+v3)+v4);
        s.omega+=h/6*(a+2*(b+c)+d);
        return s;
    }
};

// Locate the first crossing in a monotone interval. Also split at a
// velocity reversal so an excursion past a stop cannot hide between samples.
double first(double high,auto past) {
    double low=0;
    for(int i=0;i<48;++i) {
        double mid=(low+high)*.5;
        if(past(mid)) high=mid;
        else low=mid;
    }
    return high;
}
void move(LeverState &s,const Dynamics &d,double limit,double dt,LeverStep &q) {
    auto stop=[&] {
        if(std::abs(s.angle)!=limit || s.omega*s.angle<=0) return;
        double p=d.inertia(std::cos(s.angle))*s.omega;
        q.stopImpulse-=p;
        q.stopLoss+=.5*p*s.omega;
        ++q.impacts;
        s.omega=0;
    };
    double rate=std::sqrt((std::abs(d.torque)+std::abs(d.weight))/d.inertia(std::cos(limit)));
    for(double left=dt;left>0;) {
        valid(++q.intervals<=8192);
        stop();
        if(!s.omega) {
            double load=d.drive(std::cos(s.angle));
            if(!load || (std::abs(s.angle)==limit && s.angle*load>=0)) {
                q.stopImpulse-=load*left;
                break;
            }
        }
        double h=std::min(left,.008/std::max(2.,rate+std::abs(s.omega)));
        auto at=[&](double t){return d.integrate(s,t);};
        auto end=at(h);
        bool turn=s.omega*end.omega<0;
        if(turn) {
            h=first(h,[&](double t){return s.omega*at(t).omega<=0;});
            end=at(h);
            end.omega=0;
        }
        if(std::abs(end.angle)>=limit && end.angle!=s.angle) {
            double wall=std::copysign(limit,end.angle);
            h=first(h,[&](double t){return (at(t).angle-wall)*wall>=0;});
            end=at(h);
            end.angle=wall;
        }
        // A terminal approach can land a few ulps short after the
        // substeps are summed. Assign that strike to this deadline.
        if(h==left && end.angle*end.omega>0 && end.angle!=s.angle &&
           limit-std::abs(end.angle)<=8*std::numeric_limits<double>::epsilon()*limit)
            end.angle=std::copysign(limit,end.angle);
        // A reversal can be closer than one ulp of the time remaining.
        // It still changes the state. The interval cap guards progress.
        valid(h>0 && std::abs(end.omega)<=1e5);
        s=end;
        left-=h;
    }
    // An impact exactly at the deadline belongs to this interval.
    stop();
}
}

double Lever::mass() const {return (left+right)*height*depth*density;}
double Lever::inertia() const {
    return mass()*((square(left+right)+square(height))/12+square(centre()));
}

LeverRig::LeverRig(Lever b,LeverLoads u,LeverState s):bar(b),applied(u),current(s) {validate();}
double LeverRig::inertia() const {return Dynamics(bar,applied).inertia(std::cos(current.angle));}
double LeverRig::kinetic() const {return .5*inertia()*square(current.omega);}
double LeverRig::potential() const {return -Dynamics(bar,applied).weight*std::sin(current.angle);}
double LeverRig::momentum() const {return inertia()*current.omega;}
double LeverRig::drive() const {return Dynamics(bar,applied).drive(std::cos(current.angle));}
bool LeverRig::held() const {
    if(current.omega) return false;
    double load=drive();
    return !load || (std::abs(current.angle)==bar.limit && current.angle*load>=0);
}
void LeverRig::validate() const {
    for(double x:{bar.left,bar.right,bar.height,bar.depth}) valid(x>=.001 && x<=100);
    valid(bar.limit>=.01 && bar.limit<=1.4 && bar.density>0 && bar.density<=1e6 && bar.inertia()>1e-12);
    for(double x:{applied.left,applied.right}) valid(x>=0 && x<=1e6);
    valid(std::abs(applied.torque)<=1e7 && applied.gravity>=0 && applied.gravity<=1e4);
    valid(std::abs(current.angle)<=bar.limit && std::abs(current.omega)<=1e5 &&
          current.time>=0 && current.time+1./60>current.time);
    valid(!asleep || held());
}
double LeverRig::configure(LeverLoads u) {
    if(applied==u) return 0;
    LeverRig next(bar,u,current);
    double change=(next.kinetic()-kinetic())+(next.potential()-potential());
    *this=next;
    return change;
}
void LeverRig::restUntil(double until) {
    valid(asleep && until>=current.time && until+1./60>until);
    current.time=until;
}
LeverStep LeverRig::advance(double dt) {
    valid(dt>=1e-9 && dt<=1 && current.time+dt>current.time);
    LeverStep q;
    if(asleep) {
        q.retained=true;
        q.stopImpulse=-drive()*dt;
        q.leftSupport=applied.left*applied.gravity;
        q.rightSupport=applied.right*applied.gravity;
        q.pivot.y=bar.mass()*applied.gravity+q.leftSupport+q.rightSupport;
        restUntil(current.time+dt);
        return q;
    }
    auto next=*this;
    move(next.current,Dynamics(bar,applied),bar.limit,dt,q);
    next.asleep=next.held();
    auto &s=next.current;
    s.time+=dt;
    next.validate();
    q.work=applied.torque*(s.angle-current.angle);
    q.residual=kinetic()-next.kinetic()+potential()-next.potential()+q.work-q.stopLoss;

    // Recover mean signed reactions from momentum change, including
    // impacts. The travel stops apply pure couples to the beam.
    double dy=(s.omega*std::cos(s.angle)-current.omega*std::cos(current.angle))/dt;
    double dx=(current.omega*std::sin(current.angle)-s.omega*std::sin(s.angle))/dt;
    q.leftSupport=applied.left*(applied.gravity-bar.left*dy);
    q.rightSupport=applied.right*(applied.gravity+bar.right*dy);
    q.pivot={bar.mass()*bar.centre()*dx,
             bar.mass()*(applied.gravity+bar.centre()*dy)+q.leftSupport+q.rightSupport,0};
    *this=next;
    return q;
}

save::Bytes LeverRig::checkpoint() const {
    records::Writer w;
    w.put(0x3152564c); // LVR1
    w.put(asleep);
    for(double x:{bar.left,bar.right,bar.height,bar.depth,bar.density,bar.limit,
                  applied.left,applied.right,applied.torque,applied.gravity,
                  current.angle,current.omega,current.time}) w.real(x);
    w.put(records::checksum(w.data));
    return std::move(w.data);
}
LeverRig LeverRig::restore(records::View data) {
    valid(data.size()>=4 && records::checksum(data.first(data.size()-4))==records::Reader{data.last(4)}.get());
    records::Reader r{data.first(data.size()-4)};
    valid(r.get()==0x3152564c);
    auto retained=r.get();
    Lever b{r.real(),r.real(),r.real(),r.real(),r.real(),r.real()};
    LeverLoads u{r.real(),r.real(),r.real(),r.real()};
    LeverState s{r.real(),r.real(),r.real()};
    valid(retained<=1 && r.rest.empty());
    LeverRig result(b,u,s);
    result.asleep=retained;
    result.validate();
    return result;
}
} // namespace spatial::mechanics
