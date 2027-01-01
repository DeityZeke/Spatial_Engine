#pragma once
#include "spatial.hpp"

namespace spatial {
// A fixed graph of equal-capacity thermal stores. Indices are stable for its
// lifetime. Contacts are undirected. Repeated edges are parallel conductors.
struct HeatContact {
    std::uint32_t a, b;
};
struct HeatPulse {
    std::uint32_t site;
    double joules;
};
struct NetworkStep {
    size_t evaluated{}, links{}, changed{};
    double supplied{}, exported{};
};
class HeatNetwork {
    using Index = std::uint32_t;
    std::vector<Index> offsets, neighbours;
    std::vector<double> energy, prepared, input;
    std::vector<Index> schedule, edits;
    std::vector<unsigned char> queued;
    size_t pending{}, modified{};
    double capacity, conduction, cooling;
    void wake(Index);

  public:
    // Joules above a fixed bath, initially zero. Coefficients in SI units.
    HeatNetwork(size_t sites, std::span<const HeatContact>, double joulesPerK, double wattsPerK,
                double bathWattsPerK, double seconds);
    NetworkStep advance(std::span<const HeatPulse> pulses = {}, bool fullSweep = false,
                        size_t evaluationBudget = SIZE_MAX);
    std::span<const double> joules() const { return energy; }
    double excessK(size_t i) const { return energy.at(i) / capacity; }
    std::span<const Index> changed() const { return std::span(edits).first(modified); }
    size_t scheduled() const { return pending; }
    size_t storageBytes() const;
};
} // namespace spatial
