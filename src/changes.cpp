#include "changes.hpp"
#include <limits>

namespace spatial {
namespace {
void validate(Box b) {
    if (!std::isfinite(length(b.lo) + length(b.hi)) || b.lo.x > b.hi.x || b.lo.y > b.hi.y || b.lo.z > b.hi.z)
        throw std::invalid_argument("invalid change extent");
}
std::optional<Support> cover(std::span<const Item> items, const Rigid &pose) {
    if (items.empty())
        return {};
    auto b = items.front().bounds();
    for (auto &item : items) {
        auto part = item.bounds();
        validate(part);
        b.lo = {std::min(b.lo.x, part.lo.x), std::min(b.lo.y, part.lo.y), std::min(b.lo.z, part.lo.z)};
        b.hi = {std::max(b.hi.x, part.hi.x), std::max(b.hi.y, part.hi.y), std::max(b.hi.z, part.hi.z)};
    }
    return Support{b, pose};
}
} // namespace
Support::Support(Box b, const Rigid &pose) : local(b), world(pose.bounds(b)) {}
bool overlaps(Box a, Box b) {
    for (int axis = 0; axis < 3; axis++)
        if (a.hi[axis] < b.lo[axis] || a.lo[axis] > b.hi[axis])
            return false;
    return true;
}
Journal::Journal(Revision revision) : head(revision) {
    if (!head)
        throw std::invalid_argument("reserved revision");
}
Journal Journal::stage(Revision expected, std::uint64_t origin, std::vector<Change> changes) const {
    if (expected != head || head == std::numeric_limits<Revision>::max() || changes.empty())
        throw std::invalid_argument("invalid journal transition");
    for (auto &change : changes) {
        if (!change.domain || (!change.before && !change.after) ||
            (change.channel == Channel::pose && (!change.before || !change.after)))
            throw std::invalid_argument("missing change identity or extent");
        for (auto *side : {&change.before, &change.after})
            if (*side) {
                validate((*side)->local);
                validate((*side)->world);
            }
    }
    Journal next(head + 1);
    next.history.reserve(std::min(history.size() + 1, capacity));
    next.history.insert(next.history.end(), history.begin() + (history.size() == capacity), history.end());
    next.history.push_back({head, head + 1, origin, std::move(changes)});
    return next;
}
bool Journal::affects(Revision since, DomainId domain, std::initializer_list<Channel> channels,
                      std::optional<Box> region) const {
    if (since > head)
        throw std::invalid_argument("future observation");
    if (region)
        validate(*region);
    if (since == head)
        return false;
    if (history.empty() || since < history.front().from)
        return true;
    auto touches = [&](const std::optional<Support> &s) {
        return s && (!region || overlaps(*region, domain ? s->local : s->world));
    };
    for (auto &commit : history) {
        if (commit.to <= since)
            continue;
        for (auto &c : commit.changes) {
            if (domain && c.domain != domain)
                continue;
            if (std::find(channels.begin(), channels.end(), c.channel) == channels.end())
                continue;
            if (touches(c.before) || touches(c.after))
                return true;
        }
    }
    return false;
}
std::optional<Change> comparePart(DomainId id, const Rigid &pose, const Scene &before, const Scene &after) {
    if (!id || !before.unavailable.empty() || !after.unavailable.empty())
        throw std::invalid_argument("incomplete geometry edit");
    std::span<const Item> a = before.items, b = after.items;
    while (!a.empty() && !b.empty() && a.front() == b.front()) {
        a = a.subspan(1);
        b = b.subspan(1);
    }
    while (!a.empty() && !b.empty() && a.back() == b.back()) {
        a = a.first(a.size() - 1);
        b = b.first(b.size() - 1);
    }
    if (a.empty() && b.empty())
        return {};
    bool paint = std::equal(a.begin(), a.end(), b.begin(), b.end(),
                            [](const Item &l, const Item &r) { return l.id == r.id && l.shape == r.shape; });
    return Change{id, paint ? Channel::appearance : Channel::geometry, cover(a, pose), cover(b, pose)};
}
} // namespace spatial
