#include "transfer.hpp"

namespace spatial {
namespace {
void require(bool valid) {
    if (!valid)
        throw std::invalid_argument("invalid radiant group");
}
Box support(const SolidOwner &owner) {
    require(owner && owner->pieces().empty() && owner->definitions().size() == 1);
    auto &body = owner->solid().body;
    auto &pose = body.pose();
    require(pose.x == Rigid{}.x && pose.y == Rigid{}.y && pose.z == Rigid{}.z &&
            body.field().regions.size() == 1);
    auto box = body.field().regions.front().support;
    return {box.lo + pose.origin, box.hi + pose.origin};
}
} // namespace

double RadiantExchange::Link::conductance(double aC, double bC) const {
    // Factor the fourth-power difference. This also gives the finite
    // equal-temperature limit for the explicit stability check.
    constexpr double sigma = 5.670374419e-8;
    double a = aC + 273.15, b = bC + 273.15;
    double g = area * sigma * (a + b) * (a * a + b * b);
    require(a >= 0 && b >= 0 && std::isfinite(g) && g >= 0);
    return g;
}
void RadiantExchange::validate(std::span<const SolidOwner> owners) const {
    require(owners.size() == group.size());
    for (size_t i = 0; i < group.size(); ++i)
        require(support(owners[i]) == group[i].bounds &&
                owners[i]->solid().body.field().domain == group[i].id);
}

RadiantExchange::RadiantExchange(std::span<const SolidOwner> owners, std::span<const double> emissivity,
                                 std::span<const Box> masks, unsigned samples) {
    require(owners.size() == emissivity.size() && samples && samples <= 32);
    for (size_t i = 0; i < owners.size(); ++i) {
        auto box = support(owners[i]);
        auto id = owners[i]->solid().body.field().domain;
        require(emissivity[i] >= 0 && emissivity[i] <= 1);
        for (auto &prior : group)
            require(prior.id != id);
        group.push_back({id, box, {}});
    }

    struct Face {
        size_t owner;
        SurfacePatch patch;
        double used{};
    };
    std::vector<Face> faces;
    std::vector<size_t> first{0};
    for (size_t i = 0; i < group.size(); ++i) {
        std::vector<Box> other(masks.begin(), masks.end());
        for (size_t j = 0; j < group.size(); ++j)
            if (i != j)
                other.push_back(group[j].bounds);
        auto &s = group[i];
        s.skin = surfaceExposure(s.bounds, other);
        for (auto &patch : s.skin.patches)
            faces.push_back({i, patch});
        first.push_back(faces.size());
    }

    // Each unordered face pair gets one visibility estimate. Opaque bodies
    // remain blockers even if their own infrared response is zero.
    std::vector<Link> raw;
    for (size_t i = 0; i < group.size(); ++i)
        for (size_t j = 0; j < i; ++j) {
            Scene blockers;
            for (auto box : masks)
                blockers.items.push_back({0, box, 0});
            for (size_t k = 0; k < group.size(); ++k)
                if (k != i && k != j)
                    blockers.items.push_back({0, group[k].bounds, 0});
            for (size_t a = first[i]; a < first[i + 1]; ++a) {
                for (size_t b = first[j]; b < first[j + 1]; ++b) {
                    double area = exchangeArea(faces[a].patch, faces[b].patch, blockers, samples).value();
                    if (!area)
                        continue;
                    faces[a].used += area;
                    faces[b].used += area;
                    raw.push_back({a, b, area});
                }
            }
        }

    // Close surfaces can overfill a patch under coarse quadrature. Scale
    // both directions together by the tighter endpoint's area budget.
    auto scale = [](const Face &f) { return std::min(1., f.patch.area() / f.used); };
    for (auto [a, b, area] : raw) {
        auto i = faces[a].owner, j = faces[b].owner;
        double effective = area * std::min(scale(faces[a]), scale(faces[b])) * emissivity[i] * emissivity[j];
        if (!effective)
            continue;
        if (paths.empty() || paths.back().a != i || paths.back().b != j)
            paths.push_back({i, j, 0});
        paths.back().area += effective;
    }
}
} // namespace spatial
