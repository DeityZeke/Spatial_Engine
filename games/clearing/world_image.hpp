#pragma once
#include "terrain.hpp"

namespace clearing {
// Immutable P1 observations. Only the authority captures. Each receiver
// keeps its own matching seed, placement table, page cache and view.
// Immutable seed data used to validate addresses on the socket thread.
// The client may replace its edits and evict presentation pages concurrently.
struct WorldBasis {
    explicit WorldBasis(Terrain &);
    unsigned seed;
    std::shared_ptr<const forest::Stand> stand;
    spatial::Strata layers;
};

struct WorldImage final {
    using Ptr=std::shared_ptr<const WorldImage>;
    static constexpr size_t limit=6*1024*1024;
    static bool supports(const Terrain &);
    static Ptr capture(const Terrain &);
    void apply(Terrain &) const;

    // External transport never consults mutable receiver state.
    spatial::save::Bytes encode() const;
    static Ptr decode(spatial::records::View,const WorldBasis &);
private:
    WorldImage()=default;
    spatial::Geology ground;
    std::vector<Terrain::Cell> cuts;
    std::optional<spatial::TerrainWater> water;
    Harvest timber;
    bool paused{};
};
}
