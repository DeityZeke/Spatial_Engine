#pragma once
#include <cstddef>
#include <span>
#include <vector>

namespace spatial {
// Node zero is the common exterior. Positive rates run from 'from' to 'to'.
// Head and node pressures are divided by air density (m²/s²).
struct PressureEdge {
    std::size_t from, to;
    double area, head;
};
struct PressureSolution {
    std::vector<double> pressure, rate;
};
PressureSolution balanceNetwork(std::size_t rooms, std::span<const PressureEdge> edges);
} // namespace spatial
