#pragma once
#include "aerosol.hpp"
#include "layers.hpp"
#include <limits>
#include <memory>

namespace spatial {
struct Combustion {
    double cutoff, full, watts, smokeRate, oxygenRate;
};
struct Reaction {
    double intensity, watts, smokeRate, oxygenRate;
};
// Fuel supply and ignition are host inputs, independent of air layer selection.
Reaction react(const Combustion &, double oxygen, bool ignited, double supply);
// Limit the oxygen-dependent reaction by a finite stock of usable energy.
// Commit the remainder only after all consumers accept the step.
struct Burn {
    double supply, remainingJ;
    Reaction rate;
};
Burn planBurn(const Combustion &, double oxygen, bool ignited, double availableJ, double seconds,
              double maxOxygenRate = std::numeric_limits<double>::infinity());
struct Profile {
    double base, area, blend;
    double boundary(const LayeredAir &) const;
};
struct AirSample {
    double degrees, oxygen, smoke;
    double transmission(double extinction, double metres = 1.) const;
};
AirSample sampleAir(const LayeredAir &, Profile, double elevation);

struct Vent {
    Aperture opening;      // exterior centre, indoor bottom/top for layer routing
    Vec normal;            // unit outward normal, horizontal or vertical
    double faceOffset = 0; // distance from centre to exterior sampling plane
};
struct Source {
    Combustion model{0, 1, 0, 0, 0};
    bool ignited = false;
    double supply = 1;
    bool upper = false;
    double lowHeatShare = .5;
    std::optional<size_t> exhaust;
    double captureFlow = 0, stackLift = 0;
    double thermalLift = 0; // density deficit from retained heat, independent of burn rate
};
struct Circulation {
    double rise, spillRise, coolTime, hotTime, mixing, flowMix, thermalMix;
};
struct Environment {
    Profile profile;
    ThermalShell shell;
    double minVolume, outside, oxygen;
    Vec wind, drift;
    Circulation circulation;
    Dispersion aerosol;
    Source source;
    std::vector<Vent> vents;
    std::shared_ptr<const Obstacles> obstacles;
    double lowExchangeWatts{}, highExchangeWatts{}; // signed imports from other thermal owners
    double wallExchangeWatts{};
};
struct Flow {
    std::vector<double> bands;
    LayerFlow low, high;
    double exchange = 0;
    std::vector<Emission> release;
    std::vector<Inlet> incoming;
    Reaction fire;
    double captured = 0;
    double pressure = 0; // relative to exterior, divided by density
    AirFeed lowFeed{}, highFeed{};
};
Flow airflow(const LayeredAir &, const Environment &);

struct Atmosphere {
    LayeredAir room{};
    Plumes plumes;
    double seconds = 0, emitted = 0, exhausted = 0, returned = 0;
    double collected = 0; // subset of returned drawn from outdoor parcels
    double heated = 0, lost = 0, oxygenIn = 0, oxygenOut = 0, oxygenUsed = 0;
    double exchanged{}, ventilated{}; // signed J received from solids and lost to gas transport
};
struct Region {
    Atmosphere &state;
    Environment inputs;
    Vec translation{};
    std::shared_ptr<const Domains> snapshot{};
    DomainId domain{};
    Rigid pose() const;
};
// One measured internal opening band, expressed in the first region's
// coordinates. Do not also include this opening in either exterior vent list.
struct AirLink {
    size_t from, to;
    Aperture band;
    std::optional<Vec> peerCentre{}; // second local anchor for domain links
};
struct NetworkFlow {
    std::vector<Flow> rooms;
    std::vector<double> links; // m³/s, positive from first region to second
};
NetworkFlow networkAirflow(std::span<const Region>, std::span<const AirLink>);
// Query all participating pools in current geometry, including paused edits.
double outdoorDensity(std::span<const Region>, Vec point);
// Synchronous step. Participants have unique owners. On failure no state is published.
void advanceAtmospheres(std::span<const Region>, double dt);
struct AtmosphereWork {
    double setupMs{}, airflowMs{}, roomsMs{}, collectMs{}, driftMs{};
    size_t samples{}, clouds{}, pairs{}, candidates{};
};
enum class OutdoorSearch { exhaustive, indexed, shared };
void advanceAtmospheres(std::span<const Region>, double dt, std::span<const AirLink>,
                        AtmosphereWork *totals = nullptr, OutdoorSearch = OutdoorSearch::exhaustive);
} // namespace spatial
