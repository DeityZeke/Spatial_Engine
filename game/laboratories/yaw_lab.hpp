#pragma once
#include "bearing_pair.hpp"
#include "clearing.hpp"
#include "records.hpp"

namespace clearing {
class YawLab {
    unsigned kit;
    int direction=3,wind=14;
    bool blowing=true,locked=false;
    unsigned resistance=1;
    mechanics::BearingPair rig;
public:
    explicit YawLab(unsigned kit=2,mechanics::BearingState initial={});
    const auto &body() const {return rig;}
    const char *name() const;
    int heading() const {return direction*15;}
    int speed() const {return blowing?wind:0;}
    double error() const;
    double drag() const;
    bool held() const {return locked;}
    mechanics::Air air() const;
    mechanics::BearingLoads loads() const;
    void advance(double seconds=1./60);
    const char *key(int);
    Scene scene(Style,bool) const;
    save::Bytes checkpoint() const;
    static YawLab restore(records::View);
};
}
