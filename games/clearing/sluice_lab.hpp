#pragma once
#include "clearing.hpp"
#include "sluice.hpp"

namespace clearing {
class SluiceLab {
    unsigned kit;
    Sluice gate;
    bool gauges{};
public:
    explicit SluiceLab(unsigned trial=1);
    const char *name() const;
    const Sluice &body() const {return gate;}
    bool resting() const {return gate.resting();}
    bool showEnergy() const {return gauges;}
    void advance(double dt=1./60) {gate.advance(dt);}
    const char *key(int);
    Scene scene(Style,bool) const;
    save::Bytes checkpoint() const;
    static SluiceLab restore(records::View);
};
}
