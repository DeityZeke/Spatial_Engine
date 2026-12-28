#include "rigid_body.hpp"
#include <numbers>

namespace spatial::mechanics {
namespace {
using records::valid;
constexpr double pi=std::numbers::pi;
Vec divide(Vec x,Vec d) {return {x.x/d.x,x.y/d.y,x.z/d.z};}
Vec inverse(const Body3 &b,Vec angular) {
    return b.pose.direction(divide(b.pose.localDirection(angular),b.principal()));
}
void law(ContactLaw c,Vec n) {
    valid(c.bounce>=0 && c.bounce<=1 && c.grip>=c.slide && c.slide>=0 && c.grip<=10 &&
          std::abs(dot(n,n)-1)<1e-12);
}
void inputs(const Body3 &b,double dt,Vec g,Wrench w={}) {
    b.validate();
    valid(dt>=1e-9 && dt<=1 && b.time+dt>b.time &&
          std::isfinite(length(g)+length(w.force)+length(w.moment)));
}
void kick(Body3 &b,Vec impulse,Vec r) {
    b.velocity=b.velocity+impulse*(1/b.mass());
    b.spinMomentum=b.spinMomentum+cross(r,impulse);
}
Vec unit(Vec v) {return v*(1/length(v));}
void turn(Rigid &p,Vec vector,double angle) {
    auto r=Rigid::rotation(vector,angle);
    // Renormalise the two independent basis columns.
    auto x=p.direction(r.x),y=p.direction(r.y);
    p.x=unit(x);
    p.z=unit(cross(p.x,y));
    p.y=cross(p.z,p.x);
}
void rotate(Body3 &b,double dt,Vec torque) {
    if(b.spinMomentum==Vec{} && torque==Vec{}) return;
    const auto inertia=b.principal();
    double rate=(length(b.spinMomentum)+dt*length(torque))/std::min({inertia.x,inertia.y,inertia.z});
    valid(rate*dt<=128);
    int n=std::max(1,int(std::ceil(rate*dt/.08)));
    if(b.shape==Solid::ball && torque==Vec{}) n=1;
    double h=dt/n;
    for(int i=0;i<n;++i) {
        // Split applied torque around torque-free rigid motion. Solve Euler's
        // equation at the midpoint in local coordinates. Cayley rotation
        // carries its momentum back into the same world vector.
        auto half=b.spinMomentum+torque*(h*.5);
        auto q=b.pose.localDirection(half),mid=q;
        if(b.shape!=Solid::ball) {
            for(int j=0;j<24;++j) {
                auto next=q+cross(mid,divide(mid,inertia))*(h*.5);
                if(length(next-mid)<=1e-14*(1+length(q))) {mid=next;break;}
                valid(j<23);
                mid=next;
            }
        }
        auto w=divide(mid,inertia);
        double angle=length(w)*h;
        if(angle) turn(b.pose,w,b.shape==Solid::ball?angle:2*std::atan(angle*.5));
        b.spinMomentum=b.spinMomentum+torque*h;
    }
}
void flight(Body3 &b,double dt,Vec accel,Vec torque={}) {
    if(!dt) return;
    b.pose.origin=b.pose.origin+(b.velocity+accel*(dt*.5))*dt;
    b.velocity=b.velocity+accel*dt;
    rotate(b,dt,torque);
}
double effective(const Body3 &b,Vec r,Vec axis) {
    Vec lever=cross(r,axis);
    return 1/b.mass()+dot(lever,inverse(b,lever));
}
Vec clipped(Vec wanted,double factor,double limit) {
    auto norm=length(wanted);
    return norm>factor?wanted*(limit/norm):wanted;
}
// Only spherical witnesses have uncoupled normal and isotropic tangent
// effective mass. General point contacts here have no friction.
void hit(Body3 &a,Body3 *b,Vec p,Vec n,ContactLaw c,BodyContact &out) {
    auto r=p-a.pose.origin,s=b?p-b->pose.origin:Vec{};
    auto relative=a.velocityAt(r)-(b?b->velocityAt(s):Vec{});
    double approach=-dot(relative,n);
    if(approach<=0) return;
    double k=effective(a,r,n)+(b?effective(*b,s,n):0);
    double j=(1+c.bounce)*approach/k;
    Vec lateral{};
    if(c.grip && a.shape==Solid::ball) {
        auto slip=relative+n*approach;
        double inv=3.5*(1/a.mass()+(b?1/b->mass():0));
        lateral=clipped(slip*(-1/inv),c.grip*j,c.slide*j);
    }
    auto impulse=n*j+lateral;
    auto before=a.kinetic()+(b?b->kinetic():0);
    kick(a,impulse,r);
    if(b) kick(*b,impulse*(-1),s);
    auto loss=before-a.kinetic()-(b?b->kinetic():0);
    valid(loss>=-1e-11*(1+before));
    out.lossJ+=std::max(0.,loss);
    out.hits++;
    out.normalImpulse+=j;
    out.tangentImpulse=out.tangentImpulse+lateral;
}
// Persistent plane support. For a flat footprint the centre of pressure
// offsets friction's tipping moment. Reject if that point leaves the face.
void support(Body3 &b,double duration,Vec accel,Vec torque,Vec n,double height,
             ContactLaw c,BodyContact &out) {
    out.supported=true;
    const bool ball=b.shape==Solid::ball;
    Vec arm=n*(-height);
    double load=-dot(accel,n)*b.mass();
    out.normalImpulse+=load*duration;
    auto tangential=accel-n*dot(accel,n);
    double inv=(ball?3.5:1)/b.mass();
    auto drive=tangential+cross(inverse(b,torque),arm);
    double left=duration;
    for(int i=0;left>0;++i) {
        valid(i<1024);
        auto slip=b.velocityAt(arm);
        slip=slip-n*dot(slip,n);
        double speed=length(slip);
        // Keep changes in sliding direction local. Split an aligned skid
        // exactly at zero slip before applying the static constraint.
        double h=std::min(left,1./240);
        Vec f{};
        if(speed<=1e-11) {
            f=clipped(drive*(-1/inv),c.grip*load,c.slide*load);
            // Keep a qualified stationary reaction for the entire interval.
            if(b.velocity==Vec{} && b.spinMomentum==Vec{} && torque==Vec{} &&
               tangential+f*(1/b.mass())==Vec{} && (!ball || f==Vec{}))
                h=left;
        }
        else {
            f=slip*(-c.slide*load/speed);
            auto change=drive+f*inv;
            double slowing=-dot(change,slip)/speed;
            if(slowing>0 && slowing*h>speed && length(cross(change,slip))<=1e-11*speed)
                h=speed/slowing;
            else if(dot(slip+(change*(.5*h)),f)>0) {
                // Bound impulse in a direction-changing near-stop interval.
                f=clipped((slip+drive*h)*(-1/(inv*h)),c.slide*load,c.slide*load);
            }
        }
        if(!ball && load>0) {
            auto offset=b.pose.localDirection(f*(-height/load));
            if(b.shape==Solid::box)
                valid(std::abs(offset.x)<=b.size.x*.5 && std::abs(offset.z)<=b.size.z*.5);
            else valid(length(offset)<=b.size.x);
        }
        double loss=-h*dot(f,slip+(drive+f*inv)*(.5*h));
        valid(loss>=-1e-9);
        out.lossJ+=std::max(0.,loss);
        out.tangentImpulse=out.tangentImpulse+f*h;
        flight(b,h,tangential+f*(1/b.mass()),torque+(ball?cross(arm,f):Vec{}));
        left-=h;
    }
}
double touchTime(const Body3 &a,const Body3 &b,double dt) {
    auto d=a.pose.origin-b.pose.origin,u=a.velocity-b.velocity;
    double distance=length(d),r=a.size.x+b.size.x;
    valid(distance>0 && distance>=r-1e-10);
    double closing=-dot(d,u),gap=std::max(0.,(distance-r)*(distance+r));
    double disc=closing*closing-gap*dot(u,u);
    // A grazing pair has no normal impulse. Suppress only roundoff at a
    // contact already resolved, so the event loop can make progress.
    if(closing<=0 || disc<=0 || (!gap && closing<1e-12*r)) return dt+1;
    return gap/(closing+std::sqrt(disc));
}
}
double Body3::mass() const {
    if(shape==Solid::box) return size.x*size.y*size.z*density;
    return pi*size.x*size.x*(shape==Solid::ball?4.*size.x/3:size.y)*density;
}
Vec Body3::principal() const {
    double m=mass(),x=size.x*size.x,y=size.y*size.y,z=size.z*size.z;
    if(shape==Solid::box) return Vec{y+z,x+z,x+y}*(m/12);
    if(shape==Solid::cylinder) return Vec{3*x+y,6*x,3*x+y}*(m/12);
    return Vec{1,1,1}*(.4*m*x);
}
void Body3::validate() const {
    pose.validate();
    valid(id && material && size.x>0 && density>0 && mass()>0 &&
          ((shape==Solid::ball && !size.y && !size.z) ||
           (shape==Solid::box && size.y>0 && size.z>0) ||
           (shape==Solid::cylinder && size.y>0 && !size.z)));
    auto d=principal();
    valid(d.x>0 && d.y>0 && d.z>0 && time>=0 &&
          std::isfinite(length(d)+kinetic()+time+length(omega())));
}
Vec Body3::omega() const {return inverse(*this,spinMomentum);}
double Body3::kinetic() const {
    return .5*(mass()*dot(velocity,velocity)+dot(spinMomentum,omega()));
}
void Body3::impulse(Vec j,Vec arm) {
    validate();
    auto next=*this;
    kick(next,j,arm);
    next.validate();
    *this=next;
}
void Body3::fly(double dt,Vec gravity,Wrench w) {
    inputs(*this,dt,gravity,w);
    auto next=*this;
    flight(next,dt,gravity+w.force*(1/mass()),w.moment);
    next.time+=dt;
    next.validate();
    *this=next;
}
BodyContact Body3::onPlane(double dt,Vec gravity,Vec n,double offset,ContactLaw c,Wrench w) {
    inputs(*this,dt,gravity,w);
    law(c,n);
    bool ball=shape==Solid::ball;
    valid(std::isfinite(offset) && (ball || (length(cross(pose.y,n))<1e-12 &&
          spinMomentum==Vec{} && w.moment==Vec{})));
    auto next=*this;
    BodyContact out;
    double h=ball?size.x:.5*size.y;
    Vec accel=gravity+w.force*(1/mass());
    double a=dot(accel,n),left=dt;
    while(left>0) {
        double gap=dot(next.pose.origin,n)-offset-h;
        valid(gap>=-1e-9 && out.hits<=256);
        double v=dot(next.velocity,n);
        if(std::abs(v)<=1e-6 && gap<=1e-12 && a<0) {
            // Collapse tiny rebounds to persistent support.
            next.pose.origin=next.pose.origin-n*gap;
            next.velocity=next.velocity-n*v;
            out.captureJ+=.5*mass()*v*v;
            support(next,left,accel,w.moment,n,h,c,out);
            break;
        }
        // First descending root of the exact plane clearance polynomial.
        gap=std::max(gap,0.);
        double disc=v*v-2*a*gap;
        if(disc<=0 || (v>=0 && a>=0)) {
            flight(next,left,accel,w.moment);
            break;
        }
        double t=v<0?2*gap/(std::sqrt(disc)-v):(v+std::sqrt(disc))/(-a);
        flight(next,std::min(t,left),accel,w.moment);
        if(t>left) break;
        next.pose.origin=next.pose.origin+n*(offset+h-dot(next.pose.origin,n));
        auto count=out.hits;
        hit(next,nullptr,next.pose.origin-n*h,n,c,out);
        valid(out.hits>count);
        // The flat-face model applies its normal impulse at the centre.
        if(!ball) next.spinMomentum={};
        left-=t;
    }
    valid(dot(next.pose.origin,n)>=offset+h-1e-9);
    next.time+=dt;
    next.validate();
    *this=next;
    return out;
}
BodyContact collideBalls(Body3 &a,Body3 &b,double dt,Vec gravity,ContactLaw c) {
    inputs(a,dt,gravity);
    inputs(b,dt,gravity);
    law(c,{1,0,0});
    valid(a.id!=b.id && a.time==b.time && a.shape==Solid::ball && b.shape==Solid::ball);
    BodyContact out;
    auto x=a,y=b;
    double t=touchTime(x,y,dt);
    if(t<=dt) {
        flight(x,t,gravity);
        flight(y,t,gravity);
        Vec n=unit(x.pose.origin-y.pose.origin);
        hit(x,&y,x.pose.origin-n*x.size.x,n,c,out);
    }
    double remaining=t<=dt?dt-t:dt;
    flight(x,remaining,gravity);
    flight(y,remaining,gravity);
    x.time+=dt;
    y.time+=dt;
    x.validate();
    y.validate();
    valid(length(x.pose.origin-y.pose.origin)>=a.size.x+b.size.x-1e-9);
    a=x;
    b=y;
    return out;
}
BodyContact strike(Body3 &a,Body3 &b,Vec point,Vec n,double rebound) {
    a.validate();
    b.validate();
    law({rebound},n);
    valid(a.id!=b.id && a.time==b.time && std::isfinite(length(point)));
    auto x=a,y=b;
    BodyContact out;
    hit(x,&y,point,n,{rebound},out);
    x.validate();
    y.validate();
    a=x;
    b=y;
    return out;
}
BallSweep sweepBalls(std::span<Body3> bodies,double dt,Vec gravity,ContactLaw c,SweepAxis axis) {
    valid(!bodies.empty());
    law(c,{1,0,0});
    std::vector<Body3> staged(bodies.begin(),bodies.end());
    struct Hull {Vec low,high;size_t index;};
    std::vector<Hull> hulls(staged.size());
    std::vector<DomainId> ids;
    ids.reserve(staged.size());
    for(auto &b:staged) {
        inputs(b,dt,gravity);
        valid(b.shape==Solid::ball && b.time==staged.front().time);
        ids.push_back(b.id);
    }
    std::sort(ids.begin(),ids.end());
    valid(std::adjacent_find(ids.begin(),ids.end())==ids.end());
    std::vector<bool> touched(staged.size());
    std::vector<std::pair<size_t,size_t>> events;
    BallSweep result;
    double left=dt;
    while(left>0) {
        valid(++result.passes<=256);
        // In the common falling frame all centre paths are straight.
        for(size_t i=0;i<staged.size();++i) {
            const auto &b=staged[i];
            auto p=b.pose.origin,q=p+b.velocity*left;
            double r=b.size.x+1e-10;
            hulls[i]={{std::min(p.x,q.x)-r,std::min(p.y,q.y)-r,std::min(p.z,q.z)-r},
                      {std::max(p.x,q.x)+r,std::max(p.y,q.y)+r,std::max(p.z,q.z)+r},i};
        }
        if(axis==SweepAxis::adaptive) {
            // Minimize average projected swept width relative to the
            // population span. Only permute temporary broad-phase data.
            double best=0;
            int chosen=0;
            for(int j=0;j<3;++j) {
                double lo=hulls[0].low[j],hi=hulls[0].high[j],sum=0;
                for(auto &h:hulls) {
                    lo=std::min(lo,h.low[j]);
                    hi=std::max(hi,h.high[j]);
                    sum+=h.high[j]-h.low[j];
                }
                if(sum>0 && hi-lo>best*sum) {chosen=j;best=(hi-lo)/sum;}
            }
            if(chosen) for(auto &h:hulls) {
                std::swap(h.low.x,chosen==1?h.low.y:h.low.z);
                std::swap(h.high.x,chosen==1?h.high.y:h.high.z);
            }
        }
        std::sort(hulls.begin(),hulls.end(),[](const Hull &a,const Hull &b) {
            return a.low.x<b.low.x || (a.low.x==b.low.x && a.index<b.index);
        });
        double when=left;
        events.clear();
        for(size_t i=0;i<hulls.size();++i) {
            auto &a=hulls[i];
            for(size_t j=i+1;j<hulls.size() && hulls[j].low.x<=a.high.x;++j) {
                auto &b=hulls[j];
                ++result.axisCandidates;
                if(a.high.y<b.low.y || a.high.z<b.low.z || b.high.y<a.low.y || b.high.z<a.low.z)
                    continue;
                ++result.sweptPairs;
                double t=touchTime(staged[a.index],staged[b.index],left);
                if(t>left || t>when+1e-12) continue;
                if(t<when-1e-12) events.clear();
                when=std::min(when,t);
                // Keep the same point witness across sort axes and input orders.
                if(staged[a.index].id<staged[b.index].id) events.emplace_back(a.index,b.index);
                else events.emplace_back(b.index,a.index);
            }
        }
        for(auto &b:staged) flight(b,when,gravity);
        left-=when;
        std::fill(touched.begin(),touched.end(),false);
        for(auto [a,b]:events) {
            valid(!touched[a] && !touched[b]);
            touched[a]=touched[b]=true;
            auto &x=staged[a],&y=staged[b];
            auto n=unit(x.pose.origin-y.pose.origin);
            BodyContact q;
            hit(x,&y,x.pose.origin-n*x.size.x,n,c,q);
            valid(q.hits==1);
            result.lossJ+=q.lossJ;
            ++result.hits;
        }
    }
    for(auto &b:staged) {b.time+=dt;b.validate();}
    std::copy(staged.begin(),staged.end(),bodies.begin());
    return result;
}
save::Bytes Body3::checkpoint() const {
    validate();
    records::Writer w;
    w.put(0x31444252); // RBD1
    w.wide(id);
    w.put(material);
    w.put(unsigned(shape));
    w.vec(size);
    w.real(density);
    for(Vec v:{pose.origin,pose.x,pose.y,pose.z,velocity,spinMomentum}) w.vec(v);
    w.real(time);
    w.put(records::checksum(w.data));
    return std::move(w.data);
}
Body3 Body3::restore(records::View data) {
    valid(data.size()>=4 && records::checksum(data.first(data.size()-4))==records::Reader{data.last(4)}.get());
    records::Reader r{data.first(data.size()-4)};
    valid(r.get()==0x31444252);
    Body3 body{r.wide(),r.get(),Solid(r.get()),r.vec(),r.real(),
               {r.vec(),r.vec(),r.vec(),r.vec()},r.vec(),r.vec(),r.real()};
    valid(r.rest.empty());
    body.validate();
    return body;
}
} // namespace spatial::mechanics
