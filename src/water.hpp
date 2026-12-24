#pragma once

namespace spatial {
// Open, well-mixed liquid at fixed atmospheric pressure. Enthalpy reference
// is liquid at 0 C. Export is an explicit one-way vapour boundary.
struct WaterPool {
    static constexpr double specificHeat = 4180, boilingC = 100, latent = 2257000;
    double kg{}, joules{}, exportedKg{}, exportedJ{};
    double degrees() const { return kg ? joules / (kg * specificHeat) : 0; }
    void validate() const;
    void pour(double kilograms, double celsius);
    struct Transfer {
        double acceptedJ, boiledKg, evaporatedKg;
    };
    // Caller debits only acceptedJ. surfaceKg is the sub-boiling evaporation
    // demand over this step, bounded by available liquid and energy.
    Transfer exchange(double offeredJ, double surfaceKg);
};
} // namespace spatial
