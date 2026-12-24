#include "water.hpp"
#include "thermal.hpp"

namespace spatial {
namespace {
void checkWater(bool ok) {
    if (!ok)
        throw std::invalid_argument("invalid open water inventory or transfer");
}
} // namespace
void WaterPool::validate() const {
    checkWater(std::isfinite(kg + joules + exportedKg + exportedJ) && kg >= 0 && joules >= 0 &&
               joules <= kg * specificHeat * boilingC * (1 + 1e-12) && exportedKg >= 0 &&
               exportedJ >= exportedKg * latent * (1 - 1e-10) &&
               exportedJ <= exportedKg * (latent + specificHeat * boilingC) * (1 + 1e-10));
}
void WaterPool::pour(double mass, double temperature) {
    validate();
    checkWater(mass > 0 && temperature >= 0 && temperature <= boilingC);
    WaterPool next = *this;
    next.kg += mass;
    next.joules += mass * specificHeat * temperature;
    next.validate();
    *this = next;
}
WaterPool::Transfer WaterPool::exchange(double offered, double demand) {
    validate();
    checkWater(std::isfinite(offered) && std::isfinite(demand) && demand >= 0);
    if (!kg)
        return {};
    const double saturated = kg * specificHeat * boilingC;
    const double accepted = std::clamp(offered, -joules, (saturated - joules) + kg * latent);
    const double energy = joules + accepted;
    WaterPool next = *this;
    double boiled = 0, surface = 0;
    if (energy > saturated || (energy == saturated && offered > 0)) {
        // Cap at dry-out. Excess offered energy stays with the source.
        double fraction = phaseFraction(energy - saturated, kg * latent);
        boiled = offered >= (saturated - joules) + kg * latent ? kg : kg * fraction;
        next.kg -= boiled;
        next.joules = next.kg * specificHeat * boilingC;
    } else {
        // Escaping mass takes its sensible heat as well as latent energy.
        double perKg = latent + energy / kg;
        surface = std::min(demand, energy / perKg);
        next.kg -= surface;
        next.joules = std::max(0., energy - surface * perKg);
    }
    next.exportedKg += boiled + surface;
    next.exportedJ += energy - next.joules;
    next.validate();
    *this = next;
    return {accepted, boiled, surface};
}
namespace {
double gasEnthalpy(double celsius) {
    return WaterPool::latent + WaterPool::specificHeat * celsius;
}
} // namespace
double Moisture::saturation(double celsius) {
    checkWater(std::isfinite(celsius) && celsius >= 0 && celsius <= 100);
    // Magnus fit over liquid water. The range only uses this near room conditions
    // and to taper the sub-boiling surface flux.
    double pascals = 611.2 * std::exp(17.67 * celsius / (celsius + 243.5));
    return pascals / (461.5 * (273.15 + celsius));
}
Moisture Moisture::initial(double volume, double t, double rh, double capacity) {
    checkWater(volume > 0 && capacity > 0 && rh >= 0 && rh <= 1);
    double mass = volume * rh * saturation(t);
    Moisture state{mass, mass * gasEnthalpy(t), 0, capacity * t};
    state.validate();
    return state;
}
double Moisture::relative(double volume, double airC) const {
    checkWater(volume > 0 && std::isfinite(volume));
    return vapourKg / (volume * saturation(airC));
}
double Moisture::surfaceC(double capacity) const {
    checkWater(capacity > 0 && std::isfinite(capacity));
    return surfaceJ / (capacity + WaterPool::specificHeat * filmKg);
}
void Moisture::validate() const {
    checkWater(vapourKg >= 0 && filmKg >= 0 && surfaceJ >= 0 &&
               vapourJ >= vapourKg * gasEnthalpy(0) * (1 - 1e-9) &&
               vapourJ <= vapourKg * gasEnthalpy(100) * (1 + 1e-9) &&
               std::isfinite(vapourKg + vapourJ + filmKg + surfaceJ + std::abs(netOutKg) + std::abs(netOutJ)));
}
double Moisture::advance(const Boundary &b, double dt, double kg, double joules) {
    validate();
    checkWater(b.volume > 0 && b.area > 0 && b.exposed >= 0 && b.exposed <= 1 &&
               b.outsideRH >= 0 && b.outsideRH <= 1 && b.airC >= 0 && b.airC <= 100 &&
               b.exchange >= 0 && dt > 0 && dt * b.exchange <= b.volume &&
               std::isfinite(dt + b.volume + b.exchange + b.area) && kg >= 0 && joules >= 0 &&
               std::isfinite(kg + joules) && joules >= kg * gasEnthalpy(0) - 1e-7 &&
               joules <= kg * gasEnthalpy(100) + 1e-7);
    Moisture next = *this;
    // Advect old mixed gas. New emissions first become available next step.
    double swept = dt * b.exchange, fraction = swept / b.volume;
    double ambient = b.outsideRH * saturation(b.outsideC);
    double imported = swept * ambient;
    double netKg = fraction * vapourKg - imported;
    double netJ = fraction * vapourJ - imported * gasEnthalpy(b.outsideC);
    next.vapourKg -= netKg;
    next.vapourJ -= netJ;
    double t = surfaceC(b.capacity), area = b.area * b.exposed;
    double filmC = b.capacity + WaterPool::specificHeat * filmKg;
    checkWater(dt * (4 * area + 35 * b.area) <= filmC);
    double roomToSurface = dt * 4 * area * (b.airC - t);
    double exterior = dt * 35 * b.area * (t - b.outsideC);
    next.surfaceJ += roomToSurface - exterior;
    // Compare vapour partial pressure at the room temperature with saturation
    // at the cooler surface. Positive transfer deposits liquid and releases heat.
    double threshold = saturation(t) * (273.15 + t) / (273.15 + b.airC);
    double transfer = dt * .012 * area * (next.vapourKg / b.volume - threshold);
    double evaporate = std::min(filmKg, std::max(0., next.surfaceJ) / gasEnthalpy(t));
    transfer = std::clamp(transfer, -evaporate, next.vapourKg);
    double heat = transfer > 0 ? next.vapourJ * (transfer / next.vapourKg) : transfer * gasEnthalpy(t);
    next.filmKg += transfer;
    next.surfaceJ += heat;
    next.vapourKg -= transfer;
    next.vapourJ -= heat;
    // Retracted area can dry to the exterior. Do not discard its wet film.
    double dry = dt * .012 * (b.area - area) * std::max(0., saturation(t) - ambient);
    dry = std::min(dry, std::min(next.filmKg, std::max(0., next.surfaceJ) / gasEnthalpy(t)));
    next.filmKg -= dry;
    next.surfaceJ -= dry * gasEnthalpy(t);
    next.netOutKg += netKg + dry;
    next.netOutJ += netJ + exterior + dry * gasEnthalpy(t);
    // Sensible relaxation only. Latent energy stays with the vapour.
    double toAir = (next.vapourJ - next.vapourKg * gasEnthalpy(b.airC)) * std::min(1., dt / 2);
    next.vapourKg += kg;
    next.vapourJ += joules - toAir;
    next.validate();
    checkWater(next.surfaceC(b.capacity) <= 100);
    *this = next;
    return toAir - roomToSurface;
}
} // namespace spatial
