#include "rigid_body.hpp"
#include "contact_islands.hpp"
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
    if(closing<=1e-11*distance || disc<=0) return dt+1;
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
namespace {
void checkPacket(std::span<const Body3> bodies,double dt,Vec gravity) {
    valid(!bodies.empty());
    std::vector<DomainId> ids;
    ids.reserve(bodies.size());
    for(auto &b:bodies) {
        inputs(b,dt,gravity);
        valid(b.shape==Solid::ball && b.time==bodies.front().time);
        ids.push_back(b.id);
    }
    std::sort(ids.begin(),ids.end());
    valid(std::adjacent_find(ids.begin(),ids.end())==ids.end());
}
void discover(std::span<const Body3> bodies,std::span<const Box> bounds,PairSearch search,
              std::uint64_t &visits,auto visit) {
    visits+=candidatePairs(bounds,search,[&](size_t a,size_t b) {
        if(bodies[a].id>bodies[b].id) std::swap(a,b);
        visit(a,b);
    }).visits;
}
void publish(std::span<Body3> staged,std::span<Body3> bodies,double dt) {
    for(auto &b:staged) {b.time+=dt;b.validate();}
    std::copy(staged.begin(),staged.end(),bodies.begin());
}
}
BallSweep sweepBalls(std::span<Body3> bodies,double dt,Vec gravity,ContactLaw c,SweepAxis axis) {
    law(c,{1,0,0});
    checkPacket(bodies,dt,gravity);
    std::vector<Body3> staged(bodies.begin(),bodies.end());
    std::vector<Box> hulls(staged.size());
    std::vector<std::pair<size_t,size_t>> pairs;
    std::vector<contacts::Row> rows;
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
                      {std::max(p.x,q.x)+r,std::max(p.y,q.y)+r,std::max(p.z,q.z)+r}};
        }
        double when=left+1;
        pairs.clear();
        discover(staged,hulls,axis,result.axisCandidates,[&](size_t a,size_t b) {
            ++result.sweptPairs;
            when=std::min(when,touchTime(staged[a],staged[b],left));
            pairs.emplace_back(a,b);
        });
        for(auto &b:staged) flight(b,std::min(when,left),gravity);
        if(when>left) break;
        left-=when;
        // At the earliest time, include every touching neighbour, even
        // when it had no approaching root of its own. Bounds alone and
        // nearly equal arrival times do not establish contact.
        rows.clear();
        for(auto [a,b]:pairs) {
            auto &x=staged[a],&y=staged[b];
            auto d=x.pose.origin-y.pose.origin;
            if(length(d)>x.size.x+y.size.x+1e-10) continue;
            Vec n=unit(d);
            rows.push_back({a,b,n,dot(x.velocity-y.velocity,n),0});
        }
        auto groups=contacts::partition(staged,rows);
        valid(!groups.empty());
        for(auto group:groups) {
            auto set=contacts::Rows(rows).subspan(group.start,group.end-group.start);
            ++result.islands;
            result.largestIsland=std::max(result.largestIsland,group.count);
            result.contacts+=unsigned(set.size());
            if(set.size()==1) {
                auto &q=set.front();
                auto &x=staged[q.a],&y=staged[q.b];
                BodyContact pair;
                hit(x,&y,x.pose.origin-q.normal*x.size.x,q.normal,c,pair);
                valid(pair.hits==1);
                result.lossJ+=pair.lossJ;
                ++result.hits;
            } else {
                valid(!c.grip);
                auto solution=contacts::resolve(staged,set,c.bounce);
                result.lossJ+=solution.loss;
                result.hits+=solution.hits;
                result.iterations+=solution.iterations;
            }
        }
    }
    publish(staged,bodies,dt);
    return result;
}
SupportStep settle(std::span<Body3> bodies,double dt,Vec gravity,
                          std::span<const BallPlane> planes,BallRest *cache,
                          std::span<const std::vector<BallPlane>> local,std::vector<contacts::Row> &rows,
                          ContactLaw c) {
    checkPacket(bodies,dt,gravity);
    for(auto p:planes) valid(std::abs(dot(p.inward,p.inward)-1)<1e-12 && std::isfinite(p.offset));
    bool stationary=std::all_of(bodies.begin(),bodies.end(),[](auto &b){
        return b.velocity==Vec{} && b.spinMomentum==Vec{};
    });
    if(cache && stationary && gravity==cache->acceleration && dt==cache->duration &&
       std::equal(planes.begin(),planes.end(),cache->planes.begin(),cache->planes.end()) &&
       std::equal(bodies.begin(),bodies.end(),cache->sites.begin(),cache->sites.end(),
                  [](auto &b,auto &s) {
                      return b.id==s.id && b.pose.origin==s.centre &&
                             b.size.x==s.radius && b.density==s.density;
                  })) {
        for(auto &b:bodies) b.time+=dt;
        auto receipt=cache->receipt;
        receipt.reused=true;
        receipt.iterations=0;
        receipt.candidates=0;
        return receipt;
    }
    std::vector<Body3> staged(bodies.begin(),bodies.end());
    std::vector<Box> hulls;
    hulls.reserve(staged.size());
    rows.clear();
    std::vector<contacts::Row> possible;
    SupportStep result;
    // Bound motion along each initial separating axis. The projected
    // centre distance is a lower bound on distance throughout the drift.
    auto constrain=[&](size_t i,size_t j,Vec n,double gap,double limit) {
        valid(gap>=-1e-9);
        if(gap>limit) return;
        Vec v=staged[i].velocity-(j==contacts::wall?Vec{}:staged[j].velocity);
        auto &list=(j==contacts::wall || gap<=1e-10)?rows:possible;
        // Within the touching tolerance use one consistent rest target.
        // Demanding closure of a roundoff gap in a loaded, sticking loop
        // can overconstrain the rolling velocities.
        if(c.grip && gap<=1e-10) gap=0;
        list.push_back({i,j,n,dot(v,n),-std::max(0.,gap)/dt});
    };
    for(size_t i=0;i<staged.size();++i) {
        auto &b=staged[i];
        b.velocity=b.velocity+gravity*dt;
        auto p=b.pose.origin;
        auto extent=Vec{1,1,1}*(b.size.x*1.5+1e-10);
        hulls.push_back({p-extent,p+extent});
        if(local.empty()) for(auto plane:planes)
            constrain(i,contacts::wall,plane.inward,dot(p,plane.inward)-b.size.x-plane.offset,.5*b.size.x);
        else for(auto plane:local[i])
            constrain(i,contacts::wall,plane.inward,-plane.offset-b.size.x,.5*b.size.x);
    }
    discover(staged,hulls,SweepAxis::adaptive,result.candidates,[&](size_t i,size_t j){
        auto &a=staged[i],&b=staged[j];
        auto delta=a.pose.origin-b.pose.origin;
        double r=a.size.x+b.size.x,d=length(delta);
        valid(d>0);
        if(d<=1.5*r) constrain(i,j,delta*(1/d),d-r,.5*r);
    });
    for(unsigned pass=0;;++pass) {
        valid(pass<64);
        for(auto group:contacts::partition(staged,rows)) {
            auto set=contacts::Rows(rows).subspan(group.start,group.end-group.start);
            auto solution=c.grip?contacts::resolveGrip(staged,set,bodies,c):contacts::resolve(staged,set,0);
            if(c.grip) {
                result.frictionJ+=solution.loss;
                result.sliding+=solution.sliding;
                result.maxSlip=std::max(result.maxSlip,solution.maxSlip);
            }
            result.iterations+=solution.iterations;
            result.contacts+=solution.hits;
            ++result.islands;
            result.largestIsland=std::max(result.largestIsland,group.count);
        }
        // A glancing pass may be safe even when its initial tangent
        // plane would forbid the motion. Introduce a speculative row
        // only if the corrected trajectories really would penetrate.
        size_t count=rows.size();
        std::erase_if(possible,[&](const contacts::Row &row) {
            auto &a=staged[row.a],&b=staged[row.b];
            Vec u=a.velocity-b.velocity,d=a.pose.origin-b.pose.origin;
            if(dot(d,u)>=0) return false;
            double closest=std::min(dt,-dot(d,u)/dot(u,u));
            if(length(d+u*closest)>=a.size.x+b.size.x-1e-11) return false;
            rows.push_back(row);
            return true;
        });
        if(rows.size()==count) break;
        for(auto &q:rows) {q.impulse=0;q.tangent={};}
        for(size_t i=0;i<staged.size();++i) {
            staged[i].velocity=bodies[i].velocity+gravity*dt;
            staged[i].spinMomentum=bodies[i].spinMomentum;
        }
        result.frictionJ=result.maxSlip=0;
        result.sliding=0;
        result.contacts=result.islands=result.largestIsland=0;
    }
    for(auto &q:rows) {
        bool fixed=q.b==contacts::wall;
        if(fixed) result.wallImpulse=result.wallImpulse+q.normal*q.impulse;
        if(fixed && c.grip) result.wallImpulse=result.wallImpulse+q.tangent;
        // The drift uses final velocity. Split endpoint contact work
        // from the kinetic defect of the implicit velocity step.
        auto v1=staged[q.a].velocity-(fixed?Vec{}:staged[q.b].velocity);
        result.lossJ-=q.impulse*dot(q.normal,v1);
    }
    result.lossJ+=result.frictionJ;
    for(size_t i=0;i<staged.size();++i) {
        auto &b=staged[i];
        valid(length(b.velocity)*dt<=.5*b.size.x);
        if(length(b.velocity)<1e-10 && length(gravity)*dt>1e-9) {
            if(local.empty()) b.velocity={};
            else {
                // Preserve free drift even below solver tolerance. Only
                // remove roundoff along axes actually receiving impulses.
                Vec free=bodies[i].velocity+gravity*dt;
                if(b.velocity.x!=free.x) b.velocity.x=0;
                if(b.velocity.y!=free.y) b.velocity.y=0;
                if(b.velocity.z!=free.z) b.velocity.z=0;
                if(c.grip && length(b.omega())*b.size.x<1e-10) {
                    auto spin=bodies[i].spinMomentum;
                    if(b.spinMomentum.x!=spin.x) b.spinMomentum.x=0;
                    if(b.spinMomentum.y!=spin.y) b.spinMomentum.y=0;
                    if(b.spinMomentum.z!=spin.z) b.spinMomentum.z=0;
                }
            }
        }
        auto change=b.velocity-bodies[i].velocity;
        result.integrationJ+=.5*b.mass()*dot(change,change);
        if(c.grip) {
            auto angular=b.spinMomentum-bodies[i].spinMomentum;
            result.integrationJ+=.5*dot(angular,angular)/b.principal().x;
        }
        flight(b,dt,{});
        stationary&=b.velocity==Vec{} && b.spinMomentum==Vec{};
    }
    valid(result.lossJ>=-1e-9*(1+length(result.wallImpulse)) &&
          std::isfinite(result.integrationJ+result.lossJ+length(result.wallImpulse)));
    result.lossJ=stationary?0:std::max(0.,result.lossJ);
    BallRest rest;
    if(cache && stationary) {
        for(auto &b:staged) rest.sites.push_back({b.id,b.pose.origin,b.size.x,b.density});
        rest.planes.assign(planes.begin(),planes.end());
        rest.duration=dt;
        rest.acceleration=gravity;
        rest.receipt=result;
    }
    publish(staged,bodies,dt);
    if(cache) *cache=std::move(rest);
    return result;
}
SupportStep settleBalls(std::span<Body3> bodies,double dt,Vec gravity,
                        std::span<const BallPlane> planes,BallRest *cache) {
    std::vector<contacts::Row> rows;
    return settle(bodies,dt,gravity,planes,cache,{},rows,{});
}
SupportStep contacts::settleLocal(Bodies bodies,double dt,Vec gravity,
                                 std::span<const std::vector<BallPlane>> planes,std::vector<Row> &rows,
                                 ContactLaw c) {
    valid(planes.size()==bodies.size());
    return settle(bodies,dt,gravity,{},nullptr,planes,rows,c);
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
