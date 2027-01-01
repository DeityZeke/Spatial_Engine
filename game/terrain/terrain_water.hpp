#pragma once
#include "natural_water.hpp"
#include "terrain_boundary.hpp"

namespace spatial {
// Vented, metre-pitch surface drainage over a certified GEO1 patch.
// A single bowl collects at its perimeter. Two bowls require intact
// perimeter support and retain the entire inventory. A stepped reach
// meters an additional downstream basin and any exterior export. Original terrace
// membership selects metering points only. Current beds determine flow.
class TerrainWater {
public:
    struct Receiver {
        int x,z,splitZ;
        bool operator==(const Receiver &) const = default;
    };
    struct Reach {
        int x,z; // overflow basin gauge
        bool momentum{true}; // false retains the W6a head-only control
        bool operator==(const Reach &) const = default;
    };
    struct Site {
        int x,z;
        unsigned width,depth;
        int seedX,seedZ;
        std::optional<Receiver> receiver{};
        std::optional<Reach> reach{};
        bool operator==(const Site &) const = default;
    };
    enum class Port : unsigned char { source=1, receiver=2, overflow=3 };
    struct Balance {
        double supply{},source{},outlet{},reach{},lower{},flight{},collected{};
        double filled{},withdrawn{},netOutM3s{},kgError{},jouleError{};
        double receiver{},intoReceiverM3s{};
        double overflow{},intoOverflowM3s{};
    };
    using Cell=std::array<int,3>;
    TerrainWater(const Geology &,Site);
    Site site() const {return patch;}
    Revision revision() const {return seen;}
    records::U64 command() const {return serial;}
    unsigned size() const {return patch.width*patch.depth;}
    double capacityKg() const {return capacity;}
    double lip() const {return rim;}
    bool active() const {return ready() && !flow.resting();}
    double seconds() const {return flow.seconds();}
    double floor(unsigned i) const {return flow.floor(i);}
    double level(unsigned i) const {records::valid(!absent.at(region(i)));return flow.level(i);}
    bool inlet(unsigned i,Port port=Port::source) const {return source.at(i)==static_cast<unsigned char>(port);}
    std::span<const WaterFlow> flows() const {records::valid(ready());return flow.flows();}
    std::span<const Flight> flights() const {records::valid(ready());return flow.flights();}
    Balance balance() const; // kg, J, m³/s
    size_t storageBytes() const;
    // Compare and consume the current command cursor. A rejected command
    // leaves both owners untouched. Positive kg fills, negative withdraws.
    bool transfer(records::U64 expected,double kg,Port port=Port::source);
    bool recover(records::U64 expected); // collect all, including in-flight
    bool edit(Geology &,Revision expected,Cell,bool returning);
    // Publish an excavation or return as a single geological change set.
    bool editBatch(Geology &,Revision,std::span<const Cell>,bool returning);
    // Detail can be released independently of the display and of LAK1
    // suspension. Retain all nonzero momentum and the certified beds.
    void reduce(unsigned part,bool enable);
    size_t currentBytes() const;
    Vec momentum(unsigned i) const; // kg m/s, horizontal
    void advance();
    // Pause at a step boundary. A missing half owns its own pools and
    // incoming batches off the stencil. No step may read an empty slot.
    bool ready() const {return !absent[0] && !absent[1];}
    save::Bytes unload(unsigned part);
    bool reload(records::View);
    // Bind this participant to a specific GEO1 checkpoint. Rebuild the
    // stencil from the supplied owner and verify all saved support.
    save::Bytes checkpoint(const Geology &) const;
    static TerrainWater restore(records::View,const Geology &);
private:
    Site patch;
    Revision seen;
    records::U64 serial{};
    double rim{},capacity{};
    double receiverRim{};
    Liquid supply{},collected{};
    std::vector<unsigned char> source;
    NaturalWater flow;
    struct Current {double x{},z{};};
    struct Moving {unsigned index;Current p;};
    struct Region {
        bool sparse{};
        std::vector<Current> dense;
        std::vector<Moving> moving;
    };
    std::array<Region,2> motion;
    bool dynamic() const {return patch.reach && patch.reach->momentum;}
    unsigned split() const {return (patch.receiver->splitZ-patch.z)*patch.width;}
    void publishCurrent(std::span<const Current>);
    void advanceCurrent();
    void scaleMomentum(unsigned i,double fraction);
    std::array<std::optional<records::U32>,2> absent{};
    unsigned region(unsigned i) const {
        return patch.receiver && patch.z+int(i/patch.width)>=patch.receiver->splitZ;
    }
    bool border(unsigned) const;
    bool displace(unsigned,double);
    void validate() const;
};
} // namespace spatial
