#pragma once
#include "bearing_pair.hpp"
#include "wind_trial.hpp"

namespace clearing {
class MillLab {
    unsigned kit;
    int direction=3,wind=14;
    bool blowing=true,separated=false;
    mechanics::RotaryDrive controls{{},.075,2,0,1.375};
    mechanics::CylinderRig rig;
public:
    explicit MillLab(unsigned kit=2);
    const char *name() const;
    int heading() const {return direction*15;}
    int speed() const {return blowing?wind:0;}
    bool apart() const {return separated;}
    const auto &body() const {return rig;}
    bool setRetained(bool enable) {return rig.setRetained(enable);}
    bool preparePhase() {return rig.preparePhase();}
    bool sharePhase(const MillLab &source) {return rig.sharePhase(source.rig);}
    const auto &settings() const {return controls;}
    Rigid frame() const;
    Vec air() const;
    mechanics::BearingLoads loads() const;
    void advance(double arc=.003,double seconds=1./60,bool localArc=false,
                 mechanics::Transmission mode=mechanics::Transmission::standard);
    const char *key(int);
    Scene scene(Style,bool) const;
    save::Bytes checkpoint() const;
    static MillLab restore(records::View);
};
}
