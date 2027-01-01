#pragma once
#include "spatial.hpp"
#include <limits>

namespace spatial {
// A batch in transit or a cumulative receipt, referenced to liquid at 0 C.
struct Liquid {
    double kg{}, joules{};
    void validate() const;
    void add(Liquid);
    Liquid take(double mass);
};
// Open, well-mixed liquid at fixed atmospheric pressure. Enthalpy reference
// is liquid at 0 C. A receiver can consume the change in the export counters.
struct WaterPool {
    static constexpr double specificHeat = 4180, boilingC = 100, latent = 2257000;
    double kg{}, joules{}, exportedKg{}, exportedJ{};
    double degrees() const { return kg ? joules / (kg * specificHeat) : 0; }
    void validate() const;
    void pour(double kilograms, double celsius);
    Liquid withdraw(double kilograms);
    Liquid receive(Liquid, double capacityKg); // return unaccepted liquid
    struct Transfer {
        double acceptedJ, boiledKg, evaporatedKg;
    };
    // Caller debits only acceptedJ. surfaceKg is the sub-boiling evaporation
    // demand over this step, bounded by available liquid and energy.
    Transfer exchange(double offeredJ, double surfaceKg);
};

// Interior bounds run from the inside floor to the open rim. Gravity is -Y.
struct UprightVessel {
    unsigned id;
    Box inside;
    WaterPool &water;
    double area() const;
    double capacity() const;
    double level() const;
};
struct Delivery {
    unsigned receiver{}; // zero means no intersected opening
    Liquid excess;
};
Delivery fall(Vec source, Liquid, std::span<const UprightVessel>,
              double barrierY = -std::numeric_limits<double>::infinity());

// Signed volume in m³ for a fixed aperture and linear change of head with
// transferred volume. For two constant sections use 1/A + 1/B in m^-2.
double hydraulicVolume(double head, double inverseStorage, double effectiveArea, double gravity, double dt);
struct HydraulicOutlet {
    double area, coefficient;
    Liquid released{};
};
// Outlets share one discharge elevation in metres and atmospheric pressure.
void discharge(UprightVessel donor, double elevation, std::span<HydraulicOutlet>, double gravity, double dt);
// A controlled pour leaves rejected water in the source.
double transferWater(WaterPool &source, WaterPool &target, double capacityKg);

// Well-mixed vapour coupled to one thermally active surface and its wet film.
// Mass in kg, energies in J. Net exterior transfers are positive outward.
struct Moisture {
    double vapourKg{}, vapourJ{}, filmKg{}, surfaceJ{}, netOutKg{}, netOutJ{};
    struct Boundary {
        double volume, airC, outsideC, outsideRH, exchange; // m³, °C, °C, fraction, m³/s
        double capacity, area, exposed; // dry J/K, total m², fraction facing the room
    };
    static double saturation(double celsius); // kg/m³
    static Moisture initial(double volume, double temperature, double relative, double capacity);
    double relative(double volume, double airC) const;
    double surfaceC(double capacity) const;
    Liquid drain(double capacity, double retainedKg, double fraction);
    void validate() const;
    // Transfer the returned signed joules to the air's existing thermal owner.
    double advance(const Boundary &, double dt, double incomingKg, double incomingJ);
};
} // namespace spatial
