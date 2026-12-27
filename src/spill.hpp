#pragma once
#include "records.hpp"
#include "water.hpp"

namespace spatial {
// A finite, vertical free jet from a vented tank. Area and effective
// opening in m². The floor of the tank is at the release height.
struct SpillTank {
    unsigned target{};
    double releaseY{},area{},opening{};
    Liquid water{};
    bool open{};
};
struct FallingWater {
    unsigned target{},age{};
    Liquid water;
    double height(double releaseY) const;
};
struct SpillStep {
    unsigned checked{},transfers{},changed{},landings{};
    double releasedKg{},landedKg{};
};
struct SpillTile {
    double floor{};
    Liquid water{};
    unsigned walls{}; // positive X, negative X, positive Z, negative Z
};
// A bounded tray with a common overflow rim. Row major z * width + x.
// One tick is 1/60 s. Only the dry, closed outer boundary is implicit.
class SpillField {
    friend class BasinSpill; // install a validated retained bed without replaying pours
public:
    static constexpr double dt=1./60, gravity=9.81, tolerance=.0001;
    SpillField(unsigned width,unsigned depth,double pitch,double rim,
               std::span<const double> floors,SpillTank tank);
    unsigned width() const {return nx;}
    unsigned depth() const {return nz;}
    double pitch() const {return dx;}
    double rim() const {return top;}
    auto ticks() const {return clock;}
    const SpillTank &tank() const {return supply;}
    std::span<const FallingWater> falling() const {return packets;}
    auto overflow() const {return collected;}
    const SpillTile &tile(unsigned i) const {return cells.at(i);}
    double level(unsigned i) const;
    bool blocked(unsigned a,unsigned b) const;
    bool resting() const;
    size_t storageBytes() const;
    void valve(bool open) {supply.open=open;}
    void aim(unsigned target);
    void wall(unsigned a,unsigned b,bool closed);
    void setFloor(unsigned i,double elevation);
    void pour(unsigned i,Liquid &batch); // excess stays in batch
    SpillStep advance(bool fullSweep=false);
    save::Bytes checkpoint() const;
    static SpillField restore(records::View);
private:
    unsigned nx,nz;
    double dx,top;
    records::U64 clock{};
    SpillTank supply;
    std::vector<FallingWater> packets;
    Liquid collected{};
    std::vector<SpillTile> cells;
    std::vector<unsigned> awake;
    struct Stage { unsigned index; Liquid remaining,incoming; };
    std::vector<Stage> staged;
    std::vector<unsigned> slot,next;
    std::vector<FallingWater> airborne;
    void wake(unsigned);
    void mark(unsigned,std::vector<unsigned> &) const;
    unsigned direction(unsigned a,unsigned b) const;
    double capacity(unsigned i) const;
    unsigned neighbor(unsigned,unsigned direction) const;
};
} // namespace spatial
