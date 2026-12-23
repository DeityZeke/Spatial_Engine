#include "spatial.hpp"
#include "placement_tree.hpp"
#include <bit>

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

const Domain &PlacementTree::get(DomainId id) const {
    auto node = this;
    while (node->left)
        node = id <= node->left->last ? node->left.get() : node->right.get();
    auto bit = 1u << (id & 15);
    if ((node->first >> 4) != (id >> 4) || !(node->present & bit))
        throw std::out_of_range("unknown domain");
    return node->records[std::popcount(node->present & (bit - 1))].domain;
}
void PlacementTree::collect(std::vector<Domain> &out) const {
    if (left) {
        left->collect(out);
        right->collect(out);
    }
    for (auto &record : records)
        out.push_back(record.domain);
}
const Domain &Domains::get(DomainId id) const {
    if (id && field.directory)
        return field.directory->get(id);
    return entries.at(id).domain;
}
const Rigid &Domains::world(DomainId id) const {
    if (id && field.directory)
        return get(id).local;
    return entries.at(id).world;
}

namespace {
struct Edit {
    DomainId id;
    const Domain *value; // null removes an existing record
};
std::vector<Edit> ordered(std::span<const Domain> input, std::span<const DomainId> removals) {
    std::vector<Edit> edits;
    edits.reserve(input.size() + removals.size());
    for (auto &d : input)
        edits.push_back({d.id, &d});
    for (auto id : removals)
        edits.push_back({id, nullptr});
    auto less = [](auto a, auto b) { return a.id < b.id; };
    if (!std::is_sorted(edits.begin(), edits.end(), less))
        std::sort(edits.begin(), edits.end(), less);
    for (size_t i = 0; i < edits.size(); ++i)
        if (!edits[i].id || (i && edits[i - 1].id == edits[i].id))
            throw std::invalid_argument("repeated or reserved domain edit");
    return edits;
}
void include(std::optional<Box> &bound, const std::optional<Box> &other) {
    if (!other)
        return;
    if (!bound) {
        bound = other;
        return;
    }
    auto &a = bound->lo, &b = bound->hi;
    auto &c = other->lo, &d = other->hi;
    a = {std::min(a.x, c.x), std::min(a.y, c.y), std::min(a.z, c.z)};
    b = {std::max(b.x, d.x), std::max(b.y, d.y), std::max(b.z, d.z)};
}
using Tree = PlacementTree;
Tree::Ptr apply(const Tree::Ptr &prior, std::span<const Edit> edits, DomainWork &cost) {
    if (edits.empty()) {
        if (prior)
            cost.reused += prior->count;
        return prior;
    }
    DomainId lo = edits.front().id, hi = edits.back().id;
    if (prior) {
        lo = std::min(lo, prior->first);
        hi = std::max(hi, prior->last);
    }
    auto bit = std::bit_floor(lo ^ hi);
    if (bit >= 16) {
        // Split at the highest differing bit. An insertion may introduce
        // a new prefix above the old root, including across bit 63.
        auto leftOf = [&](DomainId id) { return !(id & bit); };
        auto n = std::partition_point(edits.begin(), edits.end(), [&](auto e) { return leftOf(e.id); }) -
                 edits.begin();
        Tree::Ptr a, b;
        if (prior) {
            if (leftOf(prior->last))
                a = prior;
            else if (!leftOf(prior->first))
                b = prior;
            else {
                a = prior->left;
                b = prior->right;
            }
        }
        a = apply(a, edits.first(n), cost);
        b = apply(b, edits.subspan(n), cost);
        if (!a || !b)
            return a ? a : b;
        auto node = std::make_shared<Tree>();
        node->first = a->first;
        node->last = b->last;
        node->count = a->count + b->count;
        node->bytes = sizeof(Tree) + a->bytes + b->bytes;
        node->bounds = a->bounds;
        include(node->bounds, b->bounds);
        node->left = std::move(a);
        node->right = std::move(b);
        ++cost.branches;
        return node;
    }
    unsigned present = prior ? prior->present : 0;
    for (auto [id, d] : edits) {
        auto mask = 1u << (id & 15);
        if (d)
            present |= mask;
        else {
            if (!(present & mask))
                throw std::invalid_argument("removing unknown domain");
            present &= ~mask;
        }
    }
    ++cost.rebuilt;
    if (!present)
        return {};
    auto leaf = std::make_shared<Tree>();
    leaf->present = present;
    std::span<const Tree::Record> old;
    if (prior)
        old = prior->records;
    leaf->records.reserve(std::popcount(present));
    auto keep = [&] {
        leaf->records.push_back(old.front());
        old = old.subspan(1);
    };
    for (auto [id, d] : edits) {
        while (!old.empty() && old.front().domain.id < id)
            keep();
        if (!old.empty() && old.front().domain.id == id)
            old = old.subspan(1);
        if (!d)
            continue;
        d->local.validate();
        auto box = d->geometry ? d->geometry->bounds() : std::nullopt;
        if (box)
            box = d->local.bounds(*box);
        leaf->records.push_back({*d, box});
    }
    while (!old.empty())
        keep();
    for (auto &record : leaf->records)
        include(leaf->bounds, record.bounds);
    leaf->first = leaf->records.front().domain.id;
    leaf->last = leaf->records.back().domain.id;
    leaf->count = leaf->records.size();
    leaf->bytes = sizeof(Tree) + leaf->records.capacity() * sizeof(Tree::Record);
    return leaf;
}
bool hierarchical(std::span<const Domain> input) {
    return std::any_of(input.begin(), input.end(), [](auto &d) { return d.parent != 0; });
}
} // namespace

std::shared_ptr<const Domains> Domains::paged(std::uint64_t revision, std::span<const Domain> input) {
    if (hierarchical(input))
        return std::make_shared<const Domains>(revision, input);
    auto result = std::make_shared<Domains>(revision, std::span<const Domain>{});
    DomainWork cost;
    result->field.directory = apply({}, ordered(input, {}), cost);
    return result;
}
std::shared_ptr<const Domains> Domains::updated(std::uint64_t expected, std::span<const Domain> input,
                                                std::span<const DomainId> removals, DomainWork *work) const {
    if (version != expected || version == UINT64_MAX)
        throw std::invalid_argument("invalid frame revision");
    auto edits = ordered(input, removals);
    DomainWork cost;
    std::shared_ptr<const Domains> result;
    if (entries.size() == 1 && !hierarchical(input)) {
        auto next = std::make_shared<Domains>(version + 1, std::span<const Domain>{});
        // A dense range covering all existing IDs is a complete replacement.
        // Equal cardinality alone would lose sparse untouched records.
        const auto &old = field.directory;
        cost.full = old && removals.empty() && !edits.empty() && edits.front().id <= old->first &&
                    edits.back().id >= old->last && edits.back().id - edits.front().id == edits.size() - 1;
        next->field.directory = apply(cost.full ? Tree::Ptr{} : old, edits, cost);
        result = std::move(next);
    } else {
        // A parent or topology change can invalidate arbitrary descendants.
        // Resolve the final set together, independent of input order.
        std::vector<Domain> all;
        if (field.directory)
            field.directory->collect(all);
        else
            for (auto &[id, entry] : entries)
                if (id)
                    all.push_back(entry.domain);
        std::vector<Domain> merged;
        merged.reserve(all.size() + input.size());
        auto next = all.begin();
        for (auto [id, d] : edits) {
            while (next != all.end() && next->id < id)
                merged.push_back(*next++);
            if (next != all.end() && next->id == id)
                ++next;
            else if (!d)
                throw std::invalid_argument("removing unknown domain");
            if (d)
                merged.push_back(*d);
        }
        merged.insert(merged.end(), next, all.end());
        result = paged(version + 1, merged);
        cost.full = true;
    }
    if (work)
        *work = cost;
    return result;
}
} // namespace spatial
