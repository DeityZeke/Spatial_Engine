#include "cylinder_contact.hpp"
#include "cylinder_distance.hpp"
#include "bearing_pair.hpp"
#include <numbers>

namespace spatial::mechanics {
namespace {
void require(bool ok) {
    if(!ok) throw std::invalid_argument("invalid supported cylinder assembly or step");
}
Vec product(Vec a,Vec b) {return {a.x*b.x,a.y*b.y,a.z*b.z};}
Vec basis(size_t i) {return {double(i==0),double(i==1),double(i==2)};}
double energy(Vec velocity,Vec inertia) {return dot(velocity,product(velocity,inertia))*.5;}
size_t slot(size_t i,size_t count) {return i+1==count?2:i;} // resistance on Z
constexpr double tolerance=.00005;
constexpr double skin=2e-6;
}
double OrbitWheel::reflectedInertia() const {
    require(width>0 && orbit>width*.5 && orbit<100 && radius>0 && radius<100 &&
            density>0 && density<1e6);
    double mass=std::numbers::pi*radius*radius*width*density;
    double transverse=mass*(radius*radius*.25+width*width/12);
    // Centre translation plus steering of the disc plus axial spin.
    // .5 m r² (R/r)² = .5 m R² for a solid disc.
    return 1.5*mass*orbit*orbit+transverse;
}
Rigid OrbitWheel::pose(double sweep) const {
    Vec radial{std::cos(sweep),std::sin(sweep),0},down{0,0,1};
    Rigid arm{radial*orbit,cross(down,radial),down,radial};
    return arm.compose(Rigid::rotation({0,0,1},roll(sweep)));
}
double Panel::axialInertia() const {
    auto radius2=[](Vec v){return v.x*v.x+v.y*v.y;};
    double area=length(cross(span,chord));
    require(area>0 && std::abs(dot(span,chord))<area*1e-10 && thickness>0 &&
            density>0 && normalCoefficient>=0 && std::isfinite(normalCoefficient));
    Vec depth=cross(span,chord)*(thickness/area);
    double inertia=area*thickness*density*(radius2(centre)+
        (radius2(span)+radius2(chord)+radius2(depth))/12);
    require(std::isfinite(inertia) && std::isfinite(centre.z));
    return inertia;
}

double RotaryState::residual(Vec inertia) const {
    return supplied-returned-useful-heat-contactLoss-stepLoss-energy(speed,inertia);
}

namespace {
double yawInertia(const Spindle &input,const Spindle &output,const Carrier &carrier) {
    require(length(input.orientation.y+output.orientation.z)<1e-12 &&
            length(cross(input.origin-output.origin,output.orientation.z))<1e-10);
    require(carrier.panels.size()<=4096 && carrier.fixtureInertia>=0);
    // A balanced input has the same transverse inertia at every spin
    // angle. Check the cylinder tensor as well as the rectangular panels.
    double xx=0,yy=0,zz=0,xy=0,xz=0,yz=0;
    for(auto &p:input.parts) {
        double m=std::numbers::pi*p.radius*p.radius*p.length*p.density;
        auto [x,y,z]=p.centre;
        xx+=m*(x*x+p.radius*p.radius*.25);
        yy+=m*(y*y+p.radius*p.radius*.25);
        zz+=m*(z*z+p.length*p.length/12);
        xy+=m*x*y;xz+=m*x*z;yz+=m*y*z;
    }
    double tol=1e-10*(xx+yy);
    require(std::abs(xx-yy)<=tol && std::abs(xy)<=tol && std::abs(xz)<=tol && std::abs(yz)<=tol);
    BearingPair shape({{},carrier.panels,input.panels,carrier.fixtureInertia+xx+zz,xx+yy});
    return shape.carrierInertia();
}
}
CylinderRig::CylinderRig(std::vector<Spindle> s,std::optional<Carrier> moving)
    :mounts(std::move(s)),carrier(std::move(moving)),radius(1) {
    require(mounts.size()==2 || mounts.size()==3);
    for(size_t i=0;i<mounts.size();++i) {
        auto &m=mounts[i];
        m.orientation.validate();
        require(m.orientation.origin==Vec{});
        oriented|=m.orientation.x!=Vec{1,0,0} || m.orientation.y!=Vec{0,1,0} || m.orientation.z!=Vec{0,0,1};
        require(length(m.origin)<1e4 && !m.parts.empty() && m.parts.size()<=64);
        double sum=0;
        for(auto &p:m.parts) {
            require(length(p.centre)<100 && p.length>0 && p.length<100 && p.radius>0 &&
                    p.radius<100 && p.density>0 && p.density<1e6);
            double arm=std::hypot(p.centre.x,p.centre.y);
            double mass=std::numbers::pi*p.radius*p.radius*p.length*p.density;
            sum+=mass*(.5*p.radius*p.radius+arm*arm);
            radius=std::min(radius,p.radius);
            offset=std::max(offset,arm);
            for(auto &other:m.parts) {
                if(&p==&other) break;
                auto v=p.centre-other.centre;
                require(std::abs(v.z)+1e-12>=(p.length+other.length)*.5 ||
                        std::hypot(v.x,v.y)+1e-12>=p.radius+other.radius);
            }
        }
        if(m.wheel) {
            require(i+1==mounts.size());
            sum+=m.wheel->reflectedInertia();
        }
        require(m.panels.size()<=4096);
        panelled|=!m.panels.empty();
        for(auto &p:m.panels) sum+=p.axialInertia();
        require(sum>1e-8 && std::isfinite(sum));
        inertia=inertia+basis(slot(i,mounts.size()))*sum;
    }
    if(carrier) {
        require(mounts.size()==2);
        inertia.y=yawInertia(mounts[0],mounts[1],*carrier);
    }
    discover(state,stats,0,{});
    require(stats.depth<1e-10);
    stats={};
}

// Prove the crossing for *all* relative phases. In bearing coordinates
// the input ring passes the bottom of its circle, the output passes the
// top. Outside those two arcs a fixed separating plane suffices. Inside,
// the two flanks are the signed X separation of the peg centres, offset
// by their radii. Finite cap contacts still require a distance query.
CylinderRig::Crossing CylinderRig::qualify() const {
    if(mounts.size()!=2) return {};
    auto &a=mounts[0],&b=mounts[1];
    if(a.orientation.x!=Vec{1,0,0} || a.orientation.y!=Vec{0,1,0} || a.orientation.z!=Vec{0,0,1} ||
       b.orientation.x!=Vec{1,0,0} || b.orientation.y!=Vec{0,0,1} || b.orientation.z!=Vec{0,-1,0} ||
       a.origin.x!=b.origin.x || a.parts.size()!=b.parts.size()) return {};
    // Coaxial supports precede the two cyclic lists. Never fill in a
    // missing slot or infer motion from the nominal number of teeth.
    auto first=[](const Spindle &m) {
        size_t i=0;
        while(i<m.parts.size() && m.parts[i].centre.x==0 && m.parts[i].centre.y==0) ++i;
        return i;
    };
    size_t start=first(a);
    int count=int(a.parts.size()-start);
    if(first(b)!=start || count<4) return {};
    constexpr double pi=std::numbers::pi;
    double pitch=2*pi/count;
    auto ring=[&](const Spindle &m) {
        auto &p=m.parts[start];
        auto c=p.centre;
        if(std::hypot(c.x,c.y)<1e-5) return false;
        for(int i=1;i<count;++i) {
            auto &r=m.parts[start+i];
            double cs=std::cos(i*pitch),sn=std::sin(i*pitch);
            if(r.radius!=p.radius || r.length!=p.length || r.centre.z!=c.z ||
               std::abs(r.centre.x-(cs*c.x-sn*c.y))>1e-12 ||
               std::abs(r.centre.y-(sn*c.x+cs*c.y))>1e-12) return false;
        }
        return true;
    };
    if(!ring(a) || !ring(b)) return {};
    // advance bounds each centre's arc by 0.1 times the smallest
    // cylinder radius. Check the actual bound again at point of use.
    double reach=.2*radius+skin+1e-10;
    auto arm=[](const Cylinder &p) {return std::hypot(p.centre.x,p.centre.y);};
    auto &p=a.parts[start],&r=b.parts[start];
    double dy=a.origin.y-(b.origin.y-r.centre.z),dz=a.origin.z+p.centre.z-b.origin.z;
    // Require a real crossing with both centre lines inside the lengths.
    if(std::abs(dy-arm(p))>=r.length*.5 || std::abs(dz-arm(r))>=p.length*.5) return {};
    // Nearest slot and one on each side cover 1.5 pitches either way.
    // Leave extra margin for phase reduction and the ring fit tolerance.
    double edge=std::cos(1.5*pitch);
    if(dy-arm(p)*edge<=p.radius+r.length*.5+reach+1e-7 ||
       dz-arm(r)*edge<=r.radius+p.length*.5+reach+1e-7) return {};
    // Coaxial parts are stationary. Bound their support against each
    // opposite circle swept through a full turn along Y or Z.
    for(size_t i=0;i<a.parts.size();++i) for(size_t j=0;j<b.parts.size();++j) {
        if(i>=start && j>=start) continue;
        auto &x=a.parts[i],&y=b.parts[j];
        double gapY=std::abs(a.origin.y-(b.origin.y-y.centre.z))-arm(x)-x.radius-y.length*.5;
        double gapZ=std::abs(a.origin.z+x.centre.z-b.origin.z)-arm(y)-y.radius-x.length*.5;
        if(std::max(gapY,gapZ)<=reach) return {};
    }
    return {1/pitch,(-pi*.5-std::atan2(p.centre.y,p.centre.x))/pitch,
            (pi*.5-std::atan2(r.centre.y,r.centre.x))/pitch,reach,count};
}
bool CylinderRig::setRetained(bool enable) {
    if(!enable) profile.reset();
    requested=enable;
    crossing=enable?qualify():Crossing{};
    return retained();
}

// A passive contact cannot increase kinetic energy. Bound each centre's
// travel from the externally driven energy, then test every reachable pair.
void CylinderRig::discover(RotaryState &s,Encounter &q,double h,RotaryDrive u,double trialArc,bool rim) const {
    Vec mass=inertia;
    if(!mass.y) mass.y=1;
    Vec momentum=product(s.speed,mass)+u.torque*h;
    double twice=momentum.x*momentum.x/mass.x+momentum.y*momentum.y/mass.y+
                 momentum.z*momentum.z/mass.z;
    double travel=h*offset*std::sqrt(twice/std::min({mass.x,mass.y,mass.z}));
    // Discover contacts in the rotating carrier frame. The stationary
    // output turns there by output + yaw because its axis is reversed.
    if(carrier && !u.lockCarrier) travel*=std::sqrt(2.);
    if(trialArc) travel=trialArc*offset;
    auto project=[&](Vec row) {
        if(u.lockInput) row.x=0;
        if(u.lockCarrier) row.y=0;
        return row;
    };
    RotorLimit limits[32];
    Vec points[32],normals[32],physical[32];
    struct Pair { Vec a,b,axisA,axisB; size_t i,j,k,l; bool end; };
    Pair pairs[32];
    unsigned count=0;
    auto constrain=[&](size_t i,size_t j,size_t k,size_t l,Vec x,Vec y,Vec n,Vec point,
                       bool end,bool parallel,double gap) {
        auto &a=mounts[i],&b=mounts[j];
        Vec u=a.orientation.z,v=b.orientation.z;
        require(gap>=-tolerance);
        q.depth=std::max(q.depth,-gap);
        if(gap<=1e-10) ++q.touches;
        if(!h) return;
        // For a surface of revolution the contact's radial offset
        // contributes zero torque about the cylinder's own axis.
        Vec arms=basis(slot(j,mounts.size()))*dot(v,cross(y-b.origin,n))-
                 basis(slot(i,mounts.size()))*dot(u,cross(x-a.origin,n));
        if(carrier) arms.y=arms.z; // transpose of the relative velocity map
        if(dot(project(arms),project(arms))<1e-24) return; // concentric on bearings, no leverage
        require(count<32);
        points[count]=point;
        normals[count]=n;
        pairs[count]={x-a.origin,y-b.origin,u,v,slot(i,mounts.size()),slot(j,mounts.size()),k,l,end};
        if(!parallel) gap-=skin;
        physical[count]=arms;
        limits[count++]={project(arms),-std::max(0.,gap)/h};
    };
    double out=relativeOutput(s.angle);
    double reach=2*travel+skin;
    if(retained() && reach<=crossing.reach && std::abs(s.angle.x)<1e6 && std::abs(out)<1e6) {
        if(h) ++q.reused;
        // Address the live slots directly from phase. Preserve original
        // pair order through the wrap for deterministic contact ties.
        struct Slot {size_t index; Vec centre;};
        auto slots=[&](const Spindle &m,double angle,double zero) {
            int n=crossing.count;
            int nearest=int(std::floor(zero-angle*crossing.slotsPerRadian+.5))%n;
            if(nearest<0) nearest+=n;
            int ids[3]={nearest-1,nearest,nearest+1};
            if(!nearest) {ids[0]=0;ids[1]=1;ids[2]=n-1;}
            if(nearest==n-1) {ids[0]=0;ids[1]=n-2;ids[2]=n-1;}
            double cs=std::cos(angle),sn=std::sin(angle);
            std::array<Slot,3> result;
            for(int i=0;i<3;++i) {
                size_t k=m.parts.size()-n+ids[i];
                auto c=m.parts[k].centre;
                result[i]={k,m.at({cs*c.x-sn*c.y,sn*c.x+cs*c.y,c.z})};
            }
            return result;
        };
        auto &a=mounts[0],&b=mounts[1];
        auto input=slots(a,s.angle.x,crossing.inputZero),output=slots(b,out,crossing.outputZero);
        auto &p=a.parts.back(),&r=b.parts.back();
        q.candidates+=9;
        for(auto [k,x]:input) for(auto [l,y]:output) {
            Vec d=y-x;
            if(std::abs(d.x)>p.radius+r.radius+reach ||
               std::abs(d.y)>p.radius+r.length*.5+reach ||
               std::abs(d.z)>r.radius+p.length*.5+reach) continue;
            if(std::abs(d.z)<=p.length*.5 && std::abs(d.y)<=r.length*.5 && d.x!=0) {
                // Side-to-side: the common normal is the crossing X axis.
                // Re-evaluate the actual arms, allowing release and reversal.
                ++q.flanks;
                Vec n{d.x<0?-1.:1.,0,0};
                constrain(0,1,k,l,x,y,n,x+Vec{0,0,d.z}+n*p.radius,false,false,
                          std::abs(d.x)-p.radius-r.radius);
            } else if((rim || trialArc) && std::abs(d.z)<=p.length*.5 && std::abs(d.x)>r.radius) {
                // The nearest output rim point lies inside the input's
                // axial span. Its XY section gives the exact support plane.
                ++q.rims;
                Vec edge{d.x-std::copysign(r.radius,d.x),d.y-std::copysign(.5*r.length,d.y),0};
                double distance=std::sqrt(dot(edge,edge));
                if(distance>p.radius+reach) continue;
                Vec n=edge*(1/distance);
                constrain(0,1,k,l,x,y,n,x+Vec{0,0,d.z}+n*p.radius,true,false,distance-p.radius);
            } else if((rim || trialArc) && std::abs(d.y)<=r.length*.5 && std::abs(d.x)>p.radius) {
                ++q.rims;
                Vec edge{d.x-std::copysign(p.radius,d.x),0,d.z-std::copysign(.5*p.length,d.z)};
                double distance=std::sqrt(dot(edge,edge));
                if(distance>r.radius+reach) continue;
                Vec n=edge*(1/distance);
                constrain(0,1,k,l,x,y,n,x+(d-edge),true,false,distance-r.radius);
            } else {
                ++q.tests;
                auto plane=detail::approach({x,a.orientation.z,p.radius,p.length*.5},
                                            {y,b.orientation.z,r.radius,r.length*.5},reach);
                if(plane) constrain(0,1,k,l,x,y,plane->normal,plane->point,plane->end,false,plane->gap);
            }
        }
    } else {
        Vec centres[3][64];
        double bounds[3][64];
        for(size_t i=0;i<mounts.size();++i) {
            double angle=carrier && i?relativeOutput(s.angle):s.angle[slot(i,mounts.size())],cs=std::cos(angle),sn=std::sin(angle);
            size_t j=0;
            for(auto &p:mounts[i].parts) {
                auto c=p.centre;
                if(oriented) bounds[i][j]=p.radius+p.length*.5;
                centres[i][j++]=mounts[i].at({cs*c.x-sn*c.y,sn*c.x+cs*c.y,c.z});
            }
        }
        for(size_t i=0;i<mounts.size();++i) for(size_t j=i+1;j<mounts.size();++j) {
            auto &a=mounts[i],&b=mounts[j];
            q.candidates+=a.parts.size()*b.parts.size();
            for(size_t k=0;k<a.parts.size();++k) for(size_t l=0;l<b.parts.size();++l) {
                auto &p=a.parts[k],&r=b.parts[l];
                Vec x=centres[i][k],y=centres[j][l];
                Vec u=a.orientation.z,v=b.orientation.z;
                Vec n,point;
                bool end=false;
                double gap;
                bool parallel=u==v || u==v*(-1);
                if(parallel) {
                    Vec d=y-x;
                    double axial=dot(d,u);
                    if(std::abs(axial)+1e-12>=(p.length+r.length)*.5) continue;
                    ++q.tests;
                    d=d-u*axial;
                    double reach=p.radius+r.radius+2*travel+1e-12;
                    if(dot(d,d)>reach*reach) continue;
                    double distance=std::sqrt(dot(d,d));
                    require(distance>0);
                    gap=distance-(p.radius+r.radius);
                    n=d*(1/distance);
                    point=x+n*p.radius+u*(.5*(std::max(-p.length*.5,axial-r.length*.5)+
                                                std::min(p.length*.5,axial+r.length*.5)));
                } else {
                    double bound=bounds[i][k]+bounds[j][l]+2*travel+skin;
                    if(dot(y-x,y-x)>bound*bound) continue;
                    ++q.tests;
                    // Keep a two-micrometre clearance around nonsmooth features
                    // so that a rim normal remains defined at the next sample.
                    auto plane=detail::approach({x,u,p.radius,p.length*.5},{y,v,r.radius,r.length*.5},
                                                2*travel+skin);
                    if(!plane) continue;
                    n=plane->normal;
                    point=plane->point;
                    end=plane->end;
                    gap=plane->gap;
                }
                constrain(i,j,k,l,x,y,n,point,end,parallel,gap);
            }
        }
    }
    if(!h) return;
    // Backward Euler bearing drag contributes to the diagonal mass.
    double drag=h*u.drag;
    Vec resistance{drag,drag+h*u.carrierDrag,drag};
    RotorSolution solution;
    Vec v{};
    for(int pass=0;pass<6;++pass) {
        solution=solveRotors(mass+resistance,momentum,{limits,count},h*(u.load+u.brake));
        v=solution.speed;
        // The tangent of an eccentric centre drifts off its circular arc.
        // Re-evaluate leverage at mid-step with the chord-length correction.
        // Project onto the opening normal to keep the two discs apart.
        bool resolved=true;
        for(unsigned i=0;i<count;++i) {
            auto p=pairs[i];
            auto arm=[&](Vec r,Vec axis,size_t j) {
                double a=(j==2?relativeOutput(v):v[j])*h*.5;
                double c=std::cos(a),sine=std::sin(a);
                Vec mid=r*c+cross(axis,r)*sine;
                return basis(j)*(dot(axis,cross(mid,normals[i]))*(a?sine/a:1.));
            };
            auto corrected=arm(p.b,p.axisB,p.j)-arm(p.a,p.axisA,p.i);
            if(carrier) corrected.y=corrected.z;
            if(dot(corrected,v)<limits[i].minimumSpeed-1e-9 && dot(corrected,corrected)>1e-24) {
                if(pass<5) {
                    physical[i]=corrected;
                    limits[i].arms=project(corrected);
                }
                resolved=false;
            }
        }
        if(resolved) break;
    }
    for(unsigned i=0;i<count;++i) {
        double impulse=solution.impulse[i];
        if(!impulse) continue;
        ++q.pushes;
        q.endPushes+=pairs[i].end;
        q.reaction=q.reaction+physical[i]*impulse;
        q.contactWork=q.contactWork+product(physical[i],v)*impulse;
        s.contactLoss+=std::max(0.,-dot(limits[i].arms,v)*impulse);
        if(impulse>q.peakImpulse) {
            auto pair=pairs[i];
            q.owners={pair.i,pair.j==2?mounts.size()-1:pair.j};
            q.parts={pair.k,pair.l};
            q.point=points[i];
            q.normal=normals[i];
            q.peakImpulse=impulse;
        }
    }
    integrate(s,q,h,u,v);
}
void CylinderRig::integrate(RotaryState &s,Encounter &q,double h,RotaryDrive u,Vec v) const {
    for(int i=0;i<3;++i) {
        double work=h*u.torque[i]*v[i];
        s.supplied+=std::max(0.,work);
        s.returned+=std::max(0.,-work);
    }
    q.driveWork=q.driveWork+product(u.torque,v)*h;
    q.output.positiveRadians+=h*std::max(0.,v.z);
    q.output.negativeRadians+=h*std::max(0.,-v.z);
    q.output.work+=h*u.load*std::abs(v.z);
    q.output.brakeHeat+=h*u.brake*std::abs(v.z);
    s.useful+=h*u.load*std::abs(v.z);
    s.heat+=h*u.brake*std::abs(v.z)+h*u.drag*dot(v,v)+h*u.carrierDrag*v.y*v.y;
    s.stepLoss+=energy(v-s.speed,inertia);
    s.angle=s.angle+v*h;
    s.speed=v;
}
void CylinderRig::advance(RotaryDrive u,double seconds,double maxTurn,bool localArc,Transmission mode) {
    require(seconds>0 && seconds<=.1 && maxTurn>0 && maxTurn<=.01 &&
            length(u.torque)<1e6 && (inertia.y || !u.torque.y) &&
            u.drag>=0 && u.load>=0 && u.brake>=0 && u.drag+u.load+u.brake<1e6);
    require((carrier || (!u.lockInput && !u.lockCarrier && !u.carrierDrag)) &&
            u.carrierDrag>=0 && u.carrierDrag<1e6);
    RotaryState s=state;
    if(u.lockInput) {require(!s.speed.x);u.torque.x=0;}
    if(u.lockCarrier) {require(!s.speed.y);u.torque.y=0;}
    bool usePhase=mode==Transmission::phase || mode==Transmission::phaseRim || mode==Transmission::phaseShort;
    require(mode==Transmission::standard || (!localArc && (mode==Transmission::rim || usePhase)));
    bool phase=usePhase && preparePhase();
    Encounter q{};
    double minimum=std::min(inertia.x,inertia.z);
    if(inertia.y) minimum=std::min(minimum,inertia.y);
    // Bound angular travel even when a light part receives all available
    // energy. Also keep centre travel small compared to the smallest radius.
    double arc=std::min(maxTurn,radius*.1/std::max(offset,radius));
    double budget=arc;
    if(carrier && !u.lockCarrier) arc/=std::sqrt(2.);
    bool usingNow=usingCrossing;
    for(double left=seconds;left>0;) {
        require(++q.steps<=4096);
        auto prior=q.reused;
        double h=0;
        if(phase && phaseStep(s,q,left,u,mode==Transmission::phaseShort)) {
            q.entries+=!usingNow;
            usingNow=true;
            continue;
        }
        if(usePhase) ++q.fallbacks;
        if(localArc && retained() && std::abs(s.angle.x)<1e6 && std::abs(relativeOutput(s.angle))<1e6) {
            // Predict a longer interval from the two actual phase rates.
            // Only accept after checking both solved displacements, including
            // any reversal or impulse. No assumption of a fixed speed ratio.
            auto rate=[&](Vec v){return std::max(std::abs(v.x),std::abs(relativeOutput(v)));};
            double estimate=rate(s.speed)+left*length(u.torque)*std::sqrt(2.)/minimum;
            h=std::min(left,.96*budget/std::max(1e-10,estimate));
            auto trial=s;
            auto result=q;
            discover(trial,result,h,u,budget);
            if(h*rate(trial.speed)<=budget) {
                s=trial;
                q=result;
            } else {
                // Keep work counters, discard the speculative motion, impulses
                // and energy, then retry with the conservative global bound.
                ++q.retries;
                q.candidates=result.candidates;
                q.tests=result.tests;
                q.flanks=result.flanks;
                q.rims=result.rims;
                h=0;
            }
        }
        if(!h) {
            double speed=std::sqrt(2*energy(s.speed,inertia)/minimum)+left*length(u.torque)/minimum;
            h=std::min(left,arc/std::max(1e-10,speed));
            discover(s,q,h,u,0,mode==Transmission::rim || (phase && mode!=Transmission::phase));
        }
        bool qualified=q.reused!=prior;
        q.entries+=qualified && !usingNow;
        q.exits+=!qualified && usingNow;
        usingNow=qualified;
        left-=h;
    }
    s.time+=seconds;
    discover(s,q,0,{},0,mode==Transmission::rim); // validate final geometry before publishing
    require(std::abs(s.residual(inertia))<1e-8*(1+s.supplied));
    usingCrossing=usingNow;
    state=s;
    stats=q;
}
namespace {
Vec frozenCentre(const Spindle &m,Vec p,double angle) {
    double c=std::cos(angle),s=std::sin(angle);
    return m.at({c*p.x-s*p.y,s*p.x+c*p.y,p.z});
}
bool clearSlide(detail::Solid a,detail::Solid b,Vec sweep) {
    try {
        auto plane=detail::approach(a,b,1e-10,sweep);
        return !plane || plane->gap>=-1e-10;
    } catch(const std::invalid_argument &) {return false;}
}
}
bool CylinderRig::slideOutputPeg(size_t part,double localZ) {
    auto &out=mounts.back();
    require(part<out.parts.size());
    auto &peg=out.parts[part];
    Vec target{peg.centre.x,peg.centre.y,localZ};
    require((target.x!=0 || target.y!=0) && length(target)<100);
    if(localZ==peg.centre.z)return true;

    // Parallel cylinders on this same shaft have constant transverse
    // separation. Test the whole swept interval, including both end caps.
    for(auto &other:out.parts) {
        if(&peg==&other)continue;
        double half=(peg.length+other.length)*.5;
        double closest=std::clamp(other.centre.z,std::min(peg.centre.z,localZ),std::max(peg.centre.z,localZ));
        if(std::abs(closest-other.centre.z)+1e-12<half &&
           std::hypot(target.x-other.centre.x,target.y-other.centre.y)+1e-12<peg.radius+other.radius)
            return false;
    }
    // Check the frozen working sweep and the recipe's zero-angle pose.
    // Neither test can rely on a ring certificate for the old geometry.
    Vec start=frozenCentre(out,peg.centre,relativeOutput(state.angle));
    Vec shift=out.orientation.z*(localZ-peg.centre.z);
    for(size_t i=0;i+1<mounts.size();++i) {
        auto &in=mounts[i];
        for(auto &p:in.parts) {
            auto clear=[&](Vec a,Vec b,Vec sweep) {
                return clearSlide({a,in.orientation.z,p.radius,p.length*.5},
                                  {b,out.orientation.z,peg.radius,peg.length*.5},sweep);
            };
            if(!clear(in.at(p.centre),out.at(target),{}) ||
               !clear(frozenCentre(in,p.centre,state.angle[i]),start,shift))return false;
        }
    }
    peg.centre=target;
    stats={};
    profile.reset();
    if(requested)crossing=qualify();
    return true;
}
bool CylinderRig::reposition(std::span<const Vec> origins) {
    require(origins.size()==mounts.size());
    if(carrier) require(origins[0]==mounts[0].origin &&
        length(cross(origins[1]-origins[0],mounts[1].orientation.z))<1e-10);
    auto next=mounts;
    for(size_t i=0;i<next.size();++i) {
        require(length(origins[i])<1e4);
        next[i].origin=origins[i];
    }
    // Check the reference pose too, as it must remain a valid recipe for
    // checkpoint reconstruction. No automatic phase adjustment on insertion.
    for(size_t i=0;i<mounts.size();++i) for(size_t j=i+1;j<mounts.size();++j) {
        auto &a=mounts[i],&b=mounts[j];
        auto where=[&](size_t index,Vec p) {
            double t=carrier && index?relativeOutput(state.angle):state.angle[slot(index,mounts.size())];
            return frozenCentre(mounts[index],p,t);
        };
        Vec shift=(origins[j]-b.origin)-(origins[i]-a.origin);
        double squared=dot(shift,shift);
        for(auto &p:a.parts) for(auto &r:b.parts) {
            if(oriented || shift.z) {
                auto clear=[&](Vec x,Vec y,Vec sweep) {
                    return clearSlide({x,a.orientation.z,p.radius,p.length*.5},
                                      {y,b.orientation.z,r.radius,r.length*.5},sweep);
                };
                if(!clear(next[i].at(p.centre),next[j].at(r.centre),{}) ||
                   !clear(where(i,p.centre),where(j,r.centre),shift)) return false;
                continue;
            }
            Vec delta=where(j,r.centre)-where(i,p.centre);
            if(std::abs(delta.z)+1e-12>=(p.length+r.length)*.5) continue;
            delta.z=0;
            double t=squared?std::clamp(-dot(delta,shift)/squared,0.,1.):0;
            Vec rest=(origins[j]+r.centre)-(origins[i]+p.centre);
            if(std::hypot(rest.x,rest.y)+1e-12<p.radius+r.radius ||
               length(delta+shift*t)+1e-10<p.radius+r.radius) return false;
        }
    }
    mounts=std::move(next);
    profile.reset();
    if(requested) crossing=qualify();
    stats={};
    return true;
}
void CylinderRig::stopBearings(bool input,bool head) {
    require(bool(carrier));
    Vec removed{input?state.speed.x:0,head?state.speed.y:0,0};
    state.heat+=energy(removed,inertia);
    state.speed=state.speed-removed;
    stats={};
}
void CylinderRig::stop() {
    state.heat+=energy(state.speed,inertia);
    state.speed={};
    stats={};
}

save::Bytes CylinderRig::checkpoint() const {
    records::Writer w;
    auto &wheel=mounts.back().wheel;
    if(wheel) {
        w.put(0x35594c43); // CLY5 wraps the original assembly recipe
        w.real(wheel->orbit);w.real(wheel->radius);w.real(wheel->width);w.real(wheel->density);
    }
    w.put(carrier?0x34594c43:panelled?0x33594c43:oriented?0x32594c43:0x31594c43);
    w.put(unsigned(mounts.size()));
    if(carrier) {
        w.real(carrier->fixtureInertia);
        w.put(unsigned(carrier->panels.size()));
        for(auto &p:carrier->panels) {
            w.vec(p.centre);w.vec(p.span);w.vec(p.chord);
            w.real(p.thickness);w.real(p.density);w.real(p.normalCoefficient);
        }
    }
    for(auto &m:mounts) {
        w.vec(m.origin);
        if(oriented || panelled) {w.vec(m.orientation.x);w.vec(m.orientation.y);w.vec(m.orientation.z);}
        if(panelled) {
            w.put(unsigned(m.panels.size()));
            for(auto &p:m.panels) {
                w.vec(p.centre); w.vec(p.span); w.vec(p.chord);
                w.real(p.thickness); w.real(p.density); w.real(p.normalCoefficient);
            }
        }
        w.put(unsigned(m.parts.size()));
        for(auto &p:m.parts) {
            w.vec(p.centre);
            w.real(p.radius); w.real(p.length); w.real(p.density);
        }
    }
    w.vec(state.angle);
    w.vec(state.speed);
    for(double x:{state.time,state.supplied,state.returned,state.useful,state.heat,
                  state.contactLoss,state.stepLoss}) w.real(x);
    w.put(records::checksum(w.data));
    return std::move(w.data);
}
CylinderRig CylinderRig::restore(std::vector<Spindle> mounts,records::View data,std::optional<Carrier> moving) {
    CylinderRig result(std::move(mounts),std::move(moving));
    auto fresh=result.checkpoint();
    constexpr size_t tail=13*8+4;
    require(data.size()==fresh.size() && std::equal(fresh.begin(),fresh.end()-tail,data.begin()));
    require(records::Reader{data.last(4)}.get()==records::checksum(data.first(data.size()-4)));
    records::Reader r{data.last(tail)};
    auto &s=result.state;
    s.angle=r.vec();
    s.speed=r.vec();
    require(result.inertia.y || (!s.angle.y && !s.speed.y));
    for(auto p:{&s.time,&s.supplied,&s.returned,&s.useful,&s.heat,&s.contactLoss,&s.stepLoss}) {
        *p=r.real();
        require(*p>=0 && std::isfinite(*p));
    }
    require(std::isfinite(length(s.angle)) && std::abs(s.residual(result.inertia))<1e-8*(1+s.supplied));
    Encounter check{};
    result.discover(s,check,0,{});
    return result;
}
} // namespace spatial::mechanics
