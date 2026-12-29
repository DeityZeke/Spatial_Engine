#pragma once
#include "natural_water.hpp"
#include "terrain_boundary.hpp"

namespace spatial {
// Vented, metre-pitch surface drainage over a certified GEO1 patch.
// The outer row is a finite collection boundary. Original depression
// membership selects the experimental inlet and the accounting probes
// only. Current geology determines every flow path.
class TerrainWater {
public:
    struct Site {
        int x,z;
        unsigned width,depth;
        int seedX,seedZ;
        bool operator==(const Site &) const = default;
    };
    struct Balance {
        double supply{},source{},outlet{},reach{},lower{},flight{},collected{};
        double filled{},withdrawn{},netOutM3s{},kgError{},jouleError{};
    };
    using Cell=std::array<int,3>;
    TerrainWater(const Geology &,Site);
    Site site() const {return patch;}
    Revision revision() const {return seen;}
    records::U64 command() const {return serial;}
    unsigned size() const {return patch.width*patch.depth;}
    double capacityKg() const {return capacity;}
    double lip() const {return rim;}
    bool active() const {return !flow.resting();}
    double seconds() const {return flow.seconds();}
    double floor(unsigned i) const {return flow.floor(i);}
    double level(unsigned i) const {return flow.level(i);}
    bool inlet(unsigned i) const {return source.at(i);}
    std::span<const WaterFlow> flows() const {return flow.flows();}
    std::span<const Flight> flights() const {return flow.flights();}
    Balance balance() const; // kg, J, m³/s
    size_t storageBytes() const;
    // Compare and consume the current command cursor. A rejected command
    // leaves both owners untouched. Positive kg fills, negative withdraws.
    bool transfer(records::U64 expected,double kg);
    bool recover(records::U64 expected); // collect all, including in-flight
    bool edit(Geology &,Revision expected,Cell,bool returning);
    void advance();
    // Bind this participant to a specific GEO1 checkpoint. Rebuild the
    // stencil from the supplied owner and verify all saved support.
    save::Bytes checkpoint(const Geology &) const;
    static TerrainWater restore(records::View,const Geology &);
private:
    Site patch;
    Revision seen;
    records::U64 serial{};
    double rim{},capacity{};
    Liquid supply{},collected{};
    std::vector<unsigned char> source;
    NaturalWater flow;
    bool border(unsigned) const;
    bool displace(unsigned,double);
    void validate() const;
};
} // namespace spatial
