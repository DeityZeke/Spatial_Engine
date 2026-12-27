#include "cylinder_contact.hpp"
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
}
double RotaryState::residual(Vec inertia) const {
    return supplied-returned-useful-heat-contactLoss-stepLoss-energy(speed,inertia);
}

CylinderRig::CylinderRig(std::vector<Spindle> s):mounts(std::move(s)),radius(1) {
    require(mounts.size()==2 || mounts.size()==3);
    for(size_t i=0;i<mounts.size();++i) {
        auto &m=mounts[i];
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
        require(sum>1e-8 && std::isfinite(sum));
        inertia=inertia+basis(slot(i,mounts.size()))*sum;
    }
    discover(state,stats,0,{});
    require(stats.depth<1e-10);
    stats={};
}

// A passive contact cannot increase kinetic energy. Bound each centre's
// travel from the externally driven energy, then test every reachable pair.
void CylinderRig::discover(RotaryState &s,Encounter &q,double h,RotaryDrive u) const {
    Vec mass=inertia;
    if(!mass.y) mass.y=1;
    Vec momentum=product(s.speed,mass)+u.torque*h;
    double twice=momentum.x*momentum.x/mass.x+momentum.y*momentum.y/mass.y+
                 momentum.z*momentum.z/mass.z;
    double travel=h*offset*std::sqrt(twice/std::min({mass.x,mass.y,mass.z}));
    Vec centres[3][64];
    for(size_t i=0;i<mounts.size();++i) {
        double angle=s.angle[slot(i,mounts.size())],cs=std::cos(angle),sn=std::sin(angle);
        size_t j=0;
        for(auto &p:mounts[i].parts) {
            auto c=p.centre;
            centres[i][j++]=mounts[i].origin+Vec{cs*c.x-sn*c.y,sn*c.x+cs*c.y,c.z};
        }
    }
    RotorLimit limits[32];
    Vec points[32],normals[32];
    struct Pair { Vec a,b; size_t i,j; };
    Pair pairs[32];
    unsigned count=0;
    for(size_t i=0;i<mounts.size();++i) for(size_t j=i+1;j<mounts.size();++j) {
        auto &a=mounts[i],&b=mounts[j];
        for(size_t k=0;k<a.parts.size();++k) for(size_t l=0;l<b.parts.size();++l) {
            auto &p=a.parts[k],&r=b.parts[l];
            Vec x=centres[i][k],y=centres[j][l];
            if(std::abs(y.z-x.z)+1e-12>=(p.length+r.length)*.5) continue;
            ++q.tests;
            Vec d{y.x-x.x,y.y-x.y,0};
            double reach=p.radius+r.radius+2*travel+1e-12;
            if(dot(d,d)>reach*reach) continue;
            double distance=std::sqrt(dot(d,d)),gap=distance-(p.radius+r.radius);
            require(gap>=-tolerance && distance>0);
            q.depth=std::max(q.depth,-gap);
            if(gap<=1e-10) ++q.touches;
            if(!h) continue;
            Vec n=d*(1/distance);
            Vec arms=basis(slot(j,mounts.size()))*cross(y-b.origin,n).z-
                     basis(slot(i,mounts.size()))*cross(x-a.origin,n).z;
            if(dot(arms,arms)<1e-24) continue; // concentric on bearings, no leverage
            require(count<32);
            points[count]=x+n*p.radius;
            points[count].z=.5*(std::max(x.z-p.length*.5,y.z-r.length*.5)+
                                  std::min(x.z+p.length*.5,y.z+r.length*.5));
            normals[count]=n;
            pairs[count]={x-a.origin,y-b.origin,slot(i,mounts.size()),slot(j,mounts.size())};
            limits[count++]={arms,-std::max(0.,gap)/h};
        }
    }
    if(!h) return;
    // Backward Euler bearing drag contributes to the diagonal mass.
    double drag=h*u.drag;
    RotorSolution solution;
    Vec v{};
    for(int pass=0;pass<6;++pass) {
        solution=solveRotors(mass+Vec{drag,drag,drag},momentum,{limits,count},h*(u.load+u.brake));
        v=solution.speed;
        // The tangent of an eccentric centre drifts off its circular arc.
        // Re-evaluate leverage at mid-step with the chord-length correction.
        // Project onto the opening normal to keep the two discs apart.
        bool resolved=true;
        for(unsigned i=0;i<count;++i) {
            auto p=pairs[i];
            auto arm=[&](Vec r,size_t j) {
                double a=v[j]*h*.5;
                double c=std::cos(a),sine=std::sin(a);
                Vec mid{r.x*c-r.y*sine,r.y*c+r.x*sine,0};
                return basis(j)*(cross(mid,normals[i]).z*(a?sine/a:1.));
            };
            auto corrected=arm(p.b,p.j)-arm(p.a,p.i);
            if(dot(corrected,v)<limits[i].minimumSpeed-1e-9 && dot(corrected,corrected)>1e-24) {
                if(pass<5) limits[i].arms=corrected;
                resolved=false;
            }
        }
        if(resolved) break;
    }
    for(unsigned i=0;i<count;++i) {
        double impulse=solution.impulse[i];
        if(!impulse) continue;
        ++q.pushes;
        q.reaction=q.reaction+limits[i].arms*impulse;
        s.contactLoss+=std::max(0.,-dot(limits[i].arms,v)*impulse);
        if(impulse>q.peakImpulse) {
            q.point=points[i];
            q.normal=normals[i];
            q.peakImpulse=impulse;
        }
    }
    for(int i=0;i<3;++i) {
        double work=h*u.torque[i]*v[i];
        s.supplied+=std::max(0.,work);
        s.returned+=std::max(0.,-work);
    }
    s.useful+=h*u.load*std::abs(v.z);
    s.heat+=h*u.brake*std::abs(v.z)+drag*dot(v,v);
    s.stepLoss+=energy(v-s.speed,mass);
    s.angle=s.angle+v*h;
    s.speed=v;
}
void CylinderRig::advance(RotaryDrive u,double seconds,double maxTurn) {
    require(seconds>0 && seconds<=.1 && maxTurn>0 && maxTurn<=.01 &&
            length(u.torque)<1e6 && (inertia.y || !u.torque.y) &&
            u.drag>=0 && u.load>=0 && u.brake>=0 && u.drag+u.load+u.brake<1e6);
    RotaryState s=state;
    Encounter q{};
    double minimum=std::min(inertia.x,inertia.z);
    if(inertia.y) minimum=std::min(minimum,inertia.y);
    // Bound angular travel even when a light part receives all available
    // energy. Also keep centre travel small compared to the smallest radius.
    double arc=std::min(maxTurn,radius*.1/std::max(offset,radius));
    for(double left=seconds;left>0;) {
        require(++q.steps<=4096);
        double speed=std::sqrt(2*energy(s.speed,inertia)/minimum)+left*length(u.torque)/minimum;
        double h=std::min(left,arc/std::max(1e-10,speed));
        discover(s,q,h,u);
        left-=h;
    }
    s.time+=seconds;
    discover(s,q,0,{}); // validate final geometry before publishing
    require(std::abs(s.residual(inertia))<1e-8*(1+s.supplied));
    state=s;
    stats=q;
}
bool CylinderRig::reposition(std::span<const Vec> origins) {
    require(origins.size()==mounts.size());
    auto next=mounts;
    for(size_t i=0;i<next.size();++i) {
        require(length(origins[i])<1e4 && origins[i].z==next[i].origin.z);
        next[i].origin=origins[i];
    }
    // Check the reference pose too, as it must remain a valid recipe for
    // checkpoint reconstruction. No automatic phase adjustment on insertion.
    for(size_t i=0;i<mounts.size();++i) for(size_t j=i+1;j<mounts.size();++j) {
        auto &a=mounts[i],&b=mounts[j];
        auto where=[&](size_t index,Vec p) {
            double t=state.angle[slot(index,mounts.size())],c=std::cos(t),s=std::sin(t);
            return mounts[index].origin+Vec{c*p.x-s*p.y,s*p.x+c*p.y,p.z};
        };
        Vec shift=(origins[j]-b.origin)-(origins[i]-a.origin);
        double squared=dot(shift,shift);
        for(auto &p:a.parts) for(auto &r:b.parts) {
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
    stats={};
    return true;
}
void CylinderRig::stop() {
    state.heat+=energy(state.speed,inertia);
    state.speed={};
    stats={};
}

save::Bytes CylinderRig::checkpoint() const {
    records::Writer w;
    w.put(0x31594c43); // CLY1
    w.put(unsigned(mounts.size()));
    for(auto &m:mounts) {
        w.vec(m.origin);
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
CylinderRig CylinderRig::restore(std::vector<Spindle> mounts,records::View data) {
    CylinderRig result(std::move(mounts));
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
