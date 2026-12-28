#pragma once
#include "clearing.hpp"
#include "local_support.hpp"

namespace clearing {
// Short zero-gravity flights and gravity-driven support trials.
class ImpactLab {
    unsigned duration() const {return ramps()?360:columns()?1800:stack()?240:90;}
    unsigned kit,finish{},selection{},ticks{},pairs{},groups{},peak{};
    double loss{};
    std::vector<mechanics::Body3> samples;
    mechanics::BallRest rest;
    std::optional<mechanics::LocalSupport> rack;
    std::shared_ptr<const Domains> stand;
    Journal journal;
    mechanics::LocalStep activity;
    std::array<unsigned,6> removed{};
    unsigned lastWake{},direct{};
    unsigned startCm{};
    enum class First {pending,face,edge,bed};
    First first{};
    std::vector<Vec> trace;
    void release(unsigned slot);
    bool released{},cached{},nudged{};
    void tap();
public:
    explicit ImpactLab(unsigned trial=1,unsigned surface=0,unsigned releaseCm=55);
    const char *name() const;
    const auto &bodies() const {return samples;}
    unsigned selected() const {return selection;}
    double lossJ() const {return loss;}
    unsigned hits() const {return pairs;}
    unsigned islands() const {return groups;}
    unsigned largestIsland() const {return peak;}
    double bounce() const;
    bool stack() const {return kit>=6;}
    bool columns() const {return kit==7;}
    bool ramps() const {return kit==8;}
    unsigned releaseCm() const {return startCm;}
    bool receiver() const {return !removed[0];}
    const char *landing() const;
    const auto &report() const {return activity;}
    unsigned latestWake() const {return lastWake;}
    unsigned directWake() const {return direct;}
    bool pending() const {return std::find(removed.begin(),removed.end(),ticks+1)!=removed.end();}
    double supportN() const {return rack->reactionImpulse(samples[selection].id).y*120;}
    static constexpr double spacing=.55,seat=.43,catcher=.145,gate=1.25;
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
