#pragma once
#include "clearing.hpp"
#include "lever.hpp"
#include "water_line.hpp"

namespace clearing {
class LeverLab {
    unsigned kit,selection{};
    mechanics::LeverRig rig;
    std::optional<WaterLine> water;
    double flowLoss{};
    double elevation() const {return pin(0).y-pin(1).y;}
    double columns() const;
    void coupledStep(double);
    mechanics::LeverStep last{};
    bool gauges{},sampled{};
    double massWork{},shaftWork{},stopLoss{},error{};
public:
    explicit LeverLab(unsigned trial=1);
    const char *name() const;
    const auto &body() const {return rig;}
    unsigned selected() const {return selection;}
    const auto &line() const {return water;}
    double hydraulicLoss() const {return flowLoss;}
    double potential() const {return rig.potential()+columns();}
    bool resting() const {return rig.resting() && (!water || !water->rate());}
    bool showEnergy() const {return gauges;}
    bool hasSample() const {return sampled;}
    const auto &sample() const {return last;}
    double exchange() const {return massWork;}
    double work() const {return shaftWork;}
    double loss() const {return stopLoss;}
    double residual() const {return error;}
    static constexpr Vec pivot{0,.93,0};
    Vec pin(unsigned side) const;
    void advance(double dt=1./60);
    const char *key(int);
    Scene scene(Style,bool) const;
    save::Bytes checkpoint() const;
    static LeverLab restore(records::View);
};
}
