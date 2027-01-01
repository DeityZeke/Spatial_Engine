#include "traction.hpp"
#include <numbers>

namespace spatial::mechanics {
double Disc::mass() const {return std::numbers::pi*radius*radius*width*density;}
double Disc::inertia() const {return .5*mass()*radius*radius;}
double Disc::kinetic() const {
    return .5*(mass()*(vx*vx+vy*vy)+inertia()*omega*omega);
}

namespace {
using records::valid;
int side(const Disc &b,const Traction &t) {
    return t.limit && std::abs(b.x)==t.limit-b.radius ? (b.x<0?-1:1) : 0;
}
double equivalentForce(const Disc &b,const Traction &t) {
    // Preserve exact equilibrium for an input constructed as F*r.
    return t.torque==t.force*b.radius?t.force:t.torque/b.radius;
}
bool balanced(const Disc &b,const Traction &t) {
    if(b.vx || b.vy || b.omega || b.y!=b.radius) return false;
    double f=-equivalentForce(b,t);
    return std::abs(f)<=t.grip*b.mass()*t.gravity &&
           (t.force+f==0 || side(b,t)*(t.force+f)>0);
}
// Plastic normal collision. At a simultaneous corner resolve the floor
// first, then the smooth wall. No angular impulse from the normals.
void impact(Disc &b,const Traction &t,TractionStep &q) {
    double m=b.mass();
    if(b.y==b.radius && b.vy<0) {
        double normal=-m*b.vy;
        q.support+=normal;
        q.impactLoss+=.5*m*b.vy*b.vy;
        b.vy=0;
        ++q.impacts;
        // The tread inverse effective mass is 1/m + r²/I = 3/m.
        double u=b.slip(),j=-u*m/3;
        bool stick=std::abs(j)<=t.grip*normal;
        if(!stick) j=-std::copysign(t.slide*normal,u);
        b.omega+=j*b.radius/b.inertia();
        b.vx=stick?-b.radius*b.omega:b.vx+j/m;
        q.friction+=j;
        q.slidingLoss-=.5*j*(u+b.slip());
    }
    if(side(b,t)*b.vx>0) {
        q.wall-=m*b.vx;
        q.impactLoss+=.5*m*b.vx*b.vx;
        b.vx=0;
        ++q.impacts;
    }
}

// First approaching root of gap = v*h + a*h²/2. Use the conjugate
// when a fast inward approach would subtract two nearly equal speeds.
double arrival(double gap,double v,double a) {
    constexpr double never=std::numeric_limits<double>::infinity();
    if(v<=0 && a<=0) return never;
    double d=v*v+2*a*gap;
    if(d<=0) return never;
    return v>0?2*gap/(v+std::sqrt(d)):(std::sqrt(d)-v)/a;
}

void integrate(Disc &b,const Traction &t,double left,TractionStep &q) {
    double m=b.mass(),r=b.radius,k=equivalentForce(b,t);
    impact(b,t,q);
    while(left>0) {
        valid(++q.intervals<=64);
        int stop=b.vx==0?side(b,t):0;
        bool on=b.y==r && b.vy==0;
        double normal=on?m*t.gravity:0;
        double u=b.slip(),f=0;
        bool roll=false;
        if(on) {
            // For free rolling solve ax+r*alpha = 0. If that pushes
            // against a stop, impose ax=0 there before testing grip.
            double required=-(t.force+2*k)/3;
            if(t.force==k || stop*(t.force-k)>0) required=-k;
            roll=u==0 && std::abs(required)<=t.grip*normal;
            f=roll?required:std::copysign(t.slide*normal,u?-u:required);
        }
        double wall=stop*(t.force+f)>0?-(t.force+f):0;
        double ax=(t.force+f+wall)/m;
        double ay=on?0:-t.gravity;
        double alpha=(t.torque+r*f)/b.inertia();
        if(roll) {
            ax=wall?0:(t.force-k)/(1.5*m);
            alpha=-ax/r;
        }
        double slipRate=ax+r*alpha;
        double catchUp=on && u*slipRate<0?-u/slipRate:left+1;
        double land=arrival(b.y-r,-b.vy,-ay);
        double edge=t.limit-r;
        double right=t.limit?arrival(edge-b.x,b.vx,ax):left+1;
        double west=t.limit?arrival(edge+b.x,-b.vx,-ax):left+1;
        double h=std::min({left,catchUp,land,right,west});
        valid(h>0);
        double dx=(b.vx+.5*ax*h)*h,da=(b.omega+.5*alpha*h)*h;
        b.x+=dx;
        b.y+=(b.vy+.5*ay*h)*h;
        b.angle+=da;
        b.vx+=ax*h;
        b.vy+=ay*h;
        b.omega+=alpha*h;
        if(roll || h==catchUp) {
            if(wall) b.omega=0;
            else b.vx=-r*b.omega;
        }
        if(h==land) b.y=r;
        if(h==right) b.x=edge;
        if(h==west) b.x=-edge;
        q.support+=normal*h;
        q.friction+=f*h;
        q.wall+=wall*h;
        q.work+=t.force*dx+t.torque*da;
        if(on && !roll) q.slidingLoss-=f*(u+.5*slipRate*h)*h;
        impact(b,t,q);
        left-=h;
    }
}
}

DiscRig::DiscRig(Disc d,Traction t):disc(d),track(t) {validate();}
void DiscRig::validate() const {
    auto &b=disc;
    auto &t=track;
    valid(b.radius>=1e-4 && b.radius<=100 && b.width>=1e-4 && b.width<=100 &&
          b.density>0 && b.density<=1e6 && b.inertia()>1e-15);
    valid(t.gravity>=0 && t.gravity<=1e4 && t.grip>=t.slide && t.grip<=10 && t.slide>=0 &&
          std::abs(t.force)<=1e8 && std::abs(t.torque)<=1e8);
    valid(std::abs(b.x)<=1e9 && b.y>=b.radius && b.y<=1e9 && std::abs(b.angle)<=1e12 &&
          std::abs(b.vx)<=1e8 && std::abs(b.vy)<=1e8 && std::abs(b.omega)<=1e8);
    valid(t.limit==0 || (t.limit>b.radius && t.limit<=1e9 && std::abs(b.x)<=t.limit-b.radius));
    valid(time>=0 && time+1./60>time && (!asleep || balanced(b,t)));
}
void DiscRig::configure(Traction t) {
    if(t==track) return;
    auto next=*this;
    next.track=t;
    next.asleep=false;
    next.validate();
    *this=next;
}
void DiscRig::restUntil(double until) {
    valid(asleep && until>=time && until+1./60>until);
    time=until;
}
TractionStep DiscRig::advance(double dt) {
    valid(dt>=1e-9 && dt<=1 && time+dt>time);
    TractionStep q;
    if(asleep) {
        q.retained=true;
        q.support=disc.mass()*track.gravity;
        q.friction=-equivalentForce(disc,track);
        q.wall=-(track.force+q.friction);
        time+=dt;
        return q;
    }
    auto next=*this;
    integrate(next.disc,track,dt,q);
    next.asleep=balanced(next.disc,track);
    next.time+=dt;
    next.validate();
    q.support/=dt;
    q.friction/=dt;
    q.wall/=dt;
    q.residual=disc.kinetic()-next.disc.kinetic()+q.work+
        disc.mass()*track.gravity*(disc.y-next.disc.y)-q.impactLoss-q.slidingLoss;
    *this=next;
    return q;
}

save::Bytes DiscRig::checkpoint() const {
    records::Writer w;
    w.put(0x31435344); // DSC1
    w.real(time);
    w.put(asleep);
    auto &b=disc;
    auto &t=track;
    for(double x:{b.radius,b.width,b.density,b.x,b.y,b.angle,b.vx,b.vy,b.omega,
                  t.gravity,t.grip,t.slide,t.force,t.torque,t.limit}) w.real(x);
    w.put(records::checksum(w.data));
    return std::move(w.data);
}
DiscRig DiscRig::restore(records::View data) {
    valid(data.size()>=4 && records::checksum(data.first(data.size()-4))==records::Reader{data.last(4)}.get());
    records::Reader r{data.first(data.size()-4)};
    valid(r.get()==0x31435344);
    double elapsed=r.real();
    auto retained=r.get();
    Disc d{r.real(),r.real(),r.real(),r.real(),r.real(),r.real(),r.real(),r.real(),r.real()};
    Traction t{r.real(),r.real(),r.real(),r.real(),r.real(),r.real()};
    valid(retained<=1 && r.rest.empty());
    DiscRig result(d,t);
    result.time=elapsed;
    result.asleep=retained;
    result.validate();
    return result;
}
} // namespace spatial::mechanics
