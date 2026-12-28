#include "sluice_lab.hpp"
#include <numbers>

namespace clearing {
namespace {
constexpr double pinHeight=.10;
constexpr double rackRadius=.32/std::numbers::pi;
const mechanics::GearPair &gearSet(bool reduced) {
    auto make=[](unsigned teeth) {
        auto wheel=[](unsigned id,unsigned count,double x) {
            mechanics::Mount m{id,{{x,1.442,-.56}},1,3,.68,.015,7870,
                                  {{{2,.04,.065},{3,.24,.065}}}};
            return mechanics::Gear{m,4,3,count,.008,-.212,.036,2600};
        };
        // Preserve the bearing centres and clear the gate rack for both pairs.
        return mechanics::GearPair(wheel(1,72-teeth,rackRadius-.004*72),
                                   wheel(2,teeth,rackRadius),.07);
    };
    static const auto equal=make(36),triple=make(54);
    return reduced?triple:equal;
}
std::variant<Sluice,WinchGate> fixture(unsigned trial) {
    records::valid(trial>=1 && trial<=9);
    SluiceSetup tanks;
    SluiceDrive drive;
    double lift=0;
    switch(trial) {
    case 2: drive.counterKg=27;break;
    case 3: drive.counterKg=27;lift=.02;break;
    case 4: drive.counterKg=10;lift=tanks.travel;drive.stop=pinHeight;break;
    case 5: std::swap(tanks.left,tanks.right);break;
    case 6: tanks.left=tanks.right={};break;
    case 7: case 8: case 9: {
        auto &p=gearSet(trial!=7);
        Winch train{p.driver().teeth,p.driven().teeth,rackRadius,
                    p.shapeA().rotor.inertia,p.shapeB().rotor.inertia};
        WinchGate g(Sluice(tanks,{10},trial==9?.02:0.),train);
        g.setDrive(trial==9?5.7:6.);
        return g;
    }
    }
    return Sluice(tanks,drive,lift);
}
}
SluiceLab::SluiceLab(unsigned trial):kit(trial),rig(fixture(trial)) {}
const mechanics::GearPair &SluiceLab::gears() const {return gearSet(kit!=7);}
const char *SluiceLab::name() const {
    constexpr const char *names[]={"Lift","Held","Seep","Jam","Reverse","Dry","1 to 1","3 to 1","Seep 3 to 1"};
    return names[kit-1];
}
const char *SluiceLab::key(int k) {
    if(k>='1' && k<='9') {
        *this=SluiceLab(k-'0');
        if(kit==2) return "P  Run   /   D  Add 1 kg";
        if(kit==4) return "P  Run   /   B  Remove pin";
        if(kit>=7) return "P  Run   /   V  Inspect drive";
        return "Fresh gate   /   P  Run";
    }
    if(auto *drive=std::get_if<WinchGate>(&rig)) {
        auto t=drive->inputTorque(),b=drive->brakeTorque();
        switch(k) {
        case 'Q': case 'E': t=std::clamp(std::round(t*10+(k=='Q'?-1:1))/10.,-20.,20.);break;
        case 'X': t=0;break;
        case 'F': b=b?0:12;break;
        case 'Z': t=-t;break;
        default:break;
        }
        if(k=='Q'||k=='E'||k=='X'||k=='F'||k=='Z') {
            drive->setDrive(t,b);
            return nullptr;
        }
    }
    auto &gate=body();
    auto load=gate.drive();
    switch(k) {
    case 'A': case 'D': load.counterKg=std::clamp(load.counterKg+(k=='A'?-1:1),1.,40.);break;
    case ' ': load.counterKg=load.counterKg>gate.setup().bladeKg?10:28;break;
    case 'Q': case 'E': load.force=std::clamp(load.force+(k=='Q'?-20:20),-200.,200.);break;
    case 'X': load.force=0;break;
    case 'B':
        if(!load.stop && (gate.lift()<pinHeight || (gate.lift()==pinHeight && gate.speed()<0)))
            return "Lift past 10 cm to fit the pin";
        load.stop=load.stop?0:pinHeight;
        break;
    case 'R': std::visit([](auto &g){g.swap();},rig);return "Tanks exchanged";
    case 'G': gauges=!gauges;return nullptr;
    default:return nullptr;
    }
    std::visit([&](auto &g){g.configure(load);},rig);
    return nullptr;
}
save::Bytes SluiceLab::checkpoint() const {
    records::Writer w;
    w.put(0x314c4753); // SGL1
    w.put(kit);
    auto data=std::visit([](auto &g){return g.checkpoint();},rig);
    w.data.insert(w.data.end(),data.begin(),data.end());
    w.put(records::checksum(w.data));
    return std::move(w.data);
}
SluiceLab SluiceLab::restore(records::View data) {
    using records::valid;
    valid(data.size()>=4 && records::checksum(data.first(data.size()-4))==records::Reader{data.last(4)}.get());
    records::Reader r{data.first(data.size()-4)};
    valid(r.get()==0x314c4753);
    SluiceLab lab(r.get());
    auto start=lab.body().energy();
    auto a=lab.body().setup();
    if(auto ref=lab.shaft()) {
        auto w=WinchGate::restore(r.rest);
        auto t=w.inputTorque()*10;
        valid(ref->winch()==w.winch() && std::abs(t)<=200 && t==std::round(t) &&
              (w.brakeTorque()==0 || w.brakeTorque()==12) && !w.body().drive().force);
        lab.rig=w;
    } else lab.rig=Sluice::restore(r.rest);
    auto &loaded=lab.body();
    auto &b=loaded.setup();
    valid(a.bladeKg==b.bladeKg && a.width==b.width && a.area==b.area && a.height==b.height &&
          a.travel==b.travel && a.grip==b.grip && a.slide==b.slide && a.coefficient==b.coefficient);
    valid(std::abs(b.left.kg+b.right.kg-(a.left.kg+a.right.kg))<1e-7);
    for(auto liquid:{b.left,b.right}) valid(std::abs(liquid.joules-liquid.kg*15*WaterPool::specificHeat)<.02);
    auto &d=loaded.drive();
    valid(d.counterKg>=1 && d.counterKg<=40 && d.counterKg==std::round(d.counterKg) &&
          std::abs(d.force)<=200 && std::fmod(d.force,20.)==0 && (d.stop==0 || d.stop==pinHeight));
    auto &q=loaded.ledger();
    auto error=start+q.externalJ-loaded.energy()-q.frictionJ-q.stopJ-q.headLossJ;
    valid(std::abs(error)<1e-8*(1+start+std::abs(q.externalJ)));
    return lab;
}
}
