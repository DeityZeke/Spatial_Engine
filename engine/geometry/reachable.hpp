#pragma once
#include "space_query.hpp"

namespace spatial {
// Total free volume in the seed's connected component strictly below
// stage. No value for unsupported inputs, dry/solid or ambiguous seeds.
// This is a spatial query, independent of inventory or transfer time.
std::optional<double> reachableCapacity(std::span<const SpaceRegion>,Vec seed,double stage);

// Retained volume vs. absolute elevation for a single settled pool.
// Construction rejects disconnected positive sublevels. The caller
// owns revision checks and must replace this curve when support changes.
class CapacityCurve {
    struct Band {
        double floor,ceiling,base,full;
        double a,b,c; // increment across the band in normalized height
    };
    std::vector<Band> bands;
public:
    static std::optional<CapacityCurve> make(std::span<const SpaceRegion>);
    double bottom() const {return bands.empty()?0.:bands.front().floor;}
    double top() const {return bands.empty()?0.:bands.back().ceiling;}
    double capacity(double y=std::numeric_limits<double>::infinity()) const;
    double level(double volumeM3) const; // saturates to bottom and top
    double area(double y) const; // right derivative, zero above the rim
    size_t storageBytes() const {return sizeof(*this)+bands.capacity()*sizeof(Band);}
};
} // namespace spatial
