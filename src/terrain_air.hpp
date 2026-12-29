#pragma once
#include "geology.hpp"

namespace spatial {
// Bounded, constant-density mean flow in the available GEO1 cells.
// Terrain owns occupancy. Only the physical clock and horizontal drive
// evolve. The projected unit responses can be rebuilt from geometry.
class TerrainAir {
public:
    struct Work {
        size_t cells{},faces{},iterations{},rows{};
        double imbalance{}; // maximum absolute unit response residual, m3/s
    };
    explicit TerrainAir(const Geology &,Box);
    void advance(); // one 60 Hz world step
    void setWind(Vec); // target horizontal wind in m/s, magnitude up to 16
    Vec wind() const {return target;}
    Vec driving() const {return current;}
    double seconds() const {return double(ticks)/60;}
    Box bounds() const {return box;}
    Revision revision() const {return seen;}
    // Use one geological history. Stage a copy with each edit. A previously
    // released response is reinstated on successful synchronization.
    bool sync(const Geology &);
    void release() {response.reset();}
    bool resident() const {return bool(response);}
    std::optional<Vec> velocity(Vec point) const; // null outside or in rock
    // Signed normal volume per second through a unit face at its low corner.
    double flux(int axis,Vec lowerFace) const;
    Work work() const;
    size_t storageBytes() const;
    save::Bytes checkpoint(const Geology &) const;
    static TerrainAir restore(records::View,const Geology &);
private:
    struct Response;
    Box box;
    Vec target{},current{};
    records::U64 ticks{};
    Revision seen{};
    int extent,depth;
    unsigned seed;
    records::U32 signature;
    std::shared_ptr<const Response> response;
};
}
