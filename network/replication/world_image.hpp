#pragma once
#include "terrain.hpp"
#include <mutex>

namespace clearing {
namespace shared { class Authority; }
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

// Sparse detail selected from the authoritative capture. The server and the
// direct clients share immutable allocations. Empty slots mean out of view
// or absent, never permission to manufacture a dry physical state.
struct LocalFields {
    using Tile=std::pair<int,int>;
    using Page=std::shared_ptr<const std::vector<LeafCloud>>;
    std::shared_ptr<const spatial::TerrainWater> water;
    std::map<Tile,Page> pages;
    double litres{};
    std::uint64_t clock{};
    static Tile tile(spatial::Vec);
    static bool visible(Tile,spatial::Vec eye);
    static bool observes(const spatial::TerrainWater &,spatial::Vec eye);
    LocalFields select(const Walker &) const;
};

struct WorldImage final {
    // Owner-local cursor over an append-only generation. A page prefix
    // stays fixed only while both support stamps are unchanged.
    struct Settled {
        size_t size() const {return prefix;}
    private:
        friend struct WorldImage;
        std::map<LocalFields::Tile,size_t> counts;
        size_t prefix{};
        std::uint64_t ground{},east{};
    };
    using Ptr=std::shared_ptr<const WorldImage>;
    static constexpr size_t limit=6*1024*1024;
    static bool supports(const Terrain &);
    static bool reuseStand(const Terrain &current,Terrain &replacement);
    static Ptr capture(const Terrain &,bool headers=false);
    static void refresh(LocalFields &,const Terrain &,bool liquid,bool leaves,bool detail=true,
                        Settled *sameGeneration=nullptr);
    void apply(Terrain &,const LocalFields &,const LocalFields *previous,const WorldImage *installed=nullptr) const;
    spatial::save::Bytes encodeWater(const spatial::TerrainWater &) const;
    std::shared_ptr<const spatial::TerrainWater> decodeWater(spatial::records::View) const;
    static spatial::save::Bytes encodeClouds(const LocalFields::Page &);
    LocalFields::Page decodeClouds(spatial::records::View,LocalFields::Tile) const;
    void checkClouds(const LocalFields &) const;
    void apply(Terrain &) const;

    // External transport never consults mutable receiver state.
    spatial::save::Bytes encode() const;
    static Ptr decode(spatial::records::View,const WorldBasis &,bool headers=false,const WorldImage *previous=nullptr);
    bool sharesTerrain(const WorldImage &other) const {return site==other.site;}
private:
    friend class shared::Authority;
    static Ptr capture(const Terrain &,bool headers,const WorldImage *sameGeneration);
    void install(Terrain &,bool replaceSite) const;
    WorldImage()=default;
    // One immutable site per edited revision. A moving log can replace its
    // image without copying terrain parcels or serializing them again.
    struct Site {
        spatial::Geology ground;
        std::vector<Terrain::Cell> cuts;
        mutable std::once_flag prepared;
        mutable spatial::save::Bytes encoded;
        const spatial::save::Bytes &bytes() const;
    };
    std::shared_ptr<const Site> site;
    std::optional<spatial::TerrainWater> water;
    Harvest timber;
    bool paused{};
};
}
