#pragma once
#include "clearing.hpp"
#include "traction.hpp"

namespace clearing {
class TractionLab {
    unsigned kit,selection{};
    std::array<mechanics::DiscRig,2> tracks;
public:
    explicit TractionLab(unsigned trial=1);
    const char *name() const;
    unsigned selected() const {return selection;}
    const auto &lane(unsigned i) const {return tracks.at(i);}
    bool resting() const {return tracks[0].resting() && tracks[1].resting();}
    Vec centre(unsigned i) const;
    void advance();
    const char *key(int);
    Scene scene(Style,bool) const;
    save::Bytes checkpoint() const;
    static TractionLab restore(records::View);
};
}
