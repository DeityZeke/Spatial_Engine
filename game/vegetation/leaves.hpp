#pragma once
#include "forest.hpp"
#include "records.hpp"
#include <map>

namespace clearing {
class Terrain;
class Harvest;

// Each occupied foliage parent has a procedural address (tree, x, y, z).
// Neighbours in a spray lose attachment together. Only exceptions and
// loose material carry any storage per placement.
struct LeafCloud {
    spatial::Vec p{},velocity{};
    unsigned count{},species{},seed{};
    bool resting{};
    spatial::Vec normal{0,1,0};
    std::uint64_t tree{};
    unsigned group{};
    bool operator==(const LeafCloud &) const=default;
};

class LeafFall {
public:
    using Id=std::uint64_t;
    using Vec=spatial::Vec;
    struct Source {unsigned index,first,waves;};
    static unsigned limit(unsigned kind) {
        return kind==forest::pine || kind==forest::fir || kind==forest::redwood?2:4;
    }
    struct Spray { Vec sum{}; unsigned count{}; };
    using Layout=std::array<Spray,128>;
    static const Layout &layout(forest::Species);
    static unsigned wave(unsigned x,unsigned y,unsigned z);
    unsigned stage(Id id) const {
        auto it=trees.find(id);
        return it==trees.end()?0:it->second.waves;
    }
    auto &sources() const {return trees;}
    std::span<const LeafCloud> clouds() const {return debris;}
    std::uint64_t released() const {return total;}
    std::uint64_t grounded() const {return settled;}
    std::uint64_t revision() const {return changes;}
    unsigned flying() const {return unsigned(active.size());}
    double seconds() const {return double(clock)/60.;}
    bool persistent() const {return !trees.empty() || windMode;}
    void turn() {windMode=(windMode+1)%3;++changes;}
    Vec wind() const {return windMode==2?Vec{}:Vec{windMode?-3.:3.,0,windMode?-1.:1.};}
    // A porous crown and the solid stem have different aerodynamic effects.
    Vec breeze(const Terrain &,const forest::Stand &,Vec point) const;
    void tick(Terrain &);
    void write(spatial::records::Writer &) const;
    static LeafFall read(spatial::records::View,unsigned seed,const forest::Stand &,const Harvest &);
private:
    Vec windAt(const Terrain &,const forest::Stand &,Vec,const spatial::Domains *shelter) const;
    friend struct WorldImage;
    // Only observer headers can omit the complete set of released groups.
    static LeafFall unpack(spatial::records::View,unsigned,const forest::Stand &,const Harvest &,bool headers);
    LeafCloud projected(const Harvest &,Id,unsigned group) const;
    friend class Harvest;
    friend class Terrain;
    void fit(const Terrain &,LeafCloud &) const;
    // Part 0 is the cut band. Parts 1 through 3 are successive log sections.
    // first excludes any already recovered in a historical world.
    void release(Id,unsigned index,unsigned part,const spatial::Rigid &,double scale,bool shedding);
    unsigned missing(Id,unsigned pieces) const;
    std::map<Id,Source> trees;
    std::vector<LeafCloud> debris;
    std::vector<unsigned> active;
    std::uint64_t changes{},clock{},total{},settled{},groundStamp{},eastStamp{};
    unsigned windMode{};
};
} // namespace clearing
