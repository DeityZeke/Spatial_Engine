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
    explicit WheelLab(unsigned trial=2,Race={});
    const char *name() const;
    bool governorLab() const {return kit>=10;}
    const Waterwheel &body() const {return wheel;}
    const WheelStep &step() const {return last;}
    double arrivalRate() const {
        if(last.seconds) return last.arrivedKg/last.seconds;
        auto [slots,hz]=wheel.channel();
        if(!slots) return wheel.gate().rate();
        return (wheel.destination()?1.:-1.)*wheel.packet(0).water.kg*hz;
    }
    bool resting() const {return wheel.resting();}
    bool showEnergy() const {return gauges;}
    void advance(double dt=1./60) {last=wheel.advance(dt);}
    const char *key(int);
    Scene scene(Style,bool) const;
    save::Bytes checkpoint() const;
    static WheelLab restore(records::View);
};
}
