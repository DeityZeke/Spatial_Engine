#pragma once
#include "cylinder_contact.hpp"
#include "clearing.hpp"

namespace clearing {
class PegLab {
    unsigned kit;
    bool wide,crossed;
    int torque=5;
    mechanics::RotaryDrive controls{{5,0,0},.28,2,0};
    mechanics::CylinderRig rig;
public:
    explicit PegLab(unsigned kit=2,bool crossed=false);
    bool perpendicular() const {return crossed;}
    const mechanics::CylinderRig &body() const {return rig;}
    mechanics::RotaryDrive settings() const {return controls;}
    bool apart() const {return wide;}
    const char *name() const;
    void advance(double arc=.003) {rig.advance(controls,1./60,arc);}
    const char *key(int);
    Scene scene(Style,bool) const;
    save::Bytes checkpoint() const;
    static PegLab restore(records::View);
};
}
