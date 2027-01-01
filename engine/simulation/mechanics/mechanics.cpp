#include "mechanics.hpp"
#include <numbers>

namespace spatial::mechanics {
namespace {
void require(bool ok) {
    if (!ok) throw std::invalid_argument("invalid rotational assembly or intervention");
}
void validate(Inputs u) {
    for (double x : {std::abs(u.drive),u.brake,u.load,u.dry,u.viscous})
        require(x >= 0 && std::isfinite(x));
}
void validate(Motion m) {
    for (double x : {m.time,std::abs(m.radians),std::abs(m.omega),m.supplied,m.returned,
                     m.useful,m.brakeHeat,m.bearingHeat}) require(x >= 0 && std::isfinite(x));
}
// Integrals for speed interpolating from v to w on one same-direction
// exponential arc. Avoid subtracting almost identical exponentials for a
// short interval. At z=0 these are the linear ramp's mean and variance.
void arc(Motion &m, Inputs u, double dt, double z, double w) {
    double v=m.omega, d=w-v;
    double fraction, variance;
    if (z < .05) {
        fraction=.5 + z*(1./12 - z*z*(1./720 - z*z/30240));
        variance=1./12 - z*z*(1./720 - z*z/30240);
    } else {
        fraction=1/(-std::expm1(-z)) - 1/z;
        variance=(fraction-.5)/z;
    }
    double mean=(1-fraction)*v + fraction*w;
    double angle=mean*dt, travel=std::abs(angle), work=u.drive*angle;
    m.supplied+=std::max(0.,work);
    m.returned+=std::max(0.,-work);
    m.useful+=u.load*travel;
    m.brakeHeat+=u.brake*travel;
    m.bearingHeat+=u.dry*travel + u.viscous*dt*(mean*mean + variance*d*d);
    m.radians+=angle;
    m.omega=w;
}
}

Torques torques(Inputs u, double omega) {
    validate(u);
    require(std::isfinite(omega));
    // At rest allocate only the necessary static reaction, brake first.
    double remaining=u.drive;
    auto oppose=[&](double capacity) {
        double reaction=omega ? -std::copysign(capacity,omega) : -std::clamp(remaining,-capacity,capacity);
        remaining+=reaction;
        return reaction;
    };
    Torques t;
    t.brake=oppose(u.brake);
    t.load=oppose(u.load);
    t.bearing=oppose(u.dry)-u.viscous*omega;
    t.net=remaining-u.viscous*omega;
    return t;
}

Motion evolve(Motion m, double inertia, Inputs u, double until) {
    require(inertia>0 && std::isfinite(inertia) && until>=m.time && std::isfinite(until));
    validate(m);
    double dt=until-m.time;
    double k=u.viscous/inertia;
    // Removing the viscous term leaves a constant signed acceleration on
    // each arc. Only an active drive can start a second arc from rest.
    auto dry=u;
    dry.viscous=0;
    auto a=torques(dry,m.omega).net/inertia;
    if (m.omega*a<0) {
        double linear=-m.omega/a;
        double stop=k && k*linear>0 ? std::log1p(k*linear)/k : linear;
        if (stop<=dt) {
            arc(m,u,stop,k*stop,0);
            dt-=stop;
            a=torques(dry,0).net/inertia;
        }
    }
    if (dt && (a || m.omega)) {
        double z=k*dt;
        double ramp=z ? -std::expm1(-z)/k : dt;
        double w=m.omega*std::exp(-z)+a*ramp;
        if (m.omega*w<0) w=0; // roundoff immediately before an exact stop
        arc(m,u,dt,z,w);
    }
    m.time=until;
    validate(m);
    require(std::isfinite(m.energy(inertia)));
    return m;
}

Assembly::Assembly(Mount mount, std::vector<Wheel> parts)
    : fixed(mount), wheels(std::move(parts)), mass(measure(wheels)) {}

Properties Assembly::measure(std::span<const Wheel> parts) const {
    auto &s=fixed;
    s.frame.validate();
    require(s.id && s.shaft && s.material && s.length>0 && s.radius>0 && s.density>0 && parts.size()<=64);
    Properties p;
    auto cylinder=[&](double bore, double radius, double width, double density) {
        double kg=std::numbers::pi*(radius*radius-bore*bore)*width*density;
        p.kg+=kg;
        p.inertia+=.5*kg*(radius*radius+bore*bore);
    };
    cylinder(0,s.radius,s.length,s.density);
    // Only mounted parts share this 1D support. Bin hits are candidates:
    // two disjoint thin collars may share a bin. Exact contact is allowed.
    struct Interval { double lo,hi; };
    std::vector<Interval> placed;
    std::array<unsigned,66> ids{};
    std::uint64_t occupied=0;
    auto place=[&](unsigned id,double centre,double width) {
        double lo=centre-width*.5, hi=centre+width*.5;
        require(id && id!=s.shaft && lo<hi && lo>=-s.length*.5 && hi<=s.length*.5);
        auto bin=[&](double z){ return std::clamp(int((z/s.length+.5)*64),0,63); };
        auto mask=(~std::uint64_t{} << bin(lo)) & (~std::uint64_t{} >> (63-bin(hi)));
        ids[placed.size()]=id;
        if (mask & occupied)
            for (auto old:placed) require(hi<=old.lo || lo>=old.hi);
        placed.push_back({lo,hi});
        occupied|=mask;
    };
    for (auto b:s.bearings) place(b.id,b.centre,b.width);
    for (auto w:parts) {
        require(w.material && w.radius>s.radius && w.density>0);
        place(w.id,w.centre,w.width);
        cylinder(s.radius,w.radius,w.width,w.density);
    }
    auto end=ids.begin()+placed.size();
    std::sort(ids.begin(),end);
    require(std::adjacent_find(ids.begin(),end)==end);
    require(std::isfinite(p.kg) && std::isfinite(p.inertia) && p.inertia>0);
    return p;
}

void Assembly::set(double time, Inputs next) {
    validate(next);
    anchor=sample(time);
    inputs=next;
}
void Assembly::refit(double time, std::vector<Wheel> parts) {
    auto m=sample(time);
    require(!m.omega);
    auto properties=measure(parts);
    wheels.swap(parts);
    mass=properties;
    anchor=m;
}

save::Bytes Assembly::checkpoint() const {
    records::Writer w;
    w.put(0x31544f52); // ROT1
    w.wide(fixed.id);
    auto &r=fixed.frame;
    for (auto v:{r.origin,r.x,r.y,r.z}) w.vec(v);
    w.put(fixed.shaft);
    w.put(fixed.material);
    for (auto x:{fixed.length,fixed.radius,fixed.density}) w.real(x);
    for (auto b:fixed.bearings) {
        w.put(b.id);
        w.real(b.centre);
        w.real(b.width);
    }
    w.put(unsigned(wheels.size()));
    for (auto part:wheels) {
        w.put(part.id);
        w.put(part.material);
        for (auto x:{part.centre,part.width,part.radius,part.density}) w.real(x);
    }
    auto m=anchor;
    for (auto x:{inputs.drive,inputs.brake,inputs.load,inputs.dry,inputs.viscous,
                 m.time,m.radians,m.omega,m.supplied,m.returned,m.useful,m.brakeHeat,m.bearingHeat}) w.real(x);
    w.put(records::checksum(w.data));
    return std::move(w.data);
}

Assembly Assembly::restore(records::View bytes) {
    records::Reader r{bytes};
    require(r.get()==0x31544f52);
    Mount s;
    s.id=r.wide();
    s.frame={r.vec(),r.vec(),r.vec(),r.vec()};
    s.shaft=r.get();
    s.material=r.get();
    s.length=r.real();
    s.radius=r.real();
    s.density=r.real();
    for (auto &b:s.bearings) b={r.get(),r.real(),r.real()};
    auto n=r.get();
    require(n<=64);
    std::vector<Wheel> parts(n);
    for (auto &p:parts) p={r.get(),r.get(),r.real(),r.real(),r.real(),r.real()};
    Assembly result(s,std::move(parts));
    result.inputs={r.real(),r.real(),r.real(),r.real(),r.real()};
    validate(result.inputs);
    Motion m{r.real(),r.real(),r.real(),r.real(),r.real(),r.real(),r.real(),r.real()};
    require(r.get()==records::checksum(bytes.first(bytes.size()-4)) && r.rest.empty());
    validate(m);
    require(std::abs(m.residual(result.mass.inertia))<=1e-9*(1+m.supplied));
    result.anchor=m;
    return result;
}
} // namespace spatial::mechanics
