#pragma once
#include "leaves.hpp"
#include "records.hpp"
#include <map>
#include <optional>

namespace clearing {
class Terrain;
// Sparse changes to the immutable seeded stand. The saved key never
// contains a vector index, draw-list offset, camera or current elevation.
class Harvest {
public:
    using Id=std::uint64_t;
    static Id id(unsigned seed,const forest::Instance &);
    static constexpr unsigned low=22,high=26,stump=4;
    struct Cut {
        unsigned index{},stage{},side{},edge{};
        // Whole woody parent cells. Bark relief and leaf perforation are
        // presentation, so neither LOD nor viewing angle affects receipts.
        unsigned cells{};
        double volume{};
        unsigned litter{}; // released parent foliage cells, not individual blades
    };
    // Split owners reference intervals of the original specimen. Positions
    // in pose are metres relative to the planted foot at (80,12,80).
    struct Log {
        unsigned index{},low{},high{},pieces{},cells{},leaves{};
        double volume{},angle{},omega{};
        bool settled{},rocking{};
        spatial::Rigid pose{};
        spatial::Box grip{}; // next section [low,high), remaining model [low,top)
        double scale{},pivotY{},run{},dropSpeed{};
        Id bearing{}; // derived from pose, resolved on first tick after restore
        bool held{},onLog{},released{};
    };
    static bool wood(forest::Species,int x,int y,int z);
    bool occupied(Id,const Log &,spatial::Vec worldPoint) const;
    static spatial::Box grip(forest::Species,double scale,unsigned pieces);
    const auto &logs() const {return detached;}
    std::uint64_t logRevision() const {return logChanges;}
    std::uint64_t litter() const;
    LeafFall foliage;
    bool shed(Terrain &,unsigned index);
    bool gather(Id);
    void tick(Terrain &,bool timberContacts=true);
    // Horizontal broad-phase slots. Includes the original bases of felled trees.
    void nearbyStems(const forest::Stand &,spatial::Box bounds,std::vector<unsigned> &out) const;
    // Local X+, X-, Z+, Z- enter through the high, low, high, low faces.
    // A positive cut removes cells >= edge. A negative cut removes < edge.
    static std::optional<spatial::Box> band(forest::Species,Cut);
    Cut cut(Id key) const {
        auto it=changes.find(key);
        return it==changes.end()?Cut{}:it->second;
    }
    const auto &entries() const {return changes;}
    unsigned revision() const {return strokes;}
    double stock() const;
    // Account only for credited log sections, never the notch or a moving log.
    double milledVolume(Id,bool includeNext=false) const;

private:
    friend struct WorldImage;
    friend class Terrain;
    mutable std::shared_ptr<const spatial::Domains> stems;
    std::shared_ptr<const spatial::Domains> resting;
    std::uint64_t supportRevision{},indexedRevision{~std::uint64_t(0)};
    unsigned seenCuts{};
    std::map<Id,Cut> changes;
    std::map<Id,Log> detached;
    std::uint64_t logChanges{};
    std::uint64_t groundRevision{};
    std::uint64_t bedRevision{~std::uint64_t(0)}; // force a support check on the first tick after restore
    bool moving{};
    unsigned strokes{};
    bool advance(Terrain &,const forest::Stand &,unsigned index,unsigned side);
    void write(spatial::records::Writer &,unsigned seed) const;
    static Harvest read(spatial::records::View,unsigned seed,const forest::Stand &);
};
} // namespace clearing
