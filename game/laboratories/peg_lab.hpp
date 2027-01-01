#pragma once
#include "cylinder_contact.hpp"
#include "wind_trial.hpp"

namespace clearing {
std::vector<mechanics::Spindle> pegAssembly(unsigned kit,bool wide,bool crossed,bool wind);
class PegLab {
    unsigned kit;
    bool wide,crossed;
    int torque=5;
    mechanics::RotaryDrive controls{{5,0,0},.28,2,0};
    std::optional<WindTrial> wind;
    mechanics::CylinderRig rig;
public:
    explicit PegLab(unsigned kit=2,bool crossed=false,bool windDriven=false);
    const auto &field() const {return wind;}
    bool stone() const {return wind && kit!=5;}
    bool perpendicular() const {return crossed;}
    const mechanics::CylinderRig &body() const {return rig;}
    mechanics::RotaryDrive settings() const {return controls;}
    bool apart() const {return wide;}
    const char *name() const;
    void advance(double arc=.003,double seconds=1./60);
    const char *key(int);
    Scene scene(Style,bool) const;
    save::Bytes checkpoint() const;
    static PegLab restore(records::View);
};
}
