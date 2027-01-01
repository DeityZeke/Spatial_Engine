#pragma once
#include "spatial.hpp"

namespace spatial::mechanics {
// A normal on supported rotors. Each signed arm is the normal velocity
// per rad/s on that axis. Only compression is available.
struct RotorLimit {
    Vec arms;
    double minimumSpeed{}; // -remaining gap / step
};
struct RotorSolution {
    Vec speed;
    std::array<double,32> impulse{}; // in caller order
    double resistance{}; // signed angular impulse on axis 2
};
// Momentum already includes external drive. The last axis has a bounded
// passive resistance, including static hold. All constraints act together.
RotorSolution solveRotors(Vec inertia,Vec momentum,std::span<const RotorLimit>,double capacity);
}
