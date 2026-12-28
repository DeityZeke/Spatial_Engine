#pragma once
#include "clearing.hpp"
#include "sluice.hpp"
#include "gears.hpp"
#include <variant>

namespace clearing {
class SluiceLab {
    unsigned kit;
    std::variant<Sluice,WinchGate> rig;
    bool gauges{};
public:
    explicit SluiceLab(unsigned trial=1);
    const char *name() const;
    const WinchGate *shaft() const {return std::get_if<WinchGate>(&rig);}
    const mechanics::GearPair &gears() const;
    const Sluice &body() const {return shaft()?shaft()->body():std::get<Sluice>(rig);}
    bool resting() const {return shaft()?shaft()->resting():body().resting();}
    bool showEnergy() const {return gauges;}
    void advance(double dt=1./60) {std::visit([=](auto &g){g.advance(dt);},rig);}
    const char *key(int);
    Scene scene(Style,bool) const;
    save::Bytes checkpoint() const;
    static SluiceLab restore(records::View);
};
}
