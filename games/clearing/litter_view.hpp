#pragma once
#include "forest.hpp"

namespace clearing {
struct LeafCloud;

// Disposable projections for Riverlands. No quantity or attachment state
// lives in these records. A cloud can be simulated even if no blade is drawn.
class LitterView {
    using Word=std::uint32_t;
    std::vector<Word> packet;
    struct Rest {
        spatial::Vec p,normal;
        unsigned count,species,seed;
        bool operator==(const Rest &) const=default;
    };
    std::vector<Rest> still;
    spatial::Vec previousEye{},previousForward{};
public:
    static constexpr unsigned start=forest::logEnd,end=2088956;
    // The caller uploads at start, unless the previous projection still
    // matches. A single zero retires any older visible leaves.
    std::span<const Word> update(std::span<const LeafCloud>,spatial::Vec eye,
                                 spatial::Vec forward,double seconds);
    void clear(){packet.clear();still.clear();}
};
} // namespace clearing
