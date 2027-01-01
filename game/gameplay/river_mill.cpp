#include "river_mill.hpp"
#include <algorithm>
#include <numbers>

namespace clearing::shared {
namespace {
using records::valid;
using D=RiverMill::Definition;
using View=RiverMill::View;
constexpr double specificJ=12*WaterPool::specificHeat;
constexpr unsigned version=0x314c4d52; // RML1
constexpr Winch gearing{20,20,.32/std::numbers::pi};
constexpr SluiceDrive drive(bool open,bool linked) {
    // With the rack attached only the counterweight assists blade motion.
    if(linked) return {open?42.:12.};
    return {20.,open?200.:-200.};
}
Waterwheel assemble(const D &d) {
    RiverMill::validate({&d,1});
    SluiceSetup setup;
    setup.left={d.upstreamKg,d.upstreamKg*specificJ};
    setup.right={d.downstreamKg,d.downstreamKg*specificJ};
    setup.width=d.width;
    setup.travel=RiverMill::travel;
    setup.area=d.area;
    setup.height=d.height;
    Waterwheel wheel(Sluice(setup,drive(false,false)),{d.radius,d.inertia,.68},false,gearing,{d.slots,240});
    wheel.resist(d.loadNm,0);
    return wheel;
}
bool raised(const Waterwheel &wheel) {
    const auto &d=wheel.gate().drive();
    return wheel.linked()?d.counterKg>20:d.force>0;
}

Vec yaw(Vec v,double angle) {
    double c=std::round(std::cos(angle)),s=std::round(std::sin(angle));
    return {c*v.x+s*v.z,v.y,c*v.z-s*v.x};
}
bool crosses(Box box,Vec a,Vec b) {
    double lo=0,hi=1;
    auto delta=b-a;
    for(int k=0;k<3;++k) {
        if(!delta[k]) {
            if(a[k]<=box.lo[k] || a[k]>=box.hi[k]) return false;
        } else {
            double f=(box.lo[k]-a[k])/delta[k],g=(box.hi[k]-a[k])/delta[k];
            lo=std::max(lo,std::min(f,g));
            hi=std::min(hi,std::max(f,g));
            if(lo>=hi) return false;
        }
    }
    return true;
}
void writeSpec(records::Writer &w,const D &d) {
    w.put(d.id);
    w.vec(d.origin);
    for(double x:{d.yaw,d.radius,d.inertia,d.width,d.area,d.height,d.upstreamKg,d.downstreamKg,
                  d.loadNm,d.brakeNm}) w.real(x);
    w.put(d.slots);
}
D readSpec(records::Reader &r) {
    D d;
    d.id=r.get();
    d.origin=r.vec();
    for(auto p:{&d.yaw,&d.radius,&d.inertia,&d.width,&d.area,&d.height,&d.upstreamKg,&d.downstreamKg,
                &d.loadNm,&d.brakeNm}) *p=r.real();
    d.slots=r.get();
    RiverMill::validate({&d,1});
    return d;
}
bool close(double a,double b) {
    return std::abs(a-b)<1.e-8*(1+std::abs(b));
}
void checkView(const View &v) {
    auto &d=v.definition;
    const double total=d.upstreamKg+d.downstreamKg;
    const double limit=1000*d.width*RiverMill::travel*std::sqrt(2*9.81*d.height);
    valid(v.gateLift>=0 && v.gateLift<=RiverMill::travel && !(v.load && v.clutch) &&
          v.shaftAngle==v.angle && std::abs(v.speed)<1000 && std::abs(v.angle)<=1000*(1+v.ticks/60.) &&
          v.upstreamKg>=0 && v.downstreamKg>=0 && v.transitKg>=0 &&
          v.flowKg>=0 && v.arrivalKg>=0 && v.flowKg<=limit && v.arrivalKg<=limit &&
          v.headJ>=0 && v.headJ<=total*9.81*d.height && v.lossJ>=-1.e-7 &&
          std::abs(v.loadJ)<=1.e5*(1.+v.ticks) && v.lossJ<=1.e5*(1.+v.ticks) &&
          (!v.arrivalKg || (v.raceMask&0x8000)) &&
          v.exportKg>=0 && v.exportKg*4==std::round(v.exportKg*4) &&
          v.raceMask<=0xffff && bool(v.raceMask)==bool(v.transitKg) &&
          (v.active || (!v.flowKg && !v.speed && !v.transitKg)) &&
          close(v.upstreamKg+v.downstreamKg+v.transitKg+v.exportKg,total) &&
          v.upstreamKg<=d.upstreamKg && v.downstreamKg+v.transitKg<=v.upstreamKg+1.e-6);
}
void checkWheel(const D &d,const Waterwheel &w,double exported,std::uint64_t ticks) {
    auto ref=assemble(d);
    auto &s=w.gate();
    auto &g=s.setup();
    auto &a=s.ledger();
    auto &b=ref.gate().setup();
    auto &gear=w.train().winch();
    valid(!w.governed() && w.paddles()==ref.paddles() && w.channel()==ref.channel() &&
          (!w.resistance() || w.resistance()==d.loadNm) && (!w.braking() || w.braking()==d.brakeNm) &&
          gear.pinion==gearing.pinion && gear.gear==gearing.gear && gear.radius==gearing.radius &&
          gear.outputInertia==gearing.outputInertia &&
          close(gear.inputInertia,gearing.inputInertia+(w.linked()?d.inertia:0)));
    auto cmd=drive(raised(w),w.linked());
    valid(s.drive().counterKg==cmd.counterKg && s.drive().force==cmd.force && !s.drive().stop &&
          g.bladeKg==b.bladeKg && g.width==b.width && g.travel==b.travel && g.area==b.area &&
          g.height==b.height && g.grip==b.grip && g.slide==b.slide && g.coefficient==b.coefficient);
    valid(close(s.seconds(),double(ticks)/60) && close(a.grossKg,a.signedKg) &&
          close(g.left.kg+a.signedKg,d.upstreamKg) && close(g.right.kg+exported,d.downstreamKg+a.signedKg) &&
          close(g.left.joules,specificJ*g.left.kg) && close(g.right.joules,specificJ*g.right.kg) &&
          close(ref.gate().energy()+a.externalJ,s.energy()+a.headLossJ+a.frictionJ+a.stopJ));
}
} // namespace

RiverMill::RiverMill(Definition d):spec(d),wheel(assemble(d)),
    pieces(std::make_shared<const std::vector<Part>>(geometry(d))) {}

bool RiverMill::apply(Operation op) {
    auto next=wheel;
    bool open=raised(next);
    switch(op) {
    case Operation::gate:
        next.configure(drive(!open,next.linked()));
        break;
    case Operation::brake:
        next.resist(next.resistance(),next.braking()?0:spec.brakeNm);
        break;
    case Operation::load:
        if(next.linked()) return false;
        next.resist(next.resistance()?0:spec.loadNm,next.braking());
        break;
    case Operation::clutch:
        // The original rack and independent shaft load are mutually
        // exclusive. Reject a lock that would drive into a travel stop.
        if(next.linked()) {
            next.link(false);
            next.configure(drive(open,false));
        } else {
            next.resist(0,next.braking());
            next.configure(drive(open,true));
            try {next.link(true);} catch(const std::invalid_argument &) {return false;}
        }
        break;
    default:return false;
    }
    awake=!next.resting();
    wheel=std::move(next);
    return true;
}

bool RiverMill::withdraw(double litres) {
    if(!(litres>0 && litres*4==std::round(litres*4) && litres<=wheel.tank(1).kg) ||
       wheel.transit().water.kg) return false;
    // Density is 1 kg/L. The external vessel receives this same 12 C
    // liquid in the surrounding transaction. No private refill path.
    auto next=wheel;
    auto batch=next.withdraw(1,litres);
    valid(batch.kg==litres && close(batch.joules,specificJ*litres));
    awake=!next.resting();
    wheel=std::move(next);
    exported+=litres;
    return true;
}

void RiverMill::advance() {
    if(!awake) return;
    valid(ticks!=UINT64_MAX);
    wheel.advance(1./60,JetSolve::linear);
    ++ticks;
    awake=!wheel.resting();
}
Vec RiverMill::inspection(const Definition &d) {
    return d.origin+yaw({-2.9,2.6,5.85},d.yaw);
}
Walker RiverMill::approach() const {
    auto eye=inspection(spec);
    auto ray=spec.origin+rotor(spec)-eye;
    return {eye,std::atan2(ray.x,ray.z),std::atan2(ray.y,std::hypot(ray.x,ray.z))};
}
bool RiverMill::blocks(Vec from,Vec to) const {
    if(!crosses(bounds(spec),from,to)) return false;
    auto a=yaw(from-spec.origin,-spec.yaw),b=yaw(to-spec.origin,-spec.yaw);
    double c=std::cos(wheel.angle()),s=std::sin(wheel.angle());
    auto inverse=[&](Vec p) {
        auto d=p-rotor(spec);
        return rotor(spec)+Vec{c*d.x+s*d.y,c*d.y-s*d.x,d.z};
    };
    auto r=inverse(a),q=inverse(b);
    Vec lift{0,wheel.gate().lift(),0};
    for(auto &part:*pieces) {
        if(part.motion==0) {if(crosses(part.bounds,a,b)) return true;}
        else if(part.motion==3) {if(crosses(part.bounds,a-lift,b-lift)) return true;}
        else if(crosses(part.bounds,r,q)) return true;
    }
    return false;
}
RiverMill::View RiverMill::view() const {
    View v;
    v.definition=spec;
    v.gate=raised(wheel);
    v.brake=wheel.braking()!=0;
    v.load=wheel.resistance()!=0;
    v.clutch=wheel.linked();
    v.active=awake;
    v.gateLift=wheel.gate().lift();
    v.angle=v.shaftAngle=wheel.angle();
    v.speed=wheel.speed();
    v.upstreamKg=wheel.tank(0).kg;
    v.downstreamKg=wheel.tank(1).kg;
    v.transitKg=wheel.transit().water.kg;
    v.flowKg=wheel.gate().rate();
    if(v.transitKg) {
        v.arrivalKg=wheel.packet(0).water.kg*wheel.channel().hz;
        for(unsigned i=0;i<spec.slots;++i) if(wheel.packet(i).water.kg)
            v.raceMask|=1u<<((spec.slots-i-1)*16/spec.slots);
    }
    v.loadJ=wheel.delivery();
    v.headJ=wheel.gate().ledger().headLossJ;
    v.lossJ=wheel.flowLoss()+wheel.mechanicalLoss();
    v.exportKg=exported;
    v.ticks=ticks;
    return v;
}
void RiverMill::writeView(records::Writer &w,const View &v) {
    validate({&v.definition,1});
    checkView(v);
    writeSpec(w,v.definition);
    w.put(unsigned(v.gate)+2*v.brake+4*v.load+8*v.clutch+16*v.active);
    for(double x:{v.gateLift,v.angle,v.speed,v.shaftAngle,v.upstreamKg,v.downstreamKg,v.transitKg,
                  v.flowKg,v.arrivalKg,v.loadJ,v.headJ,v.lossJ,v.exportKg}) w.real(x);
    w.wide(v.ticks);
    w.put(v.raceMask);
}
RiverMill::View RiverMill::readView(records::Reader &r) {
    View v;
    v.definition=readSpec(r);
    auto flags=r.get();
    valid(flags<32);
    v.gate=flags&1;
    v.brake=flags&2;
    v.load=flags&4;
    v.clutch=flags&8;
    v.active=flags&16;
    for(auto p:{&v.gateLift,&v.angle,&v.speed,&v.shaftAngle,&v.upstreamKg,&v.downstreamKg,&v.transitKg,
                &v.flowKg,&v.arrivalKg,&v.loadJ,&v.headJ,&v.lossJ,&v.exportKg}) *p=r.real();
    v.ticks=r.wide();
    v.raceMask=r.get();
    checkView(v);
    return v;
}
save::Bytes RiverMill::checkpoint() const {
    records::Writer w;
    w.put(version);
    writeSpec(w,spec);
    w.wide(ticks);
    w.real(exported);
    auto data=wheel.checkpoint();
    w.data.insert(w.data.end(),data.begin(),data.end());
    records::seal(w);
    return std::move(w.data);
}
RiverMill RiverMill::restore(records::View bytes) {
    auto r=records::openChecked(bytes);
    valid(r.get()==version);
    RiverMill m(readSpec(r));
    m.ticks=r.wide();
    m.exported=r.real();
    m.wheel=Waterwheel::restore(r.rest);
    checkWheel(m.spec,m.wheel,m.exported,m.ticks);
    m.awake=!m.wheel.resting();
    checkView(m.view());
    return m;
}
} // namespace clearing::shared
