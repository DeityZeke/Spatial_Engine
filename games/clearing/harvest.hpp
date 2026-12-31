#pragma once
#include "forest.hpp"
#include "records.hpp"
#include <map>
#include <optional>

namespace clearing {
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
    };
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

private:
    friend class Terrain;
    std::map<Id,Cut> changes;
    unsigned strokes{};
    bool advance(unsigned seed,const forest::Stand &,unsigned index,unsigned side);
    void write(spatial::records::Writer &,unsigned seed) const;
    static Harvest read(spatial::records::View,unsigned seed,const forest::Stand &);
};
} // namespace clearing
