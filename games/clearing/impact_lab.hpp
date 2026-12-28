#pragma once
#include "clearing.hpp"
#include "rigid_body.hpp"

namespace clearing {
// Short zero-gravity flights and a gravity-driven support trial.
class ImpactLab {
    unsigned duration() const {return stack()?240:90;}
    unsigned kit,finish{},selection{},ticks{},pairs{},groups{},peak{};
    double loss{};
    std::vector<mechanics::Body3> samples;
    mechanics::BallRest rest;
    bool released{},cached{},nudged{};
    void tap();
public:
    explicit ImpactLab(unsigned trial=1,unsigned surface=0);
    const char *name() const;
    const auto &bodies() const {return samples;}
    unsigned selected() const {return selection;}
    double lossJ() const {return loss;}
    unsigned hits() const {return pairs;}
    unsigned islands() const {return groups;}
    unsigned largestIsland() const {return peak;}
    double bounce() const;
    bool stack() const {return kit==6;}
    bool open() const {return released;}
    bool supported() const {return cached;}
    static constexpr double floorHeight=.34,inner=.33,outer=.95;
    bool tapped() const {return nudged;}
    bool resting() const {return ticks==duration();}
    void advance();
    const char *key(int);
    Scene scene(Style,bool) const;
    save::Bytes checkpoint() const;
    static ImpactLab restore(records::View);
};
}
