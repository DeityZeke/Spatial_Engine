#include "spatial.hpp"

namespace spatial {
Rigid Rigid::rotation(Vec axis, double radians, Vec origin) {
    double norm = length(axis);
    if (!(norm > 0 && std::isfinite(norm) && std::isfinite(radians)))
        throw std::invalid_argument("invalid rotation");
    axis = {axis.x / norm, axis.y / norm, axis.z / norm};
    double c = std::cos(radians), s = std::sin(radians);
    auto rotate = [&](Vec v) { return v * c + cross(axis, v) * s + axis * (dot(axis, v) * (1 - c)); };
    Rigid pose{origin, rotate({1, 0, 0}), rotate({0, 1, 0}), rotate({0, 0, 1})};
    pose.validate();
    return pose;
}
void Rigid::validate() const {
    constexpr double eps = 1e-12;
    if (!(length(origin) <= 0x1p40 && std::abs(dot(x, x) - 1) <= eps && std::abs(dot(y, y) - 1) <= eps &&
          std::abs(dot(z, z) - 1) <= eps && std::abs(dot(x, y)) <= eps && length(cross(x, y) - z) <= eps))
        throw std::invalid_argument("invalid rigid frame");
}
Rigid Rigid::compose(const Rigid &child) const {
    validate();
    child.validate();
    Rigid result{point(child.origin), direction(child.x), direction(child.y), direction(child.z)};
    result.validate();
    return result;
}
Rigid Rigid::relativeTo(const Rigid &other) const {
    validate();
    other.validate();
    Rigid result{other.localPoint(origin), other.localDirection(x), other.localDirection(y),
                 other.localDirection(z)};
    result.validate();
    return result;
}
Box Rigid::bounds(Box local) const {
    validate();
    double scale = 1 + length(origin) + length(local.lo) + length(local.hi);
    if (!std::isfinite(scale) || local.lo.x > local.hi.x || local.lo.y > local.hi.y ||
        local.lo.z > local.hi.z)
        throw std::invalid_argument("invalid local bounds");
    Vec centre = (local.lo + local.hi) * .5, half = (local.hi - local.lo) * .5;
    auto radius = [&](int i) {
        // Enclose the projected half-width plus basis and rounding error.
        return std::abs(x[i]) * half.x + std::abs(y[i]) * half.y + std::abs(z[i]) * half.z + 8e-12 * scale;
    };
    Vec extent{radius(0), radius(1), radius(2)}, p = point(centre);
    if (!std::isfinite(length(p) + length(extent)))
        throw std::overflow_error("domain bounds overflow");
    return {p - extent, p + extent};
}

Domains::Domains(std::uint64_t revision, std::span<const Domain> input) : version(revision) {
    if (!version)
        throw std::invalid_argument("zero frame revision");
    entries.emplace(0, Entry{Domain{0, 0, {}, {}}, {}, Entry::resolved});
    for (auto &domain : input) {
        if (!entries.emplace(domain.id, Entry{domain}).second)
            throw std::invalid_argument("duplicate or reserved domain ID");
    }
    // Resolve parents first, including input in reverse hierarchy order.
    std::vector<Entry *> path;
    for (auto &[id, entry] : entries) {
        auto *node = &entry;
        while (node->state != Entry::resolved) {
            if (node->state == Entry::visiting)
                throw std::invalid_argument("domain cycle");
            node->state = Entry::visiting;
            path.push_back(node);
            auto parent = entries.find(node->domain.parent);
            if (parent == entries.end())
                throw std::invalid_argument("missing domain parent");
            node = &parent->second;
        }
        while (!path.empty()) {
            auto *child = path.back();
            path.pop_back();
            child->world = node->world.compose(child->domain.local);
            child->state = Entry::resolved;
            field.place(child->domain.geometry, child->world, child->domain.id);
            node = child;
        }
    }
    if (input.size() >= 64)
        field.indexPlacements();
}
} // namespace spatial
