#pragma once
#include "terrain.hpp"

namespace clearing {
// Immutable P1 observations. Only the authority captures. Each receiver
// keeps its own matching seed, placement table, page cache and view.
struct WorldImage final {
    using Ptr=std::shared_ptr<const WorldImage>;
    static constexpr size_t limit=6*1024*1024;
    static bool supports(const Terrain &);
    static Ptr capture(const Terrain &);
    void apply(Terrain &) const;

    // Optional external transport. The decoder may own a separate, primed
    // Terrain. Decoding never consults the client's previous dynamic state.
    spatial::save::Bytes encode() const;
    static Ptr decode(spatial::records::View,Terrain &);
private:
    WorldImage()=default;
    spatial::Geology ground;
    std::vector<Terrain::Cell> cuts;
    std::optional<spatial::TerrainWater> water;
    Harvest timber;
    bool paused{};
};
}
