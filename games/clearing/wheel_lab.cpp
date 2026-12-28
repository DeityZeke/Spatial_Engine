#include "wheel_lab.hpp"
#include <numbers>

namespace clearing {
namespace {
Waterwheel fixture(unsigned trial,Race race) {
    records::valid(trial>=1 && trial<=9);
    SluiceSetup s;
    s.area=1.5;s.travel=.14;s.width=.15;
    auto water=[](double kg){return Liquid{kg,kg*WaterPool::specificHeat*15};};
    s.left=water(1200);s.right=water(300);
    if(trial==4) std::swap(s.left,s.right);
    bool linked=trial>=6;
    double gap=trial==5 || trial==6?0.:s.travel;
    // 6 starts sealed and is pulled open by its counterweight. The
    // closing torque then follows the admitted flow in either direction.
    double kg=trial==8?20:trial==9?25:linked?32:20;
    Waterwheel w(Sluice(s,{kg,linked?0.:trial==5?-200.:200.},gap),
                 {},linked,Winch{20,20,.32/std::numbers::pi},race);
    w.resist(linked || trial==1?0:9,trial==3?70:0);
    return w;
}
}
WheelLab::WheelLab(unsigned trial,Race race):kit(trial),wheel(fixture(trial,race)) {}
const char *WheelLab::name() const {
    constexpr const char *names[]={"Coast","Load","Brake","Reverse","Shut",
                                   "Self start","Open start","Balanced","Light"};
    return names[kit-1];
}
const char *WheelLab::key(int k) {
    if(k>='1' && k<='9') {
        *this=WheelLab(k-'0',wheel.channel());
        return "P  Run";
    }
    auto d=wheel.gate().drive();
    switch(k) {
    case 'A':case 'D': {
        double amount=k=='A'?-1.:1.;
        if(wheel.linked()) {
            d.counterKg=std::clamp(d.counterKg+amount,10.,50.);
            wheel.configure(d);
        } else wheel.resist(std::clamp(wheel.resistance()+amount,0.,60.),wheel.braking());
        break;
    }
    case ' ':
        if(wheel.linked()) return "Gate driven by wheel   /   A D  Weight";
        d.force=-d.force;
        wheel.configure(d);
        break;
    case 'C': {
        auto [slots,hz]=wheel.channel();
        unsigned next=!slots?hz/4:slots==hz/4?3*hz/4:slots==3*hz/4?3*hz/2:0;
        *this=WheelLab(kit,{next,next?hz:240});
        return "Trial reset   /   P  Run";
    }
    case 'R':
        if(wheel.transit().water.kg) return "Drain channel before exchanging tanks";
        wheel.swap();break;
    case 'F':wheel.resist(wheel.resistance(),wheel.braking()?0:70);break;
    case 'G':gauges=!gauges;return nullptr;
    default:return nullptr;
    }
    last={};
    return nullptr;
}
save::Bytes WheelLab::checkpoint() const {
    records::Writer w;
    w.put(0x314c5757); // WWL1
    w.put(kit);
    auto data=wheel.checkpoint();
    w.data.insert(w.data.end(),data.begin(),data.end());
    w.put(records::checksum(w.data));
    return w.data;
}
WheelLab WheelLab::restore(records::View data) {
    using records::valid;
    valid(data.size()>=4 && records::checksum(data.first(data.size()-4))==records::Reader{data.last(4)}.get());
    records::Reader r{data.first(data.size()-4)};
    valid(r.get()==0x314c5757);
    WheelLab lab(r.get());
    auto w=Waterwheel::restore(r.rest);
    auto [slots,hz]=w.channel();
    valid(hz==240 && (!slots || slots==60 || slots==180 || slots==360));
    auto &ref=lab.body();
    valid(w.linked()==ref.linked() && w.paddles()==ref.paddles() && w.train().winch()==ref.train().winch());
    auto &g=w.gate();
    auto &a=g.setup(),&b=ref.gate().setup();
    valid(a.bladeKg==b.bladeKg && a.width==b.width && a.area==b.area && a.height==b.height &&
          a.travel==b.travel && a.grip==b.grip && a.slide==b.slide && a.coefficient==b.coefficient);
    valid(std::abs(a.left.kg+a.right.kg-1500)<1e-7);
    for(auto liquid:{a.left,a.right})
        valid(std::abs(liquid.joules-liquid.kg*15*WaterPool::specificHeat)<.02);
    auto &d=g.drive();
    valid(!d.stop && (w.braking()==0 || w.braking()==70) &&
          w.resistance()<=60 && w.resistance()==std::round(w.resistance()));
    if(w.linked()) valid(d.counterKg>=10 && d.counterKg<=50 && d.counterKg==std::round(d.counterKg));
    else valid(d.counterKg==20 && std::abs(d.force)==200);
    auto &q=g.ledger();
    valid(std::abs(ref.gate().energy()+q.externalJ-g.energy()-q.frictionJ-q.stopJ-q.headLossJ)
          <1e-8*(1+g.energy()+std::abs(q.externalJ)));
    lab.wheel=w;
    return lab;
}
} // namespace clearing
