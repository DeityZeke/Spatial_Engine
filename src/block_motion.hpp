#pragma once
#include "surface_force.hpp"
#include "records.hpp"

namespace spatial::mechanics {
// Uniform occupied boxes translating in the XY plane, metres and seconds.
// Z extent contributes to mass, area and contact eligibility. No spin.
struct Block {
    Vec centre,size;
    double density;
    Vec velocity{},force{};
    bool fixed{};
    double mass() const {return size.x*size.y*size.z*density;}
    Vec inertia() const;
};
struct Track {
    double gravity=9.81,grip=.45,slide=.30;
    double wind{},airDensity{}; // prescribed X wind. Zero density disables drag.
    bool operator==(const Track &) const = default;
};
struct BlockLoad {
    double support{},carried{},friction{},side{},wind{}; // tick averages in N
};
struct BlockStep {
    unsigned intervals{},pairs{},rows{},impacts{},iterations{};
    double work{},impactLoss{},slidingLoss{},residual{};
    bool retained{};
};
// One small, independent contact island. All edits invalidate that island.
// Fixed bodies never move. Vertical stop faces are smooth.
class BlockRig {
public:
    static constexpr unsigned limit=8;
    explicit BlockRig(std::span<const Block>,Track={});
    std::span<const Block> bodies() const {return {blocks.data(),count};}
    const Track &track() const {return surface;}
    bool hasLoads() const {return sampled;}
    BlockLoad load(unsigned i) const;
    double seconds() const {return time;}
    bool resting() const {return asleep;}
    void replace(unsigned i,Block);
    void configure(Track);
    // For an independent group with no intervening edits or forcing changes.
    void restUntil(double seconds);
    BlockStep advance(double seconds=1./60);
    save::Bytes checkpoint() const;
    static BlockRig restore(records::View);
private:
    unsigned count{};
    std::array<Block,limit> blocks{};
    std::array<BlockLoad,limit> loads{};
    Track surface;
    bool asleep{},sampled{};
    double time{};
    void validate() const;
    void invalidate();
    void interval(double,BlockStep &);
};
} // namespace spatial::mechanics
