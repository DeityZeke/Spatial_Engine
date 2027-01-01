#pragma once
#include "geology.hpp"

namespace spatial {
// Comparative surface on a single 1 m square. Elevations are ordered
// (0,0), (1,0), (0,1), (1,1). The diagonal can be a sharp crease.
// Never substitute this hypothetical cap for GEO1 stock or containment.
struct TerrainCap {
    std::array<double,4> h;
    static TerrainCap relief(const Geology &,int x,int z);
    double elevation(double u,double v) const;
    // Integrated volume of solid inside one horizontal slab of this square.
    double volume(double low,double high) const;
    std::array<Triangle,2> facets(int x,int z) const;
};

// Exact one-layer GEO1 containment probe, with no fluid state. A level
// terrace can hold water up to the first intact one-metre rim. A path to
// lower air means the terrace alone cannot contain that layer.
struct Terrace {
    using Position=std::array<int,2>;
    enum class Result { closed, lower, unavailable, truncated, unsupported };
    Result result;
    Revision revision;
    int floor;
    std::vector<Box> interior;
    std::vector<Position> lip;
    std::vector<Position> path;
    static Terrace inspect(const Geology &,int x,int z,size_t limit=1024);
};
} // namespace spatial
