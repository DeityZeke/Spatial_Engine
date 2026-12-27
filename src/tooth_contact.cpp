#include "tooth_contact.hpp"
#include <numbers>

namespace spatial::mechanics {
namespace {
constexpr double pi=std::numbers::pi;
void require(bool ok) {
    if(!ok) throw std::invalid_argument("unsupported tooth contact state");
}
struct Tooth {
    Vec p[16];
    unsigned id;
    uint64_t rows;
};
struct Rack {
    // Only teeth in the swept interaction strip are materialized.
    std::array<Tooth,32> list{};
    unsigned size{};
};
Rack strip(const Gear &g,const GearShape &shape,double angle,double centre,double limit,
           double travel,bool masks,uint32_t missing=0) {
    Rack out;
    double c=std::cos(angle),s=std::sin(angle);
    // Each bit covers a common Y interval one quarter module high. Clamp
    // outside rows to the end bits so distant teeth can only add candidates.
    auto bin=[&](double y){return std::clamp(int(std::floor(y*4/g.module))+32,0,63);};
    for(unsigned i=0;i<g.teeth;++i) {
        if(missing&(1u<<i)) continue;
        auto v=&shape.outline[16*i];
        // Bound the complete tooth using the arc from its tip corner to
        // either flank. The tighter per-vertex bounds below also cover root.
        double corner=c*v[7].x-s*v[7].y;
        if(masks) {
            double extent=3*g.module+travel;
            if(centre ? centre+corner-extent>limit : corner+extent<limit) continue;
        }
        Tooth &t=out.list[out.size];
        double lo=1e9,hi=-1e9,front=centre?1e9:-1e9;
        for(int j=0;j<16;++j) {
            auto q=v[j];
            Vec p{centre+c*q.x-s*q.y,c*q.y+s*q.x,0};
            t.p[j]=p;
            lo=std::min(lo,p.y);
            hi=std::max(hi,p.y);
            front=centre?std::min(front,p.x):std::max(front,p.x);
        }
        if(masks && (centre ? front-travel>limit : front+travel<limit)) continue;
        t.id=i;
        t.rows=(~uint64_t{}<<bin(lo-travel)) & (~uint64_t{}>>(63-bin(hi+travel)));
        ++out.size;
    }
    return out;
}
struct Contact {
    double gap=-1e9,ja{},jb{};
    Vec point{},normal{};
    unsigned a{},b{};
};
// Directed face axes of both convex polygons. The maximum separating
// distance selects the face and opposing support vertex.
bool axes(const Tooth &a,const Tooth &b,double reach,bool flip,Contact &hit) {
    for(int i=0;i<16;++i) {
        Vec x=a.p[i],e=a.p[(i+1)%16]-x;
        Vec n{e.y,-e.x,0};
        n=n*(1/std::sqrt(dot(n,n)));
        Vec witness=b.p[0];
        double low=dot(n,witness);
        for(int j=1;j<16;++j) {
            double v=dot(n,b.p[j]);
            if(v<low) {low=v;witness=b.p[j];}
        }
        double gap=low-dot(n,x);
        if(gap>reach) return false;
        if(gap>hit.gap) {
            hit.gap=gap;
            hit.point=witness;
            hit.normal=flip?n*(-1):n;
        }
    }
    return true;
}
struct Contacts {
    std::array<Contact,16> near;
    unsigned count{};
};

Contacts findContacts(const Gear &a,const Gear &b,const GearShape &left,const GearShape &right,
                      const PairState &p,double spacing,uint32_t missing,
                      double reach,bool masks,ContactStats &stats) {
    Contacts hits;
    if(!p.engaged || (masks && spacing>a.tip()+b.tip()+reach)) return hits;
    auto l=strip(a,left,p.a.radians,0,spacing-b.tip(),reach,masks,missing);
    auto r=strip(b,right,p.angleB,spacing,a.tip(),reach,masks);
    for(unsigned i=0;i<l.size;++i) for(unsigned j=0;j<r.size;++j) {
        auto &x=l.list[i],&y=r.list[j];
        ++stats.candidates;
        if(masks && !(x.rows&y.rows)) continue;
        ++stats.tested;
        Contact hit;
        if(!axes(x,y,reach,false,hit) || !axes(y,x,reach,true,hit)) continue;
        hit.a=x.id;
        hit.b=y.id;
        hit.ja=-cross(hit.point,hit.normal).z;
        hit.jb=cross(hit.point-Vec{spacing,0,0},hit.normal).z;
        stats.maxDepth=std::max(stats.maxDepth,-hit.gap);
        require(hits.count<hits.near.size());
        hits.near[hits.count++]=hit;
    }
    return hits;
}

struct Axis {
    double momentum,mass,hold;
    Axis(double inertia,double speed,Inputs u,double dt)
        :momentum(inertia*speed+dt*u.drive),mass(inertia+dt*u.viscous),hold(dt*(u.dry+u.brake+u.load)) {}
    double speed(double impulse) const {
        double l=momentum+impulse;
        return (l-std::clamp(l,-hold,hold))/mass;
    }
};
struct Response {
    double a,b,impulse{};
    const Contact *hit{};
};
double relative(const Contact &c,Response v) {return c.ja*v.a+c.jb*v.b;}

// Solve a unilateral normal together with shaft friction. Speed along
// this normal increases monotonically with its compressive impulse.
Response project(const Axis &a,const Axis &b,const Contact &c,double dt) {
    auto at=[&](double j) {return Response{a.speed(c.ja*j),b.speed(c.jb*j),j,&c};};
    double target=-std::max(0.,c.gap)/dt;
    double low=0,high=1;
    while(relative(c,at(high))<target) {
        high*=2;
        require(high<1e16);
    }
    for(int i=0;i<48;++i) {
        double mid=.5*(low+high);
        if(relative(c,at(mid))<target) low=mid;
        else high=mid;
    }
    auto result=at(high);
    // The upper bracket can leave roundoff motion at a static hold.
    if(std::abs(result.a)<1e-13) result.a=0;
    if(std::abs(result.b)<1e-13) result.b=0;
    return result;
}

Response resolve(const Axis &a,const Axis &b,const Contacts &hits,double dt,ContactStats &stats) {
    Response free{a.speed(0),b.speed(0)},best=free;
    double score=1e100;
    unsigned count=0;
    // Adjacent teeth can share the contact zone. Test every candidate
    // against the others and keep the most restrictive single reaction.
    for(unsigned i=0;i<hits.count;++i) {
        auto &c=hits.near[i];
        if(relative(c,free)*dt>=-std::max(0.,c.gap)) continue;
        ++count;
        auto v=project(a,b,c,dt);
        double violation=0;
        for(unsigned j=0;j<hits.count;++j) {
            auto &q=hits.near[j];
            violation=std::max(violation,-relative(q,v)*dt-std::max(0.,q.gap));
        }
        if(violation<score) {
            best=v;
            score=violation;
        }
    }
    if(count>1) ++stats.simultaneous;
    return best;
}
void receipts(Motion &m,Inputs u,double velocity,double h) {
    double angle=velocity*h,work=u.drive*angle;
    m.supplied+=std::max(0.,work);
    m.returned+=std::max(0.,-work);
    m.brakeHeat+=u.brake*std::abs(angle);
    m.useful+=u.load*std::abs(angle);
    m.bearingHeat+=u.dry*std::abs(angle)+u.viscous*velocity*angle;
}
}

ToothContact::ToothContact(const GearPair &reference,ContactSetup cfg)
    :a(reference.driver()),b(reference.driven()),left(gearProfile(a,0,cfg.missingA)),
     right(reference.shapeB()),spacing(a.pitchRadius()+b.pitchRadius()+cfg.clearance),
     stroke(reference.stroke()),setup(cfg) {
    // For these counts the base circle lies outside the root. Each
    // tooth from gearProfile has two root points and fourteen flank points.
    require(left.outline.size()==16*a.teeth && right.outline.size()==16*b.teeth);
    require(a.teeth<=32 && b.teeth<=32 && cfg.clearance>=0 && cfg.clearance<=3*a.module &&
            a.module>=.001 && a.module<=.1);
    b.mount.frame.origin=b.mount.frame.origin+a.mount.frame.x*cfg.clearance;
    state.motion.angleB=pi-pi/b.teeth;
    require(clear(state.motion));
}

bool ToothContact::clear(const PairState &p) const {
    ContactStats temp;
    findContacts(a,b,left,right,p,spacing,setup.missingA,0,true,temp);
    return temp.maxDepth<=1e-10;
}
bool ToothContact::insert(bool seated) {
    auto p=state.motion;
    if(p.engaged==seated) return true;
    p.engaged=seated;
    if(seated && !clear(p)) {
        if(p.speedB || p.a.omega) return false;
        // With both shafts stopped, try a small hand rotation in either
        // direction. Accept only a physically clear insertion.
        bool found=false;
        for(int j=1;j<=256 && !found;++j) for(int sign:{1,-1}) {
            p.angleB=state.motion.angleB+sign*j*pi/(256*b.teeth);
            if(clear(p)) {found=true;break;}
        }
        if(!found) return false;
    }
    state.motion=p;
    stats={};
    return true;
}
void ToothContact::advance(PairInputs u,double dt,bool masks) {
    require(dt>1e-14 && dt<=1 && u.b.drive==0);
    for(auto input:{u.a,u.b}) {
        (void)torques(input,0);
        for(double x:{std::abs(input.drive),input.load,input.brake,input.dry,input.viscous}) require(x<=1000);
    }
    ContactStats report;
    auto next=state;
    auto &p=next.motion;
    double ia=left.rotor.inertia,ib=right.rotor.inertia;
    const double end=p.a.time+dt;
    require(end>p.a.time);
    double largest=0;
    while(dt>1e-14) {
        require(++report.steps<=20000);
        // Bound summed rim travel even if all kinetic energy moves
        // between shafts. Passive reactions cannot increase the norm.
        double norm=std::sqrt(ia*p.a.omega*p.a.omega+ib*p.speedB*p.speedB);
        double rate=(norm+std::abs(u.a.drive)/std::sqrt(ia)/960)*
                    std::sqrt(a.tip()*a.tip()/ia+b.tip()*b.tip()/ib);
        double h=std::min({dt,1./960,a.module*.025/std::max(1e-9,rate)});
        auto contacts=findContacts(a,b,left,right,p,spacing,setup.missingA,rate*h+1e-10,masks,report);
        Axis x(ia,p.a.omega,u.a,h),y(ib,p.speedB,u.b,h);
        auto v=resolve(x,y,contacts,h,report);
        auto sq=[](double z){return z*z;};
        next.stepLoss+=.5*(ia*sq(v.a-p.a.omega)+ib*sq(v.b-p.speedB));
        if(v.hit) {
            auto &c=*v.hit;
            p.engagementHeat+=v.impulse*std::max(0.,-relative(c,v));
            ++report.impulses;
            report.normalImpulse+=v.impulse;
            report.impulseB+=v.impulse*c.jb;
            report.workB+=v.impulse*c.jb*v.b;
            if(v.impulse>largest) {
                largest=v.impulse;
                report.normal=c.normal;
                report.point=c.point;
                report.armA=c.ja;
                report.armB=c.jb;
                report.toothA=int(c.a);
                report.toothB=int(c.b);
            }
        }
        receipts(p.a,u.a,v.a,h);
        receipts(p.a,u.b,v.b,h);
        p.a.radians+=h*v.a;
        p.angleB+=h*v.b;
        p.a.omega=v.a;
        p.speedB=v.b;
        dt-=h;
    }
    p.a.time=end;
    require(std::abs(next.residual(ia,ib))<1e-8*(1+p.a.supplied));
    state=next;
    stats=report;
}

save::Bytes ToothContact::checkpoint() const {
    records::Writer w;
    w.put(0x31435453); // STC1, embedded in a known rig
    w.put(a.teeth);
    w.put(b.teeth);
    for(double x:{a.module,a.width,b.width,left.rotor.inertia,right.rotor.inertia,stroke,setup.clearance}) w.real(x);
    w.put(setup.missingA);
    auto &p=state.motion;
    w.put(p.engaged);
    auto &m=p.a;
    for(double x:{m.time,m.radians,m.omega,m.supplied,m.returned,m.useful,m.brakeHeat,m.bearingHeat,
                  p.angleB,p.speedB,p.engagementHeat,state.stepLoss}) w.real(x);
    w.put(records::checksum(w.data));
    return std::move(w.data);
}
ToothContact ToothContact::restore(const GearPair &base,records::View data) {
    require(data.size()>4);
    records::Reader r{data.first(data.size()-4)};
    require(records::Reader{data.last(4)}.get()==records::checksum(r.rest) && r.get()==0x31435453);
    require(r.get()==base.driver().teeth && r.get()==base.driven().teeth);
    require(r.real()==base.driver().module && r.real()==base.driver().width && r.real()==base.driven().width);
    double ia=r.real(),ib=r.real();
    require(r.real()==base.stroke());
    ContactSetup config{r.real(),{}};
    config.missingA=r.get();
    ToothContact result(base,config);
    require(ia==result.left.rotor.inertia && ib==result.right.rotor.inertia);
    auto &p=result.state.motion;
    auto seated=r.get();
    require(seated<=1);
    p.engaged=seated;
    p.a={r.real(),r.real(),r.real(),r.real(),r.real(),r.real(),r.real(),r.real()};
    p.angleB=r.real();
    p.speedB=r.real();
    p.engagementHeat=r.real();
    result.state.stepLoss=r.real();
    (void)evolve(p.a,ia,{},p.a.time);
    require(r.rest.empty() && p.engagementHeat>=0 && result.state.stepLoss>=0 &&
            std::abs(result.state.residual(ia,ib))<1e-8*(1+p.a.supplied));
    return result;
}
} // namespace spatial::mechanics
