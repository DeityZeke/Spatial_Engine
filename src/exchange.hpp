#pragma once
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace spatial {
// SI inputs. Integrated energy for two lumped thermal bodies in isolation.
inline double heatTransfer(double t1, double t2, double c1, double c2, double conductance, double dt) {
    if (!(c1 > 0 && c2 > 0 && conductance >= 0 && dt >= 0))
        throw std::invalid_argument("thermal parameters");
    double inverse = 1 / c1 + 1 / c2;
    return (t1 - t2) * (-std::expm1(-dt * conductance * inverse)) / inverse;
}
struct Capture {
    double stored, overflow;
};
inline Capture rain(double stored, double capacity, double area, double metresPerSecond, double dt) {
    if (!(stored >= 0 && capacity >= stored && area >= 0 && metresPerSecond >= 0 && dt >= 0))
        throw std::invalid_argument("collector parameters");
    double total = stored + area * metresPerSecond * dt;
    return {std::min(capacity, total), std::max(0., total - capacity)};
}
// Well-mixed zone with balanced replacement air, constant sources and zero outside tracer.
inline double ventilate(double amount, double source, double volume, double flow, double dt) {
    if (!(volume > 0 && flow >= 0 && dt >= 0))
        throw std::invalid_argument("exchange parameters");
    if (flow == 0)
        return amount + source * dt;
    double k = flow / volume;
    return amount * std::exp(-k * dt) + source * (-std::expm1(-k * dt)) / k;
}
} // namespace spatial
