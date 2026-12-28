#include "cylinder_contact.hpp"
#include <numbers>

namespace spatial::mechanics {
namespace {
// Viewed along the crossing X axis, the two pegs occupy independent
// Y and Z slabs. Clip each circular section to the other peg's length.
// Non-overlap of their remaining X intervals suffices for separation.
struct Section {
    double arm,radius,clearance,cut,peak;
    double height(double a) const {return std::max(0.,clearance-arm*std::cos(a));}
    double width(double a) const {
        double y=height(a);
        return std::sqrt(std::max(0.,radius*radius-y*y));
    }
    double right(double a) const {return arm*std::sin(a)+width(a);}
    // Find the rising branch of the opposite left edge -right(-b).
    // Above cut, the peg no longer reaches the opposite slab.
    double required(double a) const {
        if(std::abs(a)>=cut) return 0;
        double x=right(a),lo=-peak,hi=cut;
        for(int i=0;i<32;++i) {
            double m=(lo+hi)*.5;
            if(-right(-m)<x) lo=m; else hi=m;
        }
        return hi-a;
    }
    // Upper bound on right(a) over a linear interval, at its endpoints.
    // The clipped half-width is concave on [-cut,cut]. Its tangent lies
    // above the graph. Bound sin by its chord plus the curvature error.
    std::array<double,2> upper(double a,double b) const {
        double m=.5*(a+b),w=width(m);
        double d=w>0?-arm*std::sin(m)*height(m)/w:0;
        double h=.5*(b-a),base=w+arm*h*h*.5;
        return {arm*std::sin(a)+base-d*h,arm*std::sin(b)+base+d*h};
    }
    bool clear(double a,double b,double c,double d,unsigned depth=0) const {
        // a..b and c..d are increasing angles of adjacent pegs.
        if(b<=-cut || a>=cut || c>=cut) return true;
        if(a< -cut) {c+=(d-c)*((-cut-a)/(b-a));a=-cut;}
        if(c>=cut) return true;
        if(c< -peak || d<=c) return false;
        if(d>cut) {b=a+(b-a)*((cut-c)/(d-c));d=cut;}
        // Here a < c, so limiting d also limits b.
        auto f=upper(a,b),g=upper(-d,-c);
        if(f[0]+g[1]<-1e-9 && f[1]+g[0]<-1e-9) return true;
        if(depth>=7) return false;
        return clear(a,(a+b)*.5,c,(c+d)*.5,depth+1) &&
               clear((a+b)*.5,b,(c+d)*.5,d,depth+1);
    }
};
}

struct CylinderRig::PhaseProfile {
    // A periodic one-sided minimum separation. Reflection supplies the
    // reverse flank. Each straight segment reduces loaded motion to one
    // linear velocity relation in the rotating carrier frame.
    static constexpr int count=96;
    struct Segment {double start,slope; int witness;};
    std::array<Segment,count> segments;
    Section shape;
    double pitch,step,maximum;
    int ring;

    bool build() {
        step=pitch/count;
        auto &f=shape;
        if(!(f.clearance>f.radius && f.clearance<f.arm && f.cut<1.5*pitch &&
             f.cut<std::numbers::pi/2 && f.arm<1)) return false;
        auto sample=[&](double a,int &slot) {
            double gap=0;
            // a lies within one pitch. A peg further than these four
            // slots cannot reach the crossing at any output phase.
            for(int i=-2;i<=1;++i) {
                double current=f.required(a+i*pitch);
                if(current>gap) {gap=current;slot=i;}
            }
            return gap;
        };
        for(int i=0;i<count;++i) {
            int slot=0;
            segments[i].start=sample(i*step,slot);
            if(!(segments[i].start>0)) return false;
            sample((i+.5)*step,segments[i].witness);
        }
        // Raise the entire envelope until every interpolation interval
        // has a clearance proof. Refuse excessive artificial backlash loss.
        for(double margin=5e-6;margin<=8e-5;margin*=2) {
            bool ok=true;
            maximum=0;
            for(int i=0;i<count && ok;++i) {
                auto &s=segments[i];
                double first=s.start+margin,last=segments[(i+1)%count].start+margin;
                maximum=std::max(maximum,first);
                s.slope=(last-first)/step;
                if(std::abs(s.slope)>.5 || maximum>=.49*pitch) return false;
                for(int k=-2;k<=1;++k) {
                    double a=i*step+k*pitch,b=a+step;
                    if(!f.clear(a,b,a+first,b+last)) {ok=false;break;}
                }
            }
            if(ok) {
                for(auto &s:segments) s.start+=margin;
                return true;
            }
        }
        return false;
    }
};

size_t CylinderRig::phaseBytes() const {return profile?sizeof(PhaseProfile):0;}

bool CylinderRig::sharePhase(const CylinderRig &source) {
    if(!retained() || !source.profile || crossing.count!=source.crossing.count) return false;
    // qualify() already proves axes and clearance of non-ring parts for
    // each machine. Require exact local support and all cyclic offsets.
    // Mass, sails, angular state and attached loads stay with each owner.
    for(int j=0;j<2;++j) {
        const auto &a=mounts[j],&b=source.mounts[j];
        if(a.origin!=b.origin) return false;
        for(int k=1;k<=crossing.count;++k) {
            auto &p=a.parts[a.parts.size()-k],&q=b.parts[b.parts.size()-k];
            if(p.centre!=q.centre || p.radius!=q.radius || p.length!=q.length) return false;
        }
    }
    profile=source.profile;
    return true;
}

bool CylinderRig::preparePhase() {
    if(profile) return true;
    if(!retained()) return false;
    auto &a=mounts[0],&b=mounts[1];
    auto &p=a.parts.back(),&r=b.parts.back();
    double y=a.origin.y-(b.origin.y-r.centre.z)-r.length*.5;
    double z=a.origin.z+p.centre.z-b.origin.z-p.length*.5;
    double arm=std::hypot(p.centre.x,p.centre.y);
    if(p.radius!=r.radius || std::abs(y-z)>1e-12 ||
       std::abs(arm-std::hypot(r.centre.x,r.centre.y))>1e-12 ||
       !(y>p.radius && y<arm)) return false;
    auto trial=std::make_shared<PhaseProfile>();
    trial->ring=crossing.count;
    trial->pitch=1/crossing.slotsPerRadian;
    trial->shape={arm,p.radius,y,std::acos((y-p.radius)/arm),std::acos(y/(arm+p.radius))};
    if(!trial->build()) return false;
    profile=std::move(trial);
    return true;
}

// Drift along a segment or across empty clearance to the first boundary.
// Contact is unilateral. If the reaction would pull, the shafts move
// independently again. No state is published until the whole tick succeeds.
bool CylinderRig::phaseStep(RotaryState &s,Encounter &q,double &left,RotaryDrive u,bool shortFlight) const {
    auto &p=*profile;
    constexpr int N=PhaseProfile::count;
    constexpr double eps=2e-10;
    auto a=s.angle.x-p.pitch*crossing.inputZero;
    auto b=p.pitch*crossing.outputZero-relativeOutput(s.angle);
    if(std::abs(a)>1e5 || std::abs(b)>1e5) return false;
    double delta=b-a-p.pitch*std::floor((b-a)/p.pitch);
    // At an exact knot take the segment in the direction of travel.
    struct Limit {double gap,rate;int index;};
    auto limit=[&](int sign,double x,double d,double direction) {
        double t=sign*x/p.step;
        double cell=std::floor(t);
        if(direction*sign<0 && (t-cell)*p.step<eps) cell-=1;
        else if(direction*sign>0 && (cell+1-t)*p.step<eps) cell+=1;
        int i=int(cell)%N;
        if(i<0) i+=N;
        auto &r=p.segments[i];
        return Limit{(sign==1?d:p.pitch-d)-r.start-r.slope*((t-cell)*p.step),1+r.slope,i};
    };
    double direction=s.speed.x?s.speed.x:u.torque.x;
    auto plus=limit(1,a,delta,direction),minus=limit(-1,a,delta,direction);
    if(plus.gap< -eps || minus.gap< -eps) return false;
    int sign=plus.gap<=eps?1:minus.gap<=eps?-1:0;
    auto side=sign==1?plus:minus;
    Vec mass=inertia;
    if(!mass.y) mass.y=1;
    Vec row{-sign*side.rate,carrier?-double(sign):0.,-double(sign)};
    Vec freeRow=row;
    if(u.lockInput) freeRow.x=0;
    if(u.lockCarrier) freeRow.y=0;
    RotorLimit constraint{freeRow,0};
    double h=left;
    bool clipped=false;
    for(int pass=0;pass<14;++pass) {
        Vec m=mass+Vec{u.drag,u.drag+u.carrierDrag,u.drag}*h;
        auto solution=solveRotors(m,{mass.x*s.speed.x+h*u.torque.x,
                                    mass.y*s.speed.y+h*u.torque.y,
                                    mass.z*s.speed.z+h*u.torque.z},
                                  {&constraint,size_t(sign!=0)},h*(u.load+u.brake));
        auto v=solution.speed;
        double impulse=solution.impulse[0];
        // M1v comparison. Limit backward Euler drift in free travel while
        // keeping the same external force samples and bound-segment rule.
        if(shortFlight && !impulse && h>1./240) {
            h=1./240;
            continue;
        }
        double da=v.x*h,dd=-h*(v.x+relativeOutput(v));
        if(std::abs(da)>2*p.pitch || std::abs(dd)>2*p.pitch) return false;
        double fraction=1;
        double t=a/p.step;
        double next=(da>0?std::floor(t+eps/p.step)+1:std::ceil(t-eps/p.step)-1)*p.step;
        if(impulse>0 && da*direction<0 && std::abs(a-std::round(t)*p.step)<eps)
            return false;
        if(impulse>0) {
            // A bound pair uses only this segment's tangent. Stop at its
            // end before changing contact slope or releasing compression.
            if(std::abs(da)>std::abs(next-a)+eps) fraction=(next-a)/da;
        } else if(std::min(delta,delta+dd)<=p.maximum ||
                  std::max(delta,delta+dd)>=p.pitch-p.maximum) {
            // Free flight can span any number of knots. Each clearance
            // is affine between knots, so its first zero is explicit.
            double start=0;
            auto x=plus,y=minus;
            for(int knot=0;;++knot) {
                if(knot>2*N+1) return false;
                double end=da?std::min(1.,(next-a)/da):1.;
                if(end<=start) return false;
                auto f=limit(1,a+end*da,delta+end*dd,0);
                auto g=limit(-1,a+end*da,delta+end*dd,0);
                auto check=[&](double before,double after) {
                    if(after< -eps)
                        fraction=std::min(fraction,start+(end-start)*std::max(0.,before)/(before-after));
                };
                check(x.gap,f.gap);
                check(y.gap,g.gap);
                if(fraction<1 || end==1) break;
                start=end;x=f;y=g;
                next+=std::copysign(p.step,da);
            }
        }
        if(fraction<1) {
            // Backward Euler's velocity depends on the selected interval.
            // Re-evaluate after clipping and reject a non-progressing solve.
            h*=fraction;
            if(h<1e-13) return false;
            clipped=true;
            continue;
        }
        if(impulse>0) {
            auto &f=p.shape;
            int offset=p.segments[side.index].witness;
            double cycle=std::floor(sign*a/p.pitch);
            double angle=sign*a-p.pitch*cycle;
            if(side.index==N-1 && angle<eps) {--cycle;angle+=p.pitch;}
            if(side.index==0 && angle>p.pitch-eps) {++cycle;angle-=p.pitch;}
            double alpha=angle+offset*p.pitch,beta=alpha+(sign==1?delta:p.pitch-delta);
            // Reconstruct the physical contact for diagnostics. Its
            // angular reaction uses the slope of the accepted segment.
            double wy=f.width(alpha),wz=f.width(beta);
            if(wy<1e-7 || wz<1e-7) return false;
            double dy=f.height(alpha),dz=f.height(beta);
            Vec normal{double(sign),-dy/wy,-dz/wz};
            normal=normal*(1/std::sqrt(dot(normal,normal)));
            double scale=f.arm*(std::cos(beta)*std::abs(normal.x)-std::sin(beta)*normal.z);
            if(scale<1e-7) return false;
            auto slot=[&](int i) {
                int j=i%p.ring;
                if(j<0) j+=p.ring;
                return mounts[0].parts.size()-p.ring+j;
            };
            int i=sign*(offset-int(cycle));
            int j=sign*int(std::floor(sign*(b-a)/p.pitch))-i;
            q.reaction=q.reaction+row*impulse;
            q.contactWork=q.contactWork+Vec{row.x*v.x,row.y*v.y,row.z*v.z}*impulse;
            s.contactLoss+=std::max(0.,-dot(row,v)*impulse);
            if(impulse/scale>q.peakImpulse) {
                q.peakImpulse=impulse/scale;
                q.owners={0,1};
                q.parts={slot(i),slot(j)};
                q.normal=normal;
                q.point={mounts[0].origin.x+sign*(f.arm*std::sin(alpha)+wy),
                         mounts[0].origin.y-f.arm*std::cos(alpha)-dy,
                         mounts[1].origin.z+f.arm*std::cos(beta)+dz};
            }
            q.endPushes+=dy>0 || dz>0;
            ++q.pushes;
            ++q.boundSteps;
        } else ++q.flights;
        q.boundaries+=clipped;
        ++q.reused;
        integrate(s,q,h,u,v);
        left-=h;
        return true;
    }
    return false;
}
} // namespace spatial::mechanics
