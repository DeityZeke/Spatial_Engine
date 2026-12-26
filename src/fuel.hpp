#pragma once
#include "air_field.hpp"

namespace spatial {
// Per kg of reference fuel consumed. Defaults approximate the net mass
// loss in NIST Test14_2woodCrib_r1. Extra water is relative to that basis.
struct FuelProperties {
    double joules=16.80e6, oxygenKg=1.244, sootKg=.00210;
    double addedWaterKg=0, waterC=20;
    // Scenario assumptions, applied to heat remaining after drying.
    double radiantShare=.30, materialShare=.10;
    double cutoff=.145, full=.18;
};

struct FuelUse {
    double fuelKg,waterKg,oxygenKg,sootKg;
    double releasedJ,dryingJ,airJ,radiantJ,materialJ;
};

// The solver owns the remaining air-energy equivalent. Retain this
// conversion alongside the field for the lifetime of the charge.
class FuelCharge {
    FuelProperties fuel;
    double drying,air;
  public:
    explicit FuelCharge(FuelProperties p={});
    static constexpr double oxygenKgPerM3=101325*.032/(8.314462618*298.15);
    // Only use in a field dedicated to grams of soot, never legacy tracer.
    Burner burner(Vec position,double fuelKg,double kgPerSecond) const;
    FuelUse use(double deliveredAirJ) const;
    const FuelProperties &properties() const {return fuel;}
    static constexpr double sootExtinction=8.7;
    static double transmission(double gramsPerM3,double metres,double m2PerGram=sootExtinction);
};
} // namespace spatial
