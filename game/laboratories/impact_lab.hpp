#pragma once
#include "clearing.hpp"
#include "local_support.hpp"
#include "rolling_rig.hpp"
#include "moving_fixture.hpp"

namespace clearing {
// Short zero-gravity flights and gravity-driven support trials.
class ImpactLab {
    unsigned duration() const {return rolling()?60:ramps()?360:columns()?1800:stack()?240:90;}
    unsigned kit,finish{},selection{},ticks{},pairs{},groups{},peak{};
    std::optional<examples::MovingFixture> bar;
    double loss{};
    std::vector<mechanics::Body3> samples;
    mechanics::BallRest rest;
    std::optional<mechanics::LocalSupport> rack;
    std::vector<mechanics::LocalSupport> tracks;
    unsigned launch{};
    double friction{};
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
    explicit ImpactLab(unsigned trial=1,unsigned surface=0):ImpactLab(trial,surface,trial==8?55:0) {}
    ImpactLab(unsigned trial,unsigned surface,unsigned releaseSetting);
    const char *name() const;
    const auto &bodies() const {return samples;}
    unsigned selected() const {return selection;}
    double lossJ() const {return bar?bar->lossJ():loss;}
    const auto &moving() const {return bar;}
    unsigned hits() const {return pairs;}
    unsigned islands() const {return groups;}
    unsigned largestIsland() const {return peak;}
    double bounce() const;
    bool stack() const {return kit>=6 && !bar;}
    bool columns() const {return kit==7;}
    bool ramps() const {return kit==8;}
    bool rolling() const {return kit==9;}
    unsigned preset() const {return launch;}
    unsigned grip() const {return finish;}
    double frictionJ() const {return friction;}
    double slip(unsigned i) const {return examples::RollingRig::slip(stand->world(100+i),samples[i]);}
    double travel(unsigned i) const {
        return stand->world(100+i).localPoint(samples[i].pose.origin).x-examples::RollingRig::start;
    }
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
    bool resting() const {return bar?bar->finished():ticks==duration();}
    void advance();
    const char *key(int);
    Scene scene(Style,bool) const;
    save::Bytes checkpoint() const;
    static ImpactLab restore(records::View);
};
}
