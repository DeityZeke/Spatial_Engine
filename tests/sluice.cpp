#include "sluice.hpp"
#include <random>
#include <source_location>
#include <string>

namespace {
using namespace spatial;
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok) throw std::runtime_error("sluice line "+std::to_string(loc.line()));
}
void reject(auto fn) {
    try {fn();} catch(const std::invalid_argument &) {return;}
    check(false);
}
Liquid batch(double kg,double c) {return {kg,kg*WaterPool::specificHeat*c};}

void pressure() {
    Sluice stuck({}, {27});
    check(std::abs(stuck.normal()-735.75)<1e-10);
    check(stuck.resting() && stuck.advance(1).retained && !stuck.ledger().grossKg);
    stuck.configure({28});
    double acc=(8*9.81-.08*735.75)/48,dt=1./240;
    stuck.advance(dt);
    check(std::abs(stuck.speed()-dt*acc)<1e-12);
    check(std::abs(stuck.lift()-.5*dt*dt*acc)<1e-12 && stuck.rate()>0);

    // Same sub-threshold counterweight. A crack lets water flow, reducing
    // guide pressure until static friction can no longer hold the blade.
    Sluice crack({}, {27},.02);
    check(!crack.resting() && !crack.advance().retained);
    check(!crack.speed() && crack.lift()==.02 && crack.ledger().grossKg>0);
    for(int n=0;n<240 && !crack.speed();++n) crack.advance();
    check(crack.speed()>0 && crack.normal()*.1<crack.thrust());
    double criticalHead=2*7/(.1*1000*.25*(1-2*.02));
    double release=(std::sqrt(.6)-std::sqrt(criticalHead))/(.62*.25*.02*std::sqrt(2*9.81));
    check(crack.seconds()>release && crack.seconds()<=release+1./240+1./60);

    // One dry side. Only the wet portion of the opening passes fluid.
    SluiceSetup p{batch(120,25),{}};
    Sluice free(p,{20},.3);
    double jet=1000*.62*.25*(2./3)*std::sqrt(2*9.81)*std::pow(.12,1.5);
    check(std::abs(free.rate()-jet)<1e-10 && !free.normal());
    free.swap();
    check(std::abs(free.rate()+jet)<1e-10);
    for(int i=0;i<12;++i) free.advance(1);
    check(free.resting() && std::abs(free.water(0).kg-60)<1e-8);
    Sluice dry({{},{}});
    dry.advance(1);
    check(dry.lift()==.3 && !dry.ledger().grossKg && dry.resting());
}

void prescribed() {
    // With smooth guides, lift follows a prescribed parabola until the
    // inelastic top stop. For a submerged aperture sqrt(head) decreases
    // linearly with the time integral of lift. No numerical flow oracle.
    SluiceSetup p{batch(800,60),batch(400,5)};
    p.grip=p.slide=0;
    double acc=8*9.81/48,hit=std::sqrt(2*.3/acc);
    for(int hz:{1,60,960}) {
        Sluice gate(p);
        unsigned impacts=0;
        for(int n=1;n<=4*hz;++n) {
            auto step=gate.advance(1./hz);
            impacts+=step.impacts;
            double t=double(n)/hz,h=std::min(t,hit);
            double lift=.5*acc*h*h;
            double dose=lift*h/3+.30*(t-h);
            double root=std::max(0.,std::sqrt(.4)-.25*.62*std::sqrt(2*9.81)*dose);
            check(std::abs(gate.lift()-lift)<1e-11);
            check(std::abs(gate.level(0)-.6-.5*root*root)<1e-10);
            check(std::abs(gate.residual())<1e-8);
        }
        check(impacts==1 && gate.resting() && !gate.ledger().frictionJ);
        check(std::abs(gate.ledger().stopJ-8*9.81*.3)<1e-10);
        check(std::abs(gate.ledger().headLossJ-392.4)<1e-8);
        check(std::abs(gate.water(1).joules-batch(400,5).joules-batch(200,60).joules)<1e-5);
    }
}

void obstruction() {
    Sluice gate({}, {10,0,.1},.3);
    auto q=gate.advance(1);
    check(q.impacts==1 && q.stopImpulse>0 && gate.lift()==.1 && gate.rate()>0);
    auto water=gate.water(0);
    gate.swap();
    check(gate.normal()<0 && gate.rate()<0 && gate.water(1).kg==water.kg);
    check(gate.advance().signedKg<0 && gate.lift()==.1);
    gate.configure({10});
    check(gate.advance(1).impacts==1 && !gate.rate() && !gate.lift());
    auto before=gate.water(0);
    check(gate.advance().retained && gate.water(0).kg==before.kg && std::abs(gate.residual())<1e-8);
    gate.configure({40});
    gate.advance(.1);
    check(gate.speed()>0);
    gate.configure({10,-200});
    auto resumed=Sluice::restore(gate.checkpoint());
    check(gate.advance(.25).impacts==1);
    resumed.advance(.25);
    check(gate.checkpoint()==resumed.checkpoint() && gate.resting());
}

void geared() {
    Winch gear{18,54,.1,.01,.05};
    SluiceSetup smooth;
    smooth.grip=smooth.slide=0;
    // Solve independently at the input coordinate. The falling weights
    // contribute J=m*(r/3)^2 and the output wheel contributes J/9.
    WinchGate a(Sluice(smooth,{10}),gear);
    a.setDrive(5);
    double alpha=(5-98.1/30)/(.01+.05/9+30./900);
    a.advance(.25);
    check(std::abs(a.speed()-alpha*.25)<1e-10);
    check(std::abs(a.angle()-alpha*.25*.25/2)<1e-10);
    check(std::abs(a.outputAngle()+a.angle()/3)<1e-10);
    auto &w=a.ledger();
    auto &g=a.body();
    check(std::abs(w.suppliedJ-5*a.angle())<1e-10);
    check(std::abs(w.rackJ-(98.1*g.lift()+15*g.speed()*g.speed()))<1e-10);
    auto before=a.checkpoint();
    reject([&]{a.advance(-1);});
    reject([&]{a.setDrive(1,-1);});
    reject([&]{a.configure({10,0,.2});});
    reject([&]{WinchGate bad(g,gear);});
    reject([&]{WinchGate bad(Sluice{},Winch{0});});
    check(before==a.checkpoint());
    a.setDrive(1,8);
    a.advance(.25);
    check(!a.speed() && w.brakeJ>0 && !a.resting()); // water still flows
    a.setDrive(1);
    a.advance(.6);
    check(!a.angle() && w.returnedJ>0 && w.impactJ>0 && a.resting());
    check(std::abs(a.residual())+std::abs(g.residual())<1e-9);
    auto equal=gear;
    equal.gear=18;
    WinchGate direct(Sluice({},{10}),equal),lift(Sluice({},{10}),gear);
    check(std::abs(lift.liftThreshold()-171.675/30)<1e-10);
    check(std::abs(direct.liftThreshold()-3*lift.liftThreshold())<1e-10);
    direct.setDrive(6);
    lift.setDrive(6);
    check(direct.advance(1).retained && !direct.ledger().suppliedJ);
    lift.advance(1);
    check(lift.body().lift()>0 && lift.liftThreshold()<5.7225);
    std::mt19937 random(511);
    for(int i=0;i<2400;++i) {
        if(i%19==0) lift.setDrive(int(random()%21)-10,random()%4);
        if(i%73==0) lift.swap();
        auto copy=WinchGate::restore(lift.checkpoint());
        lift.advance();
        copy.advance();
        check(lift.checkpoint()==copy.checkpoint());
        check(std::abs(lift.residual())+std::abs(lift.body().residual())<1e-7);
    }
    before.back()^=1;
    reject([&]{WinchGate::restore(before);});
}

void rejectionAndReplay() {
    SluiceSetup p{batch(900,5),batch(40,60)};
    Sluice gate(p);
    auto bytes=gate.checkpoint();
    reject([&]{gate.configure({28,0,.1});});
    reject([&]{gate.configure({-10});});
    reject([&]{gate.advance(2);});
    reject([&]{gate.advance(std::nan(""));});
    check(gate.checkpoint()==bytes);
    bytes.back()^=1;
    reject([&]{Sluice::restore(bytes);});
    reject([&]{Sluice::restore({});});
    // A correct checksum does not excuse a forged energy ledger.
    records::Writer forged;
    forged.data.assign(bytes.begin(),bytes.end()-4);
    std::fill_n(forged.data.begin()+4+18*8,8,0);
    forged.put(records::checksum(forged.data));
    reject([&]{Sluice::restore(forged.data);});

    // Inserting a pin precisely on an approaching edge would require
    // an impact at zero elapsed time. Reject it before accepting the pin.
    Sluice closing({}, {10},.3);
    closing.advance();
    check(closing.speed()<0);
    auto moving=closing.checkpoint();
    reject([&]{closing.configure({10,0,closing.lift()});});
    check(closing.checkpoint()==moving);
    // The mirrored state at the upper stop is invalid even if its energy
    // ledger includes the exact kinetic energy of the attempted motion.
    Sluice upper({}, {},.3);
    auto atTop=upper.checkpoint();
    records::Writer outward;
    outward.data.assign(atTop.begin(),atTop.begin()+4+16*8);
    outward.real(1); // +1 m/s, in the direction of increasing lift
    outward.real(0);
    outward.real(upper.energy()+24);
    for(int n=0;n<6;++n) outward.real(0);
    outward.put(records::checksum(outward.data));
    reject([&]{Sluice::restore(outward.data);});
    std::mt19937 rng(281);
    auto copy=gate;
    for(int i=0;i<8000;++i) {
        if(i%23==0) {
            SluiceDrive d{10.+rng()%31,double(int(rng()%201)-100)};
            gate.configure(d);
            copy.configure(d);
        }
        if(i%13==0) {gate.swap();copy.swap();}
        if(i%79==0) copy=Sluice::restore(copy.checkpoint());
        auto before=gate.water(0).kg;
        auto q=gate.advance();
        copy.advance();
        check(std::abs(before-gate.water(0).kg-q.signedKg)<1e-9);
        check(std::abs(gate.water(0).kg+gate.water(1).kg-940)<1e-8);
        check(std::abs(gate.water(0).joules+gate.water(1).joules-p.left.joules-p.right.joules)<1e-4);
        check(std::abs(gate.residual())<1e-7);
    }
    check(gate.checkpoint()==copy.checkpoint());
}
}

int main() {
    geared();
    pressure();
    prescribed();
    obstruction();
    rejectionAndReplay();
}
