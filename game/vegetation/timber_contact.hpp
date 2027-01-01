#pragma once
#include "harvest.hpp"

namespace clearing::timber {
// A disposable broad phase over grounded stems. Existing owner keys and
// poses remain authoritative. Moving and propped logs cannot be bearings.
std::shared_ptr<const spatial::Domains> grounded(const forest::Stand &,const Harvest &);
struct Bearing {
    Harvest::Id id{};
    bool onLog{};
};
struct Neighbours {
    struct Peer {
        Bearing bearing;
        spatial::Rigid pose;
        forest::Species kind;
        double scale;
        unsigned low;
    };
    std::vector<Peer> entries;
    // Collect the local broad phase once per swept motion, then reuse it
    // across all separating-plane and distance queries.
    Neighbours(const Terrain &,const forest::Stand &,const spatial::Domains *,
               const Harvest::Log &,const Harvest::Log &);
    // Distance lower bound to a neighbouring stem within reach.
    double clearance(const forest::Instance &,const Harvest::Log &,double reach,Bearing &) const;
};
} // namespace clearing::timber
