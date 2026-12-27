#include "basin.hpp"
#include <iterator>
#include <numeric>

namespace spatial {
namespace {
void require(bool ok) {
    if (!ok)
        throw std::invalid_argument("invalid settled basin geometry or transfer");
}

// A nondecreasing path from the lowest floor to each column ensures all
// positive-depth columns communicate at *every* possible fill elevation.
// Starting from the minimum, visit each column once. A point touch is sealed.
void checkConnected(const std::vector<Box> &columns, size_t lowest) {
    enum Visit : unsigned char { unseen, queued, checked };
    std::vector<Visit> state(columns.size());
    std::vector<size_t> queue;
    queue.reserve(columns.size());
    queue.push_back(lowest);
    state[lowest] = queued;
    for (size_t i = 0; i < queue.size(); ++i) {
        auto a = columns[queue[i]];
        state[queue[i]] = checked;
        for (size_t j = 0; j < columns.size(); ++j) {
            if (state[j] == checked)
                continue;
            auto b = columns[j];
            double x = std::min(a.hi.x,b.hi.x) - std::max(a.lo.x,b.lo.x);
            double z = std::min(a.hi.z,b.hi.z) - std::max(a.lo.z,b.lo.z);
            require(x <= 0 || z <= 0);
            if (state[j] == unseen && b.lo.y >= a.lo.y && ((x == 0 && z > 0) || (z == 0 && x > 0))) {
                state[j] = queued;
                queue.push_back(j);
            }
        }
    }
    require(queue.size() == columns.size());
}

void credit(Liquid &inventory, Liquid batch) {
    Liquid before = inventory;
    inventory.add(batch);
    // Reject transfers that would swallow an entire positive contribution.
    auto visible = [](double a, double b, double sum) {
        return !a || !b || sum > std::max(a,b);
    };
    require(visible(before.kg,batch.kg,inventory.kg) &&
            visible(before.joules,batch.joules,inventory.joules));
}
} // namespace

SettledBasin::SettledBasin(std::vector<Box> interior, double gravity)
    : columns(std::move(interior)), g(gravity) {
    require(!columns.empty() && std::isfinite(g) && g > 0);
    double rim = columns.front().hi.y;
    for (auto [lo,hi] : columns)
        require(std::isfinite(length(lo) + length(hi)) && hi.y == rim &&
                hi.y > lo.y && hi.x > lo.x && hi.z > lo.z);

    // Sort indices to keep the caller's original column addresses for edits.
    std::vector<size_t> order(columns.size());
    std::iota(order.begin(),order.end(),size_t{0});
    std::sort(order.begin(),order.end(),[&](size_t i, size_t j) {
        double a = columns[i].lo.y, b = columns[j].lo.y;
        return a == b ? i < j : a < b;
    });
    checkConnected(columns,order.front());
    double volume = 0, area = 0;
    for (size_t i : order) {
        auto [lo,hi] = columns[i];
        if (curve.empty() || lo.y > curve.back().floor) {
            if (!curve.empty()) {
                volume += area * (lo.y - curve.back().floor);
                require(volume > curve.back().volumeAtFloor);
            }
            curve.push_back({lo.y,area,volume});
        }
        area += (hi.x - lo.x) * (hi.z - lo.z);
        require(area > curve.back().area);
        curve.back().area = area;
    }
    capacityM3 = volume + area * (rim - curve.back().floor);
    require(capacityM3 > volume && std::isfinite(capacityKg()) &&
            std::isfinite(density * g * (rim - curve.front().floor)));
}

double SettledBasin::volumeBelow(double elevation) const {
    require(std::isfinite(elevation));
    if (elevation <= curve.front().floor)
        return 0;
    if (elevation >= columns.front().hi.y)
        return capacityM3;
    auto &b = *std::prev(std::upper_bound(curve.begin(),curve.end(),elevation,
        [](double y, const Band &band) { return y < band.floor; }));
    return b.volumeAtFloor + b.area * (elevation - b.floor);
}

double SettledBasin::level() const {
    if (stored.kg == capacityKg())
        return columns.front().hi.y;
    double volume = stored.kg / density;
    auto &b = *std::prev(std::upper_bound(curve.begin(),curve.end(),volume,
        [](double v, const Band &band) { return v < band.volumeAtFloor; }));
    return b.floor + (volume - b.volumeAtFloor) / b.area;
}

std::optional<SettledBasin::Sample> SettledBasin::sample(Vec point) const {
    require(std::isfinite(length(point)));
    for (auto &column : columns)
        if (column.contains(point)) {
            double depth = std::max(0.,level() - point.y);
            return Sample{depth,density * g * depth};
        }
    return {};
}

void SettledBasin::pour(Liquid &batch) {
    Liquid remainder = batch, next = stored;
    double free = capacityKg() - stored.kg;
    auto accepted = remainder.take(std::min(free,batch.kg));
    require(!accepted.kg || remainder.kg < batch.kg);
    credit(next,accepted);
    if (accepted.kg == free || next.kg > capacityKg())
        next.kg = capacityKg();
    next.validate();
    stored = next;
    batch = remainder;
}

void SettledBasin::drain(double kg, Liquid &receiver) {
    Liquid next = stored, out = receiver;
    credit(out,next.take(kg));
    require(!kg || next.kg < stored.kg);
    next.validate();
    stored = next;
    receiver = out;
}

void SettledBasin::setFloor(size_t column, double elevation, Liquid &overflow) {
    require(column < columns.size());
    auto edited = columns;
    edited[column].lo.y = elevation;
    SettledBasin next(std::move(edited),g);
    Liquid displaced = stored, out = overflow;
    next.stored = displaced.take(std::min(stored.kg,next.capacityKg()));
    next.stored.validate();
    credit(out,displaced);
    *this = std::move(next);
    overflow = out;
}
} // namespace spatial
