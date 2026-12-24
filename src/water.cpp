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
} // namespace spatial
