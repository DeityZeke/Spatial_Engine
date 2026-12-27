#include "gears.hpp"
#include <numbers>

namespace spatial::mechanics {
namespace {
constexpr double pi=std::numbers::pi;
void require(bool ok) {
    if(!ok) throw std::invalid_argument("invalid external gear pair");
}
}

GearShape gearProfile(const Gear &g,double stroke,uint32_t missing,unsigned detail) {
    require(detail==1 || detail==2 || detail==4);
    const int segments=6*int(detail);
    require(g.teeth>=32 || (missing>>g.teeth)==0);
    auto &s=g.mount;
    require(g.teeth>=18 && g.teeth<=160 && g.module>0 && std::isfinite(g.module));
    auto blank=[&](double offset) {
        return Assembly(s,{{g.id,g.material,g.centre+offset,g.width,g.tip(),g.density}});
    };
    // Check both ends and the entire swept mounting interval against supports.
    blank(0);
    blank(stroke);
    if(stroke>0)
        (void)Assembly(s,{{g.id,g.material,g.centre+stroke*.5,g.width+stroke,g.tip(),g.density}});
    GearShape p;
    p.rotor=Assembly(s,{}).properties();
    p.hub=.38*g.root();
    p.rim=.81*g.root();
    p.windowAngle=.70;
    require(p.hub>s.radius);
    constexpr double pressure=pi/9;
    double base=g.pitchRadius()*std::cos(pressure);
    auto involute=[](double alpha){return std::tan(alpha)-alpha;};
    // Half thickness at the pitch circle, with a small flank clearance.
    double half=.49*pi/g.teeth+involute(pressure);
    for(unsigned i=0;i<g.teeth;++i) {
        double t=i*2*pi/g.teeth;
        for(int side:{-1,1}) {
            double start=std::max(base,g.root());
            auto point=[&](double radius,double offset) {
                double angle=t+side*offset;
                // Replace the absent tooth with an arc of the root blank.
                // Preserve the same vertex count and angular order for meshing.
                if(i<32 && (missing&(1u<<i))) {
                    const int count=2*segments+(start>g.root()?4:2);
                    angle=t+half*(2.*(p.outline.size()%count)/(count-1)-1.);
                    radius=g.root();
                }
                p.outline.push_back({radius*std::cos(angle),radius*std::sin(angle),0});
            };
            if(side<0 && start>g.root()) point(g.root(),half);
            for(int j=0;j<=segments;++j) {
                double r=std::lerp(start,g.tip(),double(side<0?j:segments-j)/segments);
                point(r,half-involute(std::acos(base/r)));
            }
            if(side>0 && start>g.root()) point(g.root(),half);
        }
    }
    // Integrate polygon triangles about the axis, subtract exact sector
    // windows and bore. Cosmetic collars and paint have no rotating mass.
    double area=0,polar=0;
    Vec prev=p.outline.back();
    for(auto q:p.outline) {
        double a=cross(prev,q).z*.5;
        area+=a;
        polar+=a*(dot(prev,prev)+dot(prev,q)+dot(q,q))/6;
        prev=q;
    }
    auto cut=[&](double r,double angle) {
        area-=angle*r*r*.5;
        polar-=angle*r*r*r*r*.25;
    };
    cut(s.radius,2*pi);
    cut(p.rim,6*p.windowAngle);
    cut(p.hub,-6*p.windowAngle);
    p.rotor.kg+=area*g.width*g.density;
    p.rotor.inertia+=polar*g.width*g.density;
    require(std::isfinite(p.rotor.kg) && std::isfinite(p.rotor.inertia) && polar>0 && area>0);
    return p;
}

namespace {
void checkInputs(PairInputs u) {
    require(u.b.drive==0);
    for(auto v:{u.a,u.b}) {
        for(auto x:{std::abs(v.drive),v.brake,v.load,v.dry,v.viscous})
            require(std::isfinite(x) && x>=0);
    }
}

void writeGear(records::Writer &w,const Gear &g) {
    auto &m=g.mount;
    w.wide(m.id);
    for(auto v:{m.frame.origin,m.frame.x,m.frame.y,m.frame.z}) w.vec(v);
    for(auto id:{m.shaft,m.material,g.id,g.material,g.teeth}) w.put(id);
    for(auto x:{m.length,m.radius,m.density,g.module,g.centre,g.width,g.density}) w.real(x);
    for(auto b:m.bearings) {
        w.put(b.id);
        w.real(b.centre);
        w.real(b.width);
    }
}
Gear readGear(records::Reader &r) {
    Gear g{};
    auto &m=g.mount;
    m.id=r.wide();
    m.frame={r.vec(),r.vec(),r.vec(),r.vec()};
    m.shaft=r.get();
    m.material=r.get();
    g.id=r.get();
    g.material=r.get();
    g.teeth=r.get();
    m.length=r.real();
    m.radius=r.real();
    m.density=r.real();
    g.module=r.real();
    g.centre=r.real();
    g.width=r.real();
    g.density=r.real();
    for(auto &b:m.bearings) b={r.get(),r.real(),r.real()};
    return g;
}
}

GearPair::GearPair(Gear a,Gear b,double stroke)
    : first(a),second(b),left(gearProfile(a,0)),right(gearProfile(b,stroke)),
      ratio(-double(a.teeth)/b.teeth),slide(stroke) {
    require(a.mount.id!=b.mount.id && a.module==b.module);
    auto &f=a.mount.frame;
    auto &g=b.mount.frame;
    auto delta=f.localPoint(g.origin);
    double distance=a.pitchRadius()+b.pitchRadius();
    require(length(f.x-g.x)<1e-10 && length(f.z-g.z)<1e-10 &&
            std::abs(delta.x-distance)<1e-9 && std::abs(delta.y)<1e-9 &&
            std::abs(delta.z+b.centre-a.centre)<1e-9);
    require(stroke>(a.width+b.width)*.5+1e-9 && std::isfinite(inertia()));
    anchor.angleB=pi-pi/b.teeth;
}

double GearPair::phaseError(const PairState &p) const {
    return std::remainder(p.angleB-ratio*p.a.radians-(pi-pi/second.teeth),2*pi/second.teeth);
}
Inputs GearPair::reflected() const {return reflectedInputs(inputs,-ratio);}
Inputs reflectedInputs(PairInputs inputs,double k) {
    auto a=inputs.a,b=inputs.b;
    return {a.drive,a.brake+k*b.brake,a.load+k*b.load,a.dry+k*b.dry,a.viscous+k*k*b.viscous};
}
PairState GearPair::sample(double t) const {
    auto p=anchor;
    if(p.engaged) {
        p.a=evolve(anchor.a,inertia(),reflected(),t);
        p.angleB+=ratio*(p.a.radians-anchor.a.radians);
        p.speedB=ratio*p.a.omega;
    } else {
        p.a=evolve(anchor.a,left.rotor.inertia,inputs.a,t);
        Motion b{anchor.a.time,anchor.angleB,anchor.speedB};
        b=evolve(b,right.rotor.inertia,inputs.b,t);
        p.angleB=b.radians;
        p.speedB=b.omega;
        p.a.useful+=b.useful;
        p.a.brakeHeat+=b.brakeHeat;
        p.a.bearingHeat+=b.bearingHeat;
    }
    return p;
}
PairReading GearPair::read(const PairState &p) const {
    PairReading r;
    auto &m=p.a;
    double ia=left.rotor.inertia,ib=right.rotor.inertia;
    r.energyA=m.energy(ia);
    r.energyB=.5*ib*p.speedB*p.speedB;
    r.residual=m.residual(ia)-r.energyB-p.engagementHeat;
    auto a=torques(inputs.a,m.omega),b=torques(inputs.b,p.speedB);
    if(p.engaged) {
        r.alphaA=torques(reflected(),m.omega).net/inertia();
        r.alphaB=ratio*r.alphaA;
        // When held, A exhausts local static capacity first. At breakaway
        // use the direction of impending motion for B's passive reactions.
        if(!m.omega && !r.alphaA) r.torqueA=-a.net;
        else {
            if(!p.speedB) {
                auto u=inputs.b;
                u.viscous=0;
                b=torques(u,r.alphaB);
            }
            r.torqueB=ib*r.alphaB-b.net;
            r.torqueA=-ratio*r.torqueB;
        }
        if(!m.omega && !r.alphaA) r.torqueB=-r.torqueA/ratio;
        r.powerB=r.torqueB*p.speedB;
    } else {
        r.alphaA=a.net/ia;
        r.alphaB=b.net/ib;
    }
    return r;
}
void GearPair::set(double time,PairInputs next) {
    checkInputs(next);
    auto p=sample(time);
    anchor=p;
    inputs=next;
}
bool GearPair::connect(double time,bool engaged,bool indexAtRest) {
    auto p=sample(time);
    if(p.engaged==engaged) return true;
    if(engaged) {
        double error=phaseError(p);
        if(!p.a.omega && !p.speedB && indexAtRest) p.angleB-=error;
        else if(std::abs(error)>1e-8) return false;
        // Project onto the allowed velocity along the common pitch tangent.
        double ia=left.rotor.inertia,ib=right.rotor.inertia;
        double mismatch=p.speedB-ratio*p.a.omega;
        p.engagementHeat+=.5*(ia/inertia())*ib*mismatch*mismatch;
        p.a.omega=(ia*p.a.omega+ratio*ib*p.speedB)/inertia();
        p.speedB=ratio*p.a.omega;
    }
    p.engaged=engaged;
    validate(p);
    anchor=p;
    return true;
}
void GearPair::validate(const PairState &p) const {
    auto m=p.a;
    (void)evolve(m,left.rotor.inertia,inputs.a,m.time);
    require(p.engagementHeat>=0 && std::isfinite(p.angleB) &&
            std::abs(read(p).residual)<=1e-9*(1+m.supplied));
    if(p.engaged) require(std::abs(phaseError(p))<1e-7 && p.speedB==ratio*m.omega);
}

save::Bytes GearPair::checkpoint() const {
    records::Writer w;
    w.put(0x31525047); // GPR1
    writeGear(w,first);
    writeGear(w,second);
    w.real(slide);
    for(auto u:{inputs.a,inputs.b})
        for(auto x:{u.drive,u.brake,u.load,u.dry,u.viscous}) w.real(x);
    auto m=anchor.a;
    w.put(anchor.engaged);
    for(auto x:{m.time,m.radians,m.omega,m.supplied,m.returned,m.useful,m.brakeHeat,m.bearingHeat,
                anchor.angleB,anchor.speedB,anchor.engagementHeat}) w.real(x);
    w.put(records::checksum(w.data));
    return std::move(w.data);
}
GearPair GearPair::restore(records::View data) {
    records::valid(data.size()>4);
    records::Reader r{data.first(data.size()-4)};
    require(records::Reader{data.last(4)}.get()==records::checksum(r.rest) && r.get()==0x31525047);
    auto a=readGear(r),b=readGear(r);
    GearPair pair(a,b,r.real());
    for(auto u:{&pair.inputs.a,&pair.inputs.b}) *u={r.real(),r.real(),r.real(),r.real(),r.real()};
    checkInputs(pair.inputs);
    auto &p=pair.anchor;
    unsigned engaged=r.get();
    require(engaged<=1);
    p.engaged=engaged!=0;
    p.a={r.real(),r.real(),r.real(),r.real(),r.real(),r.real(),r.real(),r.real()};
    p.angleB=r.real();
    p.speedB=r.real();
    p.engagementHeat=r.real();
    require(r.rest.empty());
    pair.validate(p);
    return pair;
}
} // namespace spatial::mechanics
