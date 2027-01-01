#include "waterwheel.hpp"

namespace spatial {
using records::valid;
namespace {
constexpr double gravity=9.81;
void checkRace(Race c) {
    valid((c.hz==240 || (c.slots && c.hz==960)) && c.slots<=2*c.hz);
}
Winch mount(Winch w,PaddleRotor p,bool linked,Flyweights f) {
    if(linked) w.inputInertia+=p.inertia;
    // Radial kinetic energy is already part of the gate coordinate.
    w.outputInertia+=f.kg*f.slope*f.slope*w.radius*w.radius;
    return w;
}
}

Waterwheel::Waterwheel(Sluice g,PaddleRotor p,bool linked,Winch w,Race c,Flyweights f)
    :assembly(g,mount(w,p,linked,f)),rotor(p),coupled(linked),weights(f),race(c) {
    valid(!g.seconds() && !g.ledger().headLossJ);
    valid(!governed() || g.lift()==g.setup().travel);
    checkRace(c);
    validate();
}
double Waterwheel::inertiaAt(double lift) const {
    if(!governed()) return rotor.inertia;
    double r=radiusAt(lift);
    return rotor.inertia+weights.kg*r*r;
}
double Waterwheel::springEnergy() const {
    double x=gate().setup().travel-gate().lift();
    return governed()?.5*weights.spring*x*x:0;
}
double Waterwheel::governorWork() const {
    auto &a=assembly.ledger();
    return governed()?a.suppliedJ-a.returnedJ+springEnergy():0;
}
void Waterwheel::obstruct(bool block) {
    valid(governed());
    jammed=block;
    assembly.setDrive(assembly.inputTorque(),block?300:0);
}
// Operator split. First move the sliders at fixed angular momentum L.
// Use the secant of L²/(2 I) + spring potential so gate work exactly
// matches the change of stored energy even for finite radial travel.
bool Waterwheel::regulate(double dt,WinchGate &drive,double &kg,WheelStep &out) const {
    double start=gate().lift(),end=start;
    double scale=drive.winch().radiansPerMetre();
    for(int i=0;i<16;++i) {
        ++out.governorTrials;
        double r=.5*(radiusAt(start)+radiusAt(end));
        double closing=weights.kg*weights.slope*r*spin.omega*spin.omega*inertia()/inertiaAt(end);
        double opening=weights.spring*(gate().setup().travel-.5*(start+end));
        drive=assembly;
        drive.setDrive((opening-closing)/scale,jammed?300:0);
        kg=drive.advance(dt).signedKg;
        double accepted=drive.body().lift();
        if(std::abs(accepted-end)<1e-12) return true;
        end=accepted;
    }
    return false;
}
void Waterwheel::swap() {
    // Exchanging tanks would invalidate the reserved receiving elevations.
    valid(!pending.water.kg);
    assembly.swap();
}
const RacePacket &Waterwheel::packet(unsigned slot) const {
    valid(slot<race.slots);
    static constexpr RacePacket dry{};
    if(line.empty()) return dry;
    return line[(first+slot)%race.slots];
}
Liquid Waterwheel::tank(unsigned side) const {
    auto b=gate().water(side);
    if(side==receiver && pending.water.kg) {
        b.kg-=pending.water.kg;
        b.joules-=pending.water.joules;
        valid(b.kg>=-1e-8 && b.joules>=-.01 &&
              b.joules<=b.kg*WaterPool::specificHeat*WaterPool::boilingC+.01);
        b.kg=std::max(0.,b.kg);
        b.joules=std::clamp(b.joules,0.,b.kg*WaterPool::specificHeat*WaterPool::boilingC);
    }
    return b;
}
Liquid Waterwheel::withdraw(unsigned side,double kg) {
    valid(side<=1 && !pending.water.kg && kg>0 && kg<=gate().water(side).kg);
    auto next=*this;
    auto &s=next.assembly.gate;
    auto &pool=side?s.basin.right:s.basin.left;
    double prior=s.energy();
    auto liquid=pool.take(kg);
    valid(pool.kg<gate().water(side).kg);
    // Store the change in column potential at the installation boundary.
    // The transferred Liquid carries its own sensible energy.
    s.account.externalJ+=s.energy()-prior;
    s.validate();
    next.validate();
    *this=std::move(next);
    return liquid;
}
double Waterwheel::storedInRace() const {
    double m=pending.water.kg;
    return pending.headJ+gravity*m*(gate().level(receiver)-.5*m/(1000*gate().setup().area));
}
void Waterwheel::inventory() {
    pending={};
    if(line.empty()) return;
    // Sum in arrival order so checkpoint rotation cannot change the audit.
    auto entries=std::span(line);
    for(auto part:{entries.subspan(first),entries.first(first)}) for(auto &p:part) {
        pending.water.kg+=p.water.kg;
        pending.water.joules+=p.water.joules;
        pending.headJ+=p.headJ;
    }
    pending.water.validate();
    if(!pending.water.kg) {
        std::vector<RacePacket>().swap(line);
        first=0;
    }
}
void Waterwheel::configure(SluiceDrive d) {
    valid(!coupled || !d.force);
    assembly.configure(d);
}
void Waterwheel::resist(double l,double b) {
    valid(l>=0 && l<=200 && b>=0 && b<=200 && (!coupled || !l));
    load=l;
    brake=b;
    if(coupled) assembly.setDrive(0,b);
}
void Waterwheel::link(bool engage) {
    if(engage==coupled) return;
    valid(!governed() && !load && !gate().drive().force);
    auto next=*this;
    auto &drive=next.assembly;
    auto &s=drive.gate;
    auto &w=drive.work;
    auto &m=next.spin;
    auto &c=next.clutch;
    double energy=.5*rotor.inertia*speed()*speed();
    // Each owner books the same kinetic transfer. It is internal to
    // the wheel, so exclude it from both directions of jet work.
    c.used=true;
    c.transferJ+=energy;
    if(!engage) {
        m.time=s.seconds();
        m.radians=angle();
        m.omega=speed();
        m.supplied+=energy;
        w.returnedJ+=energy;
        c.rackBiasJ+=w.rackJ;
        drive.train.inputInertia-=rotor.inertia;
    } else {
        // Input coordinates are positive upward, opposite to rotor
        // rotation. Include both the gear train and translating masses
        // in the angular impulse. No other impulse acts during locking.
        double scale=drive.train.radiansPerMetre();
        double kg=s.setup().bladeKg+s.drive().counterKg;
        double reflected=(kg+drive.train.reflectedKg())/(scale*scale);
        double slip=m.omega+drive.speed();
        double share=rotor.inertia/(reflected+rotor.inertia);
        double v=s.v-share*slip/scale;
        double heat=.5*reflected*share*slip*slip;
        double rack=.5*kg*(v*v-s.v*s.v);
        c.heatJ+=heat;
        c.rackBiasJ-=w.rackJ;
        s.v=v;
        s.account.externalJ+=rack;
        w.rackJ+=rack;
        w.impactJ+=heat;
        w.suppliedJ+=energy;
        m.returned+=energy;
        m.radians+=drive.angle();
        m.time=m.omega=0;
        drive.train.inputInertia+=rotor.inertia;
    }
    drive.setDrive(0,engage?brake:0);
    next.coupled=engage;
    s.validate();
    drive.validate();
    next.validate();
    *this=std::move(next);
}
double Waterwheel::supplied() const {
    if(!clutch.used) return coupled?assembly.ledger().suppliedJ:spin.supplied;
    return std::max(0.,assembly.ledger().suppliedJ+spin.supplied-clutch.transferJ);
}
double Waterwheel::returned() const {
    if(!clutch.used) return coupled?assembly.ledger().returnedJ:spin.returned;
    return std::max(0.,assembly.ledger().returnedJ+spin.returned-clutch.transferJ);
}
double Waterwheel::mechanicalLoss() const {
    auto &q=assembly.ledger();
    return q.impactJ+q.brakeJ+spin.bearingHeat+spin.brakeHeat;
}
double Waterwheel::residual() const {
    return std::abs(gate().residual())+std::abs(assembly.residual())+
           std::abs(spin.residual(inertia())-governorWork());
}
WinchGate Waterwheel::staticDrive() const {
    // A stored interval torque never drives the next interval.
    auto idle=assembly;
    if(coupled) idle.setDrive(0,brake);
    if(governed()) idle.setDrive(weights.spring*(gate().setup().travel-gate().lift())/
                               idle.winch().radiansPerMetre(),jammed?300:0);
    return idle;
}
bool Waterwheel::resting() const {
    return !speed() && !gate().rate() && !pending.water.kg && staticDrive().resting();
}
void Waterwheel::validate(bool fromSave) const {
    valid(rotor.radius>=.05 && rotor.radius<=1 && rotor.inertia>=.05 && rotor.inertia<=40 &&
          rotor.intercept>0 && rotor.intercept<=1);
    valid(weights==Flyweights{} || (governed() && !coupled && weights.kg<=40 &&
          weights.slope>0 && weights.slope<=2 && weights.radius>=.02 && radiusAt(0)<=1 &&
          weights.spring>=0 && weights.spring<=5000 &&
          assembly.winch().outputInertia>weights.kg*weights.slope*weights.slope*
          assembly.winch().radius*assembly.winch().radius));
    if(clutch.used) {
        auto &w=assembly.ledger();
        valid(!governed() && clutch.heatJ>=0 && clutch.heatJ<=w.impactJ &&
              std::isfinite(clutch.rackBiasJ) && clutch.transferJ>=0 &&
              clutch.transferJ<=(1+1e-12)*std::min(w.suppliedJ+spin.supplied,w.returnedJ+spin.returned));
    }
    if(coupled) {
        valid(!gate().drive().force && assembly.winch().inputInertia>rotor.inertia &&
              !spin.time && !spin.omega && (clutch.used || spin==mechanics::Motion{}) &&
              assembly.brakeTorque()==brake);
    } else {
        valid((governed() || !assembly.inputTorque()) && assembly.brakeTorque()==(jammed?300:0) &&
              spin.time==gate().seconds());
    }
    (void)mechanics::evolve(spin,inertia(),{},spin.time);
    double delivered=gate().ledger().headLossJ-pending.headJ;
    valid(residual()<1e-7*(1+supplied()+returned()) && delivered>=-1e-7 &&
          shaftWork()<=.5*rotor.intercept*delivered+1e-7);
    if(race.slots) {
        auto &g=gate();
        valid(receiver<=1 && pending.water.kg<=g.ledger().grossKg+1e-8);
        (void)tank(receiver);
        double head=g.level(1-receiver)-g.level(receiver);
        if(pending.water.kg) valid(head>=-1e-10);
        if(!fromSave) return; // live packets are checked at admission
        // Undo newer reservations to recover the head at each departure.
        double scale=1/(1000*g.setup().area);
        for(unsigned i=race.slots;i>0;--i) {
            auto &p=packet(i-1);
            auto m=p.water.kg;
            valid(p.headJ>=0 && std::abs(p.headJ-gravity*m*(head+m*scale))<1e-8*(1+p.headJ));
            if(m) {
                auto donor=g.water(1-receiver);
                valid(p.headJ>0 && donor.kg>0 && g.seconds()*race.hz+1e-6>=race.slots-i+1 &&
                      std::abs(p.water.joules-m*(donor.joules/donor.kg))<1e-8*(1+p.water.joules));
            } else valid(!p.headJ);
            head+=2*m*scale;
        }
    }
}
void Waterwheel::interval(double dt,WheelStep &out,JetSolve solve,double arriving,double energy) {
    // Solve torque against the accepted mass and mean rim travel of this
    // same interval. Every trial starts from the same unmodified state.
    auto initial=angle();
    auto head=gate().level(0)-gate().level(1);
    auto startWork=shaftWork(),startLoad=delivery();
    double t=0,kg=0;
    auto drive=assembly;
    // An independent gate does not react to the wheel. Compute its
    // accepted transfer once and reuse it for all torque trials.
    bool ready=true;
    auto start=spin;
    if(governed()) {
        ready=regulate(dt,drive,kg,out);
        start.omega*=inertia()/inertiaAt(drive.body().lift());
    } else if(!coupled) kg=drive.advance(dt).signedKg;
    double I=inertiaAt(drive.body().lift());
    if(ready && !coupled && solve==JetSolve::linear) {
        // Without a sign change, mean speed is affine in constant torque.
        // Solve that line against the jet law, then verify the actual
        // analytical arc below. Stops and reversals retain the fallback.
        double m=race.slots?arriving:kg;
        if(m && start.omega*m>=0) {
            double u=race.slots?std::sqrt(2*energy/std::abs(m)):
                std::sqrt(gravity*(std::abs(head)+std::abs(drive.body().level(0)-drive.body().level(1))));
            double gain=rotor.intercept*std::abs(m)*rotor.radius/dt;
            double z=.08*dt/I;
            double slope=dt/I*(.5-z/6+z*z/24-z*z*z/120);
            double v=std::abs(start.omega),drag=load+brake+.12;
            double mean=v-slope*(drag+.08*v);
            double push=gain*(u-rotor.radius*mean)/(1+gain*rotor.radius*slope);
            if(!v && gain*u<=drag) push=gain*u;
            t=std::copysign(std::clamp(push,0.,1000.),m);
        }
    }
    for(int i=0;ready && i<20;++i) {
        ++out.evaluations;
        auto motion=spin;
        if(coupled) {
            drive=assembly;
            drive.setDrive(-t,brake);
            kg=drive.advance(dt).signedKg;
        } else
            motion=mechanics::evolve(start,I,{t,brake,load,.12,.08},drive.body().seconds());
        double turn=coupled?assembly.angle()-drive.angle():motion.radians-initial;
        double end=drive.body().level(0)-drive.body().level(1);
        double u=std::sqrt(gravity*(std::abs(head)+std::abs(end)));
        double jet=race.slots?arriving:kg;
        if(race.slots) u=jet?std::sqrt(2*energy/std::abs(jet)):0;
        double rim=turn*rotor.radius/dt;
        double slip=std::max(0.,u-(jet<0?-rim:rim));
        double trial=rotor.intercept*jet/dt*rotor.radius*slip;
        if(std::abs(t-trial)>1e-9 || (!jet && t)) {
            if(std::abs(trial)>1000) break;
            t=trial;
            continue;
        }
        // Net shaft work = intercepted mass * rim * (jet - rim).
        // Its maximum is at half jet speed. Reverse travel can return
        // energy to the stream. Uncaptured and returned work dissipates.
        double available=race.slots?energy:.5*std::abs(kg)*u*u;
        valid(t*turn<=.5*rotor.intercept*available+1e-9);
        assembly=drive;
        spin=motion;
        out.kg+=kg;
        out.arrivedKg+=jet;
        out.headJ+=available;
        out.shaftJ+=shaftWork()-startWork;
        out.loadJ+=delivery()-startLoad;
        out.torque=t;
        ++out.intervals;
        return;
    }
    // Strong velocity coupling or a breakaway inside the interval.
    // Refine both participants together or discard the staged tick.
    valid(dt>1e-6);
    interval(dt*.5,out,solve,arriving*.5,energy*.5);
    interval(dt*.5,out,solve,arriving*.5,energy*.5);
}
void Waterwheel::transport(WheelStep &out,JetSolve solve) {
    auto incoming=packet(0);
    auto head=gate().level(0)-gate().level(1);
    WheelStep step{};
    interval(1./race.hz,step,solve,receiver?incoming.water.kg:-incoming.water.kg,incoming.headJ);
    // A newly admitted batch replaces the delivered one even if the
    // supply was cut. An empty interval must travel down the race too.
    RacePacket slot{};
    if(step.kg) {
        receiver=step.kg>0;
        auto &donor=gate().water(1-receiver);
        double m=std::abs(step.kg);
        slot.water={m,m*(donor.joules/donor.kg)};
        slot.headJ=gravity*m*(std::abs(head)-m/(1000*gate().setup().area));
        slot.water.validate();
        valid(slot.headJ>0);
        if(line.empty()) line.resize(race.slots);
    }
    if(!line.empty()) {
        line[first]=slot;
        first=(first+1)%race.slots;
    }
    out.kg+=step.kg;
    out.arrivedKg+=step.arrivedKg;
    out.headJ+=step.headJ;
    out.torque=step.torque;
    out.loadJ+=step.loadJ;
    out.shaftJ+=step.shaftJ;
    out.intervals+=step.intervals;
    out.evaluations+=step.evaluations;
    out.governorTrials+=step.governorTrials;
}
WheelStep Waterwheel::advance(double dt,JetSolve solve) {
    valid(dt>=1e-8 && dt<=1);
    if(race.slots) valid(std::abs(dt*race.hz-std::round(dt*race.hz))<1e-9);
    WheelStep step{dt};
    if(resting()) {
        // Keep the shaft clock synchronized during quiet intervals.
        auto idle=staticDrive();
        idle.advance(dt);
        assembly=idle;
        if(!coupled) spin.time=gate().seconds();
        return step;
    }
    auto next=*this;
    if(race.slots) {
        int n=int(std::round(dt*race.hz));
        for(int i=0;i<n;++i) next.transport(step,solve);
        next.inventory();
    } else {
        int n=int(std::ceil(dt*240));
        for(int i=0;i<n;++i) next.interval(dt/n,step,solve);
    }
    next.validate();
    *this=std::move(next);
    return step;
}
save::Bytes Waterwheel::checkpoint() const {
    records::Writer w;
    w.put(clutch.used?0x34485757:governed()?0x33485757:race.slots?0x32485757:0x31485757);
    w.put(coupled);
    for(double x:{rotor.radius,rotor.inertia,rotor.intercept,load,brake,spin.time,spin.radians,
                  spin.omega,spin.supplied,spin.returned,spin.useful,spin.brakeHeat,spin.bearingHeat})
        w.real(x);
    if(governed()) {
        for(double x:{weights.kg,weights.slope,weights.radius,weights.spring}) w.real(x);
        w.put(jammed);
    }
    if(clutch.used) {
        for(double x:{clutch.transferJ,clutch.heatJ,clutch.rackBiasJ}) w.real(x);
    }
    if(race.slots || governed() || clutch.used) {
        w.put(race.slots);
        w.put(race.hz);
        w.put(receiver);
        w.put(records::U32(line.size()));
        for(unsigned i=0;i<line.size();++i) {
            auto &p=packet(i);
            w.real(p.water.kg);
            w.real(p.water.joules);
            w.real(p.headJ);
        }
    }
    auto data=assembly.checkpoint();
    w.data.insert(w.data.end(),data.begin(),data.end());
    w.put(records::checksum(w.data));
    return w.data;
}
Waterwheel Waterwheel::restore(records::View data) {
    valid(data.size()>=4 && records::checksum(data.first(data.size()-4))==records::Reader{data.last(4)}.get());
    records::Reader r{data.first(data.size()-4)};
    auto version=r.get();
    valid(version==0x31485757 || version==0x32485757 || version==0x33485757 || version==0x34485757);
    auto link=r.get();
    valid(link<=1);
    Waterwheel w(Sluice{},PaddleRotor{r.real(),r.real(),r.real()},link);
    double l=r.real(),b=r.real();
    w.resist(l,b);
    w.spin={r.real(),r.real(),r.real(),r.real(),r.real(),r.real(),r.real(),r.real()};
    if(version==0x33485757) {
        w.weights={r.real(),r.real(),r.real(),r.real()};
        auto jam=r.get();
        valid(!link && w.governed() && jam<=1);
        w.jammed=jam;
    }
    if(version==0x34485757) w.clutch={r.real(),r.real(),r.real(),true};
    if(version!=0x31485757) {
        w.race={r.get(),r.get()};
        checkRace(w.race);
        w.receiver=r.get();
        valid(w.receiver<=1 && (w.race.slots || !w.receiver));
        auto count=r.get();
        valid((w.race.slots || w.governed() || w.clutch.used) && (!count || count==w.race.slots));
        w.line.resize(count);
        for(auto &p:w.line) {
            p={{r.real(),r.real()},r.real()};
            p.water.validate();
        }
        w.inventory();
        valid(count==w.line.size());
    }
    w.assembly=WinchGate::restore(r.rest);
    w.validate(true);
    return w;
}
} // namespace spatial
