#pragma once
#include "basin.hpp"
#include "spill.hpp"

namespace spatial {
struct WaterFlow {
    unsigned from,to;
    double m3s;
};
struct Flight {
    unsigned from,to,age;
    double release,drop,m3,joules;
    double height() const {return FallingWater{to,age,{}}.height(release);}
    double fraction() const {
        return std::min(1.,age*SpillField::dt*std::sqrt(.5*SpillField::gravity/drop));
    }
};

// Open, vented, closed-border height field sampled once from each accepted
// terrain snapshot. Each edge-connected terrace shares one liquid inventory.
// Cell addresses index this numerical stencil only. Units m, kg, J, s.
class NaturalWater {
    friend class TerrainWater; // certified open beds and a coupled checkpoint
    struct Terrace {
        double bed;
        unsigned cells{};
        Liquid water{};
        double volume() const {return water.kg/SettledBasin::density;}
        double height() const {return bed+volume()/cells;}
    };
    struct Edge {unsigned a,b;};
    unsigned nx,nz;
    std::vector<unsigned> region;
    std::vector<Terrace> pools;
    std::vector<Edge> edges;
    records::U64 tick{};
    Liquid added{},removed{};
    std::vector<WaterFlow> rates;
    std::vector<Flight> packets;
    bool settled{};
    NaturalWater(unsigned width,unsigned height,std::span<const double> beds);
    void build(std::span<const double>,bool resolved=false);
    save::Bytes encode(unsigned tag) const;
    static NaturalWater readState(records::Reader &,NaturalWater);
    void land();
public:
    static constexpr double dt=SpillField::dt;
    NaturalWater(unsigned width,unsigned height,const Domains &terrain);
    // Re-sample the accepted terrain. Reject incomplete coverage atomically.
    void rebase(const Domains &terrain);
    void pour(unsigned i,Liquid batch);
    Liquid drain(unsigned i,double kg);
    void advance();
    bool resting() const {return settled;}
    double floor(unsigned i) const {return pools[region.at(i)].bed;}
    double level(unsigned i) const {return pools[region.at(i)].height();}
    double depth(unsigned i) const {return level(i)-floor(i);}
    double storedM3(unsigned i) const {return pools[region.at(i)].volume();}
    unsigned wet() const;
    size_t terraces() const {return pools.size();}
    double seconds() const {return tick*dt;}
    double addedM3() const {return added.kg/SettledBasin::density;}
    double removedM3() const {return removed.kg/SettledBasin::density;}
    double transitM3() const;
    Liquid inventory() const;
    double m3() const {return inventory().kg/SettledBasin::density;}
    std::span<const WaterFlow> flows() const {return rates;}
    std::span<const Flight> flights() const {return packets;}
    size_t storageBytes() const;
    save::Bytes checkpoint() const;
    static NaturalWater restore(records::View,const Domains &terrain);
};

} // namespace spatial
