#pragma once
#include "clearing.hpp"
#include "waterwheel.hpp"

namespace clearing {
class WheelLab {
    unsigned kit;
    Waterwheel wheel;
    WheelStep last{};
    bool gauges{};
public:
    explicit WheelLab(unsigned trial=2);
    const char *name() const;
    const Waterwheel &body() const {return wheel;}
    const WheelStep &step() const {return last;}
    bool resting() const {return wheel.resting();}
    bool showEnergy() const {return gauges;}
    void advance(double dt=1./60) {last=wheel.advance(dt);}
    const char *key(int);
    Scene scene(Style,bool) const;
    save::Bytes checkpoint() const;
    static WheelLab restore(records::View);
};
}
