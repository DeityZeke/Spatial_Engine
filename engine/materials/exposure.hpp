#pragma once
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace spatial {
// Optional consumer. The host chooses the response scale and consequences.
struct Exposure {
    double dose = 0, strain = 0;
    void advance(double concentration, double severity, double buildup, double recovery, double dt) {
        if (!(concentration >= 0 && severity >= 0 && severity <= 1 && buildup >= 0 && recovery >= 0 &&
              dt > 0 && std::isfinite(concentration + severity + buildup + recovery + dt)))
            throw std::invalid_argument("invalid exposure");
        dose += concentration * dt;
        strain = std::clamp(strain + dt * (buildup * severity - recovery * (1 - severity)), 0., 1.);
    }
};
} // namespace spatial
