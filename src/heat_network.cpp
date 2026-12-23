#include "heat_network.hpp"

namespace spatial {
HeatNetwork::HeatNetwork(size_t count, std::span<const HeatContact> edges, double c, double g, double bath,
                         double seconds)
    : capacity(c), conduction(g * seconds / c), cooling(bath * seconds / c) {
    if (!count || count > UINT32_MAX || edges.size() > UINT32_MAX / 2 ||
        !(c > 0 && seconds > 0 && g >= 0 && bath >= 0 && std::isfinite(c + seconds + conduction + cooling)))
        throw std::invalid_argument("invalid heat network");
    offsets.resize(count + 1);
    for (auto [a, b] : edges) {
        if (a >= count || b >= count || a == b)
            throw std::invalid_argument("invalid heat contact");
        ++offsets[a + 1];
        ++offsets[b + 1];
    }
    for (size_t i = 1; i <= count; i++) {
        if (offsets[i] * conduction + cooling > 1)
            throw std::invalid_argument("unstable network step");
        offsets[i] += offsets[i - 1];
    }
    neighbours.resize(edges.size() * 2);
    // Reuse the work queue for insertion offsets during construction.
    schedule.resize(count);
    for (auto [a, b] : edges) {
        neighbours[offsets[a] + schedule[a]++] = b;
        neighbours[offsets[b] + schedule[b]++] = a;
    }
    energy.resize(count);
    prepared.resize(count);
    input.resize(count);
    edits.resize(count);
    queued.resize(count);
}
size_t HeatNetwork::storageBytes() const {
    return sizeof(Index) *
               (offsets.capacity() + neighbours.capacity() + schedule.capacity() + edits.capacity()) +
           sizeof(double) * (energy.capacity() + prepared.capacity() + input.capacity()) + queued.capacity();
}
void HeatNetwork::wake(Index i) {
    if (!queued[i]) {
        queued[i] = 1;
        schedule[pending++] = i;
    }
}
NetworkStep HeatNetwork::advance(std::span<const HeatPulse> pulses, bool fullSweep, size_t budget) {
    NetworkStep work;
    for (auto [i, q] : pulses) {
        if (i >= energy.size() || !(q >= 0) || !std::isfinite(work.supplied += q))
            throw std::invalid_argument("invalid heat pulse");
    }
    size_t prior = pending;
    for (auto [i, q] : pulses) {
        wake(i);
        input[i] += q;
    }
    auto undo = [&] {
        for (auto p : pulses)
            input[p.site] = 0;
        while (pending > prior)
            queued[schedule[--pending]] = 0;
    };
    fullSweep |= pending == energy.size();
    work.evaluated = fullSweep ? energy.size() : pending;
    if (work.evaluated > budget) {
        undo();
        throw std::length_error("heat evaluation budget");
    }
    // Read one time level throughout. The ordering of neighbours never
    // changes, even when the order of the work queue changes.
    auto site = [&](size_t k) { return fullSweep ? Index(k) : schedule[k]; };
    for (size_t k = 0; k < work.evaluated; k++) {
        auto i = site(k);
        double loss = cooling * energy[i];
        double next = energy[i] - loss;
        work.exported += loss;
        for (auto j = offsets[i]; j < offsets[i + 1]; j++)
            next += conduction * (energy[neighbours[j]] - energy[i]);
        work.links += offsets[i + 1] - offsets[i];
        prepared[i] = next + input[i];
        if (!std::isfinite(prepared[i] / capacity) || !std::isfinite(work.exported)) {
            undo();
            throw std::overflow_error("heat network overflow");
        }
    }
    // Nothing after preparation can allocate or fail. Retain the last
    // published change list across any failed preparation.
    modified = 0;
    for (size_t k = 0; k < work.evaluated; k++) {
        auto i = site(k);
        if (prepared[i] != energy[i]) {
            energy[i] = prepared[i];
            edits[modified++] = i;
        }
    }
    while (pending)
        queued[schedule[--pending]] = 0;
    if (modified == energy.size()) {
        for (auto i : changed())
            wake(i);
    } else
        for (auto i : changed()) {
            wake(i);
            for (auto j = offsets[i]; j < offsets[i + 1]; j++)
                wake(neighbours[j]);
        }
    // A pulse can exactly cancel outgoing heat for one tick only.
    for (auto p : pulses) {
        input[p.site] = 0;
        wake(p.site);
    }
    work.changed = modified;
    return work;
}
} // namespace spatial
