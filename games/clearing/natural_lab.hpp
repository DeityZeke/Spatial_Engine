#pragma once
#include "clearing.hpp"
#include "float_tank.hpp"
#include "reach.hpp"
#include "valley.hpp"
#include <variant>

namespace clearing {
using spatial::examples::Valley;
using spatial::examples::Reach;
using spatial::examples::FloatTank;
// Each scene owns its experiment. The camera, current markers and diagnostics
// never enter the physics checkpoint or feed back into the hydraulic step.
class NaturalLab {
    std::variant<Valley,Reach,FloatTank> experiment;
    bool flow{};
    std::array<double,Reach::length> drift{};
    explicit NaturalLab(Valley state):experiment(std::move(state)) {}
    explicit NaturalLab(Reach state):experiment(std::move(state)) {}
    explicit NaturalLab(FloatTank state):experiment(std::move(state)) {}
public:
    NaturalLab()=default;
    struct View {Vec focus;double yaw,pitch,distance;const char *name;};
    View view(unsigned) const;
    // The lab uses a tabletop projection to keep the landscape within the
    // clearing preview's fixed fog and ray range. All queries remain in SI.
    static Vec project(Vec p) {return p*(1./6.)+Vec{8.,0,8.};}
    const Valley &body() const {return std::get<Valley>(experiment);}
    const Reach *reach() const {return std::get_if<Reach>(&experiment);}
    const FloatTank *tank() const {return std::get_if<FloatTank>(&experiment);}
    bool arrows() const {return flow;}
    bool resting() const {
        if(auto *t=tank()) return t->rig.resting();
        return reach()?reach()->water.resting():body().water.resting();
    }
    void advance();
    void reset();
    unsigned terrainKey() const;
    const char *key(int);
    Scene terrain(Style) const;
    Scene woodland(Style) const;
    Scene surface(bool hud) const;
    save::Bytes checkpoint() const {
        return std::visit([](const auto &scene){return scene.checkpoint();},experiment);
    }
    static NaturalLab restore(records::View);
};
}
