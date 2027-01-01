#pragma once
#include "gear_train.hpp"
#include "clearing.hpp"

namespace clearing {
class TrainLab {
    unsigned kit,damage;
    int torque=6;
    mechanics::TrainInputs controls{6,2,0};
    mechanics::GearTrain train;
public:
    explicit TrainLab(unsigned kit=3,unsigned damage=0);
    const mechanics::GearTrain &body() const {return train;}
    mechanics::TrainInputs settings() const {return controls;}
    int driveSetting() const {return torque;}
    void advance() {train.advance(controls,1./60);}
    const char *key(int);
    Scene scene(Style,bool overlay) const;
    save::Bytes checkpoint() const;
    static TrainLab restore(records::View);
};
}
