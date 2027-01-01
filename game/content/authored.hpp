#pragma once

#include "inspection.hpp"
#include "spatial.hpp"
#include "appearance.hpp"

namespace clearing::authored {
// Shared maker and game admission contract for full MVX1. Palette indices
// identify authored appearances within one definition. No mass, density or
// other physical properties are inferred from colour.
inline constexpr std::array<unsigned,25> colors{
    0,0x2c2e31,0x313337,0x36383c,0x3c3f43,0x414449,0x474a4f,0x4d5055,0x18191b,
    0x7d6229,0x94752f,0xa98838,0x3a0d06,0x7a1907,0xb52d08,0xe2550d,0xff8a1e,
    0xc48b4e,0x825033,0xf0dfbc,0x387489,0x456631,0x77a540,0xe16c78,0xfbc74d};
inline constexpr std::array<const char *,25> names{
    "Empty","Cast iron 0","Cast iron 1","Cast iron 2","Cast iron 3","Iron raised 0",
    "Iron raised 1","Iron raised 2","Iron soot","Brass 0","Brass 1","Brass 2",
    "Ember 0","Ember 1","Ember 2","Ember 3","Ember 4",
    "Oak","Walnut","Ivory ceramic","Blue ceramic","Stem","Leaf","Pink petal","Pollen"};
// Index is the template ID from spatial::cellPlanes. Rounded shapes are
// convex cuts with planar facets. Slab fractions denote occupied height.
inline constexpr unsigned legacyShapes=15;
inline constexpr std::array<const char *,25> shapeNames{
    "Cube","Half slab","Wedge","Corner ramp","Bevel","Round edge","Round corner",
    "Low ramp","Corner cut","1/8 slab","2/8 slab","3/8 slab","5/8 slab","6/8 slab","7/8 slab",
    "High ramp","Quarter disk","Disk side","Disk corner","Simplex","Tri bevel","Incline 1","Incline 2","Incline 3","Incline 4"};
unsigned turn(unsigned orientation,unsigned axis);
unsigned shade(unsigned rgb,mvx::Key localCell);

// An explicitly selected face on a cylindrical section. Coordinates are
// twice the centre on the two transverse axes, in cyclic order.
struct Finish {
    int axis,u,v,face;
    bool inner;
    unsigned pack() const;
    static Finish read(unsigned);
    spatial::Vec normal(spatial::Vec position,spatial::Vec geometric) const;
};
struct Object {
    std::map<mvx::Key,unsigned> finish;
    unsigned treatment(mvx::Key p) const {
        auto it=finish.find(p);
        return it==finish.end()?0:it->second;
    }
    std::map<mvx::Key,mvx::Block> chunks;
    unsigned cells{};
    unsigned scale=128;
    std::string name="Voxel object";
    std::vector<unsigned> palette{colors.begin(),colors.end()};
    std::vector<std::string> labels{names.begin(),names.end()};
    bool variation=true;
    unsigned field{}; // zero preserves the legacy variation path
    std::array<unsigned,colors.size()> paintFields{};
    unsigned look(unsigned slot)const{return paintFields.at(slot)?paintFields[slot]:field;}
    // Serialization preference only. Occupancy always comes from chunks.
    std::vector<mvx::Key> sourceOrder;

    unsigned at(mvx::Key p) const;
    void put(mvx::Key p,unsigned word);
    inspection::Assets inspection() const;
    inspection::Assets display() const;
    void validateFinish() const;
    template<class F> void each(F fn) const {
        for(auto &[k,b]:chunks)
            for(int i=0;i<4096;++i)if(b[i])
                fn(mvx::Key{k[0]*16+i%16,k[1]*16+i/16%16,k[2]*16+i/256},b[i]);
    }
};
Object decode(const mvx::Bytes &);
mvx::Bytes serialize(const Object &);
}
