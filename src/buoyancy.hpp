#pragma once
#include "basin.hpp"
#include "records.hpp"
#include "transfer.hpp"

namespace spatial {
// One upright material assembly guided along Y. Open rectangular basin,
// instant hydrostatic adjustment, permeable guide and drained bed contact.
// Every exposed void must communicate with the pool. No trapped gas.
class Buoyancy {
    Box bounds;
    SettledBasin pool;
    MaterialAssembly body;
    Liquid spilled{};
    double velocity{}, mass{}, base{}, area{};
    std::uint64_t ticks{};

    // Derived from disjoint material supports. For draft d, displaced
    // volume on a band is volume + (d - height) * section.
    struct Band { double height, volume, section; };
    std::vector<Band> profile;
    struct Surface { double y, displaced; };
    Surface surface(double bottom) const;
    double submerged(double depth) const;
    double capacityKg(double bottom) const;
    void move(double bottom,double speed);
public:
    static constexpr double gravity=9.81, rho=SettledBasin::density, dt=1./60;
    Buoyancy(Box tank, MaterialAssembly stock, Liquid initial={});
    const MaterialAssembly &stock() const {return body;}
    Box tank() const {return bounds;}
    double seconds() const {return ticks*dt;}
    double bottom() const {return base+body.solid().body.pose().origin.y;}
    double speed() const {return velocity;}
    double kg() const {return mass;}
    double level() const {return surface(bottom()).y;}
    double displacedM3() const {return surface(bottom()).displaced;}
    double draft() const {return std::clamp(level()-bottom(),0.,profile.back().height);}
    double liftN() const {return displacedM3()*rho*gravity;}
    bool grounded() const {return bottom()<=bounds.lo.y;}
    bool resting() const;
    Liquid inventory() const {return pool.inventory();}
    Liquid spill() const {return spilled;}
    double m3() const {return inventory().kg/rho;}
    double spillM3() const {return spilled.kg/rho;}
    void pour(Liquid); // all excess goes to the spill receipt
    Liquid drain(double kg);
    void replace(MaterialAssembly stock); // external swap at equal base elevation and speed
    void depress(double distance);
    void advance();
    save::Bytes checkpoint() const;
    static Buoyancy restore(records::View);
};
} // namespace spatial
