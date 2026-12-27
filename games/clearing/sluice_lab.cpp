#include "sluice_lab.hpp"

namespace clearing {
namespace {
constexpr double pinHeight=.10;
Sluice fixture(unsigned trial) {
    records::valid(trial>=1 && trial<=6);
    SluiceSetup tanks;
    SluiceDrive drive;
    double lift=0;
    switch(trial) {
    case 2: drive.counterKg=27;break;
    case 3: drive.counterKg=27;lift=.02;break;
    case 4: drive.counterKg=10;lift=tanks.travel;drive.stop=pinHeight;break;
    case 5: std::swap(tanks.left,tanks.right);break;
    case 6: tanks.left=tanks.right={};break;
    }
    return Sluice(tanks,drive,lift);
}
}
SluiceLab::SluiceLab(unsigned trial):kit(trial),gate(fixture(trial)) {}
const char *SluiceLab::name() const {
    constexpr const char *names[]={"Lift","Held","Seep","Jam","Reverse","Dry"};
    return names[kit-1];
}
const char *SluiceLab::key(int k) {
    if(k>='1' && k<='6') {
        *this=SluiceLab(k-'0');
        if(kit==2) return "P  Run   /   D  Add 1 kg";
        if(kit==4) return "P  Run   /   B  Remove pin";
        return "Fresh gate   /   P  Run";
    }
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
    case 'R': gate.swap();return "Tanks exchanged";
    case 'G': gauges=!gauges;return nullptr;
    default:return nullptr;
    }
    gate.configure(load);
    return nullptr;
}
save::Bytes SluiceLab::checkpoint() const {
    records::Writer w;
    w.put(0x314c4753); // SGL1
    w.put(kit);
    auto data=gate.checkpoint();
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
    auto loaded=Sluice::restore(r.rest);
    auto &a=lab.gate.setup(),&b=loaded.setup();
    valid(a.bladeKg==b.bladeKg && a.width==b.width && a.area==b.area && a.height==b.height &&
          a.travel==b.travel && a.grip==b.grip && a.slide==b.slide && a.coefficient==b.coefficient);
    valid(std::abs(b.left.kg+b.right.kg-(a.left.kg+a.right.kg))<1e-7);
    for(auto liquid:{b.left,b.right}) valid(std::abs(liquid.joules-liquid.kg*15*WaterPool::specificHeat)<.02);
    auto &d=loaded.drive();
    valid(d.counterKg>=1 && d.counterKg<=40 && d.counterKg==std::round(d.counterKg) &&
          std::abs(d.force)<=200 && std::fmod(d.force,20.)==0 && (d.stop==0 || d.stop==pinHeight));
    auto &q=loaded.ledger();
    auto error=lab.gate.energy()+q.externalJ-loaded.energy()-q.frictionJ-q.stopJ-q.headLossJ;
    valid(std::abs(error)<1e-8*(1+lab.gate.energy()+std::abs(q.externalJ)));
    lab.gate=std::move(loaded);
    return lab;
}
}
