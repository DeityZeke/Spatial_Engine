#pragma once
#include "records.hpp"
#include "water.hpp"

namespace spatial {

// Two finite stores. A positive area gives a vented vertical column whose
// floor is the port datum. Zero selects a pressure-regulated end with no
// level contribution. Neither store admits overflow or negative inventory.
struct PipeTank {
    double area,capacityKg;
    Liquid water;
    double level() const {return area?water.kg/(1000*area):0.;}
};
struct Bore {
    double length,diameter,effectiveArea; // metres, metres, m² at full opening
    double area() const;
    double capacityKg() const {return 1000*area()*length;}
};
struct PipeStep {
    double signedKg{},pressureWorkJ{},headLossJ{};
    Liquid delivered; // receipt for diagnostics, already owned by the receiver
};

// One completely filled path with reversible plug displacement. Pressure
// equilibrates immediately in this approximation. Composition travels in
// longitudinal order. No free surface, gas, partial prime or inertia inside.
class WaterLine {
    Bore bore_;
    std::array<PipeTank,2> ends_;
    std::vector<Liquid> runs_; // left to right, independent of flow direction
    double valve_{},bias_{},time_{};
    void validate() const;
    Liquid displace(Liquid incoming,bool reverse);
    WaterLine(Bore b,PipeTank a,PipeTank z):bore_(b),ends_{a,z} {}
public:
    WaterLine(Bore,PipeTank left,PipeTank right,std::vector<Liquid> prime);
    const Bore &bore() const {return bore_;}
    const PipeTank &tank(unsigned i) const {return ends_.at(i);}
    std::span<const Liquid> contents() const {return runs_;}
    Liquid inventory() const;
    double seconds() const {return time_;}
    double opening() const {return valve_;}
    double pressureHead() const {return bias_;}
    double head() const {return ends_[0].level()-ends_[1].level()+bias_;}
    double rate() const; // instantaneous kg/s, positive toward the right
    bool broken() const {return runs_.empty();}
    void control(double fraction,double pressureHeadM);
    PipeStep advance(double seconds=1./60);
    // Isolate both ends first. A receiver must accept the entire batch.
    void rupture(Liquid &collector,double capacityKg);
    save::Bytes checkpoint() const;
    static WaterLine restore(records::View);
};
} // namespace spatial
