#pragma once
#include "clearing.hpp"
#include "valley.hpp"

namespace clearing {
using spatial::examples::Valley;
// A passive landscape view over the same water experiment in both games.
// Only the Valley owns physical state. Camera and diagnostic choices do
// not enter the checkpoint or feed back into the hydraulic step.
class NaturalLab {
    Valley valley;
    bool flow{};
    explicit NaturalLab(Valley state):valley(std::move(state)) {}
public:
    NaturalLab()=default;
    struct View {Vec focus;double yaw,pitch,distance;const char *name;};
    static View view(unsigned);
    // The lab uses a tabletop projection to keep the landscape within the
    // clearing preview's fixed fog and ray range. All queries remain in SI.
    static Vec project(Vec p) {return p*(1./6.)+Vec{8.,0,8.};}
    const Valley &body() const {return valley;}
    bool arrows() const {return flow;}
    bool resting() const {return valley.water.resting();}
    void advance() {valley.advance();}
    unsigned terrainKey() const;
    const char *key(int);
    Scene terrain(Style) const;
    Scene woodland(Style) const;
    Scene surface(bool hud) const;
    save::Bytes checkpoint() const {return valley.checkpoint();}
    static NaturalLab restore(records::View bytes) {return NaturalLab(Valley::restore(bytes));}
};
}
