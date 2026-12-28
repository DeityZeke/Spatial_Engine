#include "waterwheel.hpp"

namespace spatial {
using records::valid;
namespace {
constexpr double gravity=9.81;
Winch mount(Winch w,PaddleRotor p,bool linked) {
    if(linked) w.inputInertia+=p.inertia;
    return w;
}
}

Waterwheel::Waterwheel(Sluice g,PaddleRotor p,bool linked,Winch w)
    :assembly(g,mount(w,p,linked)),rotor(p),coupled(linked) {
    valid(!g.seconds() && !g.ledger().headLossJ);
    validate();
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
double Waterwheel::mechanicalLoss() const {
    auto &q=assembly.ledger();
    return q.impactJ+q.brakeJ+spin.bearingHeat+spin.brakeHeat;
}
double Waterwheel::residual() const {
    return std::abs(gate().residual())+std::abs(assembly.residual())+
           std::abs(spin.residual(rotor.inertia));
}
bool Waterwheel::resting() const {
    if(speed() || gate().rate()) return false;
    // A stored interval torque never drives the next interval.
    auto idle=assembly;
    if(coupled) idle.setDrive(0,brake);
    return idle.resting();
}
void Waterwheel::validate() const {
    valid(rotor.radius>=.05 && rotor.radius<=1 && rotor.inertia>=.05 && rotor.inertia<=40 &&
          rotor.intercept>0 && rotor.intercept<=1);
    if(coupled) {
        valid(!gate().drive().force && assembly.winch().inputInertia>rotor.inertia &&
              spin==mechanics::Motion{} && assembly.brakeTorque()==brake);
    } else {
        valid(!assembly.inputTorque() && !assembly.brakeTorque() && spin.time==gate().seconds());
        (void)mechanics::evolve(spin,rotor.inertia,{},spin.time);
    }
    valid(residual()<1e-7*(1+supplied()+returned()) &&
          shaftWork()<=.5*rotor.intercept*gate().ledger().headLossJ+1e-7);
}
void Waterwheel::interval(double dt,WheelStep &out) {
    // Solve torque against the accepted mass and mean rim travel of this
    // same interval. Every trial starts from the same unmodified state.
    auto initial=angle();
    auto head=gate().level(0)-gate().level(1);
    auto startWork=shaftWork(),startLoad=delivery();
    double t=0,kg=0;
    auto drive=assembly;
    // An independent gate does not react to the wheel. Compute its
    // accepted transfer once and reuse it for all torque trials.
    if(!coupled) kg=drive.advance(dt).signedKg;
    for(int i=0;i<20;++i) {
        ++out.evaluations;
        auto motion=spin;
        if(coupled) {
            drive=assembly;
            drive.setDrive(-t,brake);
            kg=drive.advance(dt).signedKg;
        } else
            motion=mechanics::evolve(spin,rotor.inertia,{t,brake,load,.12,.08},drive.body().seconds());
        double turn=(coupled?-drive.angle():motion.radians)-initial;
        double end=drive.body().level(0)-drive.body().level(1);
        double u=std::sqrt(gravity*(std::abs(head)+std::abs(end)));
        double rim=turn*rotor.radius/dt;
        double slip=std::max(0.,u-(kg<0?-rim:rim));
        double trial=rotor.intercept*kg/dt*rotor.radius*slip;
        if(std::abs(t-trial)>1e-9 || (!kg && t)) {
            if(std::abs(trial)>1000) break;
            t=trial;
            continue;
        }
        // Net shaft work = intercepted mass * rim * (jet - rim).
        // Its maximum is at half jet speed. Reverse travel can return
        // energy to the stream. Uncaptured and returned work dissipates.
        double available=.5*std::abs(kg)*u*u;
        valid(t*turn<=.5*rotor.intercept*available+1e-9);
        assembly=drive;
        spin=motion;
        out.kg+=kg;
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
    interval(dt*.5,out);
    interval(dt*.5,out);
}
WheelStep Waterwheel::advance(double dt) {
    valid(dt>=1e-8 && dt<=1);
    WheelStep step{dt};
    if(resting()) {
        // Keep the shaft clock synchronized during quiet intervals.
        auto idle=assembly;
        if(coupled) idle.setDrive(0,brake);
        idle.advance(dt);
        assembly=idle;
        if(!coupled) spin.time=gate().seconds();
        return step;
    }
    auto next=*this;
    int n=int(std::ceil(dt*240));
    for(int i=0;i<n;++i) next.interval(dt/n,step);
    next.validate();
    *this=next;
    return step;
}
save::Bytes Waterwheel::checkpoint() const {
    records::Writer w;
    w.put(0x31485757); // WWH1
    w.put(coupled);
    for(double x:{rotor.radius,rotor.inertia,rotor.intercept,load,brake,spin.time,spin.radians,
                  spin.omega,spin.supplied,spin.returned,spin.useful,spin.brakeHeat,spin.bearingHeat})
        w.real(x);
    auto data=assembly.checkpoint();
    w.data.insert(w.data.end(),data.begin(),data.end());
    w.put(records::checksum(w.data));
    return w.data;
}
Waterwheel Waterwheel::restore(records::View data) {
    valid(data.size()>=4 && records::checksum(data.first(data.size()-4))==records::Reader{data.last(4)}.get());
    records::Reader r{data.first(data.size()-4)};
    valid(r.get()==0x31485757);
    auto link=r.get();
    valid(link<=1);
    Waterwheel w(Sluice{},PaddleRotor{r.real(),r.real(),r.real()},link);
    double l=r.real(),b=r.real();
    w.resist(l,b);
    w.spin={r.real(),r.real(),r.real(),r.real(),r.real(),r.real(),r.real(),r.real()};
    w.assembly=WinchGate::restore(r.rest);
    w.validate();
    return w;
}
} // namespace spatial
