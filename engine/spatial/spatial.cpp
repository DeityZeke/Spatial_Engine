#include "spatial.hpp"
#include "placement_tree.hpp"
#include "bounds_query.hpp"
#include <numeric>
#include <limits>

namespace spatial {
Cell index(double m) {
    double scaled = m / pitch;
    if (!std::isfinite(scaled) || scaled < -limit || scaled >= limit)
        throw std::out_of_range("grid coordinate");
    return Cell(std::floor(scaled));
}
Box GridBox::bounds() const {
    for (int i = 0; i < 3; ++i)
        if (lo[i] < -limit || hi[i] > limit || lo[i] >= hi[i])
            throw std::out_of_range("grid extent");
    return {{lo[0] * pitch, lo[1] * pitch, lo[2] * pitch}, {hi[0] * pitch, hi[1] * pitch, hi[2] * pitch}};
}
std::uint64_t GridBox::count() const {
    bounds();
    std::uint64_t n = 1;
    for (int i = 0; i < 3; i++) {
        auto side = std::uint64_t(hi[i] - lo[i]);
        if (n > std::numeric_limits<std::uint64_t>::max() / side)
            throw std::overflow_error("cell count");
        n *= side;
    }
    return n;
}
std::vector<GridBox> GridBox::subtract(const GridBox &cut) const {
    bounds();
    cut.bounds();
    for (int i = 0; i < 3; i++)
        if (lo[i] >= cut.hi[i] || hi[i] <= cut.lo[i])
            return {*this};
    auto core = *this;
    std::vector<GridBox> result;
    for (int i = 0; i < 3; i++) {
        if (core.lo[i] < cut.lo[i]) {
            auto slab = core;
            slab.hi[i] = cut.lo[i];
            result.push_back(slab);
            core.lo[i] = cut.lo[i];
        }
        if (core.hi[i] > cut.hi[i]) {
            auto slab = core;
            slab.lo[i] = cut.hi[i];
            result.push_back(slab);
            core.hi[i] = cut.hi[i];
        }
    }
    return result;
}

namespace {
constexpr double inf = std::numeric_limits<double>::infinity();
double intersect(Box b, Vec o, Vec d, double reach, bool gap = false) {
    double entry = -inf, exit = inf;
    for (int i = 0; i < 3; i++) {
        if (d[i] == 0) {
            if (o[i] < b.lo[i] || o[i] >= b.hi[i])
                return inf;
            continue;
        }
        double a = (b.lo[i] - o[i]) / d[i], z = (b.hi[i] - o[i]) / d[i];
        entry = std::max(entry, std::min(a, z));
        exit = std::min(exit, std::max(a, z));
        if (entry > reach || entry >= exit)
            return inf;
    }
    if (exit < 0)
        return inf;
    return gap ? std::max(0., entry) : entry < 0 ? exit : entry;
}
double intersect(GridBox g, Vec o, Vec d, double reach) {
    return intersect(g.bounds(), o, d, reach);
}
double intersect(const Triangle &t, Vec o, Vec d, double reach) {
    Vec n = cross(t.b - t.a, t.c - t.a);
    double det = dot(n, d);
    if (det == 0)
        return inf;
    double r = dot(n, t.a - o) / det;
    if (r < 0 || r > reach)
        return inf;
    // Project along the ray onto its dominant coordinate plane. Each
    // shared edge uses the same two endpoint projections in reverse.
    int k = std::abs(d.x) > std::abs(d.y) ? 0 : 1;
    if (std::abs(d.z) > std::abs(d[k]))
        k = 2;
    int i = (k + 1) % 3, j = (k + 2) % 3;
    struct Point { double x, y; };
    auto project = [&](Vec a) {
        return Point{a[i] * d[k] - a[k] * d[i], a[j] * d[k] - a[k] * d[j]};
    };
    auto edge = [](Point a, Point b) {
        // Round both products before subtraction to preserve antisymmetry.
        double left = a.x * b.y;
        double right = a.y * b.x;
        return left - right;
    };
    auto a = project(t.a - o), b = project(t.b - o), c = project(t.c - o);
    double ab = edge(a, b), bc = edge(b, c), ca = edge(c, a);
    if ((ab < 0 || bc < 0 || ca < 0) && (ab > 0 || bc > 0 || ca > 0))
        return inf;
    return r;
}
} // namespace
namespace {
Box unite(Box a, Box b) {
    return {{std::min(a.lo.x, b.lo.x), std::min(a.lo.y, b.lo.y), std::min(a.lo.z, b.lo.z)},
            {std::max(a.hi.x, b.hi.x), std::max(a.hi.y, b.hi.y), std::max(a.hi.z, b.hi.z)}};
}
Box extent(const Item &item) {
    if (auto *g = std::get_if<GridBox>(&item.shape))
        return g->bounds();
    if (auto *b = std::get_if<Box>(&item.shape))
        return *b;
    const auto &t = std::get<Triangle>(item.shape);
    return unite(unite({t.a, t.a}, {t.b, t.b}), {t.c, t.c});
}
// Closed broad phase retains flat triangles and grazing candidates.
bool crosses(Box b, Vec o, Vec d, double end) {
    double start = 0;
    for (int i = 0; i < 3; i++) {
        if (!d[i]) {
            if (o[i] < b.lo[i] || o[i] > b.hi[i])
                return false;
        } else {
            double a = (b.lo[i] - o[i]) / d[i], z = (b.hi[i] - o[i]) / d[i];
            start = std::max(start, std::min(a, z));
            end = std::min(end, std::max(a, z));
        }
    }
    return start <= end;
}
} // namespace
Box Item::bounds() const {
    return extent(*this);
}
namespace {
void buildTree(auto &tree, auto &items, auto extent, size_t first, size_t end) {
    size_t id = tree.size();
    Box bounds = extent(items[first]);
    for (size_t i = first + 1; i < end; i++)
        bounds = unite(bounds, extent(items[i]));
    tree.push_back({bounds, id + 1, first, end - first});
    if (end - first <= 6)
        return;
    Vec size = bounds.hi - bounds.lo;
    int axis = size.x > size.y ? 0 : 1;
    if (size.z > size[axis])
        axis = 2;
    size_t mid = first + (end - first) / 2;
    std::nth_element(items.begin() + first, items.begin() + mid, items.begin() + end, [&](auto &a, auto &b) {
        Box x = extent(a), y = extent(b);
        return x.lo[axis] + x.hi[axis] < y.lo[axis] + y.hi[axis];
    });
    buildTree(tree, items, extent, first, mid);
    buildTree(tree, items, extent, mid, end);
    tree[id].count = 0;
    tree[id].end = tree.size();
}
} // namespace
namespace {
void validateBounds(Box b) {
    for (int i=0;i<3;++i)
        if (!std::isfinite(b.lo[i]) || !std::isfinite(b.hi[i]) || b.lo[i]>b.hi[i])
            throw std::invalid_argument("invalid query bounds");
}
}
bounds_detail::BoundsIndex::BoundsIndex(std::span<const Box> input):slots(input.size()) {
    if(input.empty())return;
    for(auto b:input)validateBounds(b);
    std::iota(slots.begin(),slots.end(),size_t{});
    buildTree(nodes,slots,[&](size_t i){return input[i];},0,slots.size());
}
PairWork candidatePairs(std::span<const Box> input,PairSearch search,const PairVisitor &visit) {
    PairWork work;
    if(!visit) throw std::invalid_argument("missing pair visitor");
    if(input.empty()) return work;
    bounds_detail::SweepExtent range{input.front()};
    if(search!=PairSearch::hierarchy)for(Box b:input) {
        validateBounds(b);
        if(search==PairSearch::adaptive) range.add(b);
    }
    auto test=[&](size_t a,size_t b) {
        ++work.visits;
        if(!overlaps(input[a],input[b])) return;
        ++work.pairs;
        visit(std::min(a,b),std::max(a,b));
    };
    if(search==PairSearch::exhaustive) {
        for(size_t i=0;i<input.size();++i)
            for(size_t j=i+1;j<input.size();++j) test(i,j);
        return work;
    }
    if(search==PairSearch::hierarchy) {
        // Same median tree and skip links as Obstacles and placed geometry.
        // Only indices move. Never turn motion envelopes into solid Items.
        const auto &[nodes,slots]=bounds_detail::BoundsIndex(input);
        for(size_t i=0;i<slots.size();++i) {
            for(size_t k=0;k<nodes.size();) {
                auto &node=nodes[k++];
                ++work.branches;
                if(!overlaps(input[slots[i]],node.bounds)) {k=node.end;continue;}
                for(size_t j=std::max(i+1,node.begin);j<node.begin+node.count;++j)
                    test(slots[i],slots[j]);
            }
        }
        return work;
    }
    std::vector<size_t> slots(input.size());
    std::iota(slots.begin(),slots.end(),size_t{});
    if(search!=PairSearch::fixedX && search!=PairSearch::adaptive)
        throw std::invalid_argument("unknown pair search");
    int axis=search==PairSearch::adaptive?range.axis():0;
    std::sort(slots.begin(),slots.end(),[&](size_t i,size_t j) {
        auto a=input[i].lo[axis],b=input[j].lo[axis];
        return a<b || (a==b && i<j);
    });
    for(size_t i=0;i<slots.size();++i) {
        auto end=input[slots[i]].hi[axis];
        for(size_t j=i+1;j<slots.size() && input[slots[j]].lo[axis]<=end;++j)
            test(slots[i],slots[j]);
    }
    return work;
}
Obstacles::Obstacles(const Scene &s) : Obstacles(s.items, s.unavailable) {}
Obstacles::Obstacles(std::span<const Item> input, std::span<const Box> gaps)
    : items(input.begin(), input.end()), unavailable(gaps.begin(), gaps.end()), unknown(!gaps.empty()) {
    if (!items.empty()) {
        // Median splitting stops at six items. Count the complete levels
        // and the parents of size seven on the final uneven level.
        size_t leaves = 1;
        while (items.size() / leaves > 6)
            leaves *= 2;
        if (items.size() / leaves == 6)
            leaves += items.size() % leaves;
        tree.reserve(2 * leaves - 1);
        buildTree(tree, items, extent, 0, items.size());
        coverage = tree.front().bounds;
    }
    for (auto gap : unavailable)
        coverage = coverage ? unite(*coverage, gap) : gap;
}

std::shared_ptr<const Obstacles> Obstacles::publish(size_t count, std::span<const GeometryPage> edits,
                                                    std::shared_ptr<const Obstacles> base, PageWork *work) {
    if (!count || (base && base->slots != count))
        throw std::invalid_argument("incompatible geometry directory");
    for (size_t i = 0; i < edits.size(); ++i)
        if (edits[i].slot >= count || (i && edits[i - 1].slot >= edits[i].slot))
            throw std::invalid_argument("invalid geometry page order or slot");
    PageWork cost;
    if (edits.size() == count)
        base.reset();
    using Ptr = std::shared_ptr<const Obstacles>;
    // A missing subtree consumes no storage. Keep a root even for an empty snapshot.
    auto update = [&](auto &self, size_t lo, size_t hi, std::span<const GeometryPage> changes,
                      const Ptr &prior) -> Ptr {
        if (changes.empty() && (prior || hi - lo != count)) {
            if (prior)
                cost.reused += prior->occupied;
            return prior;
        }
        std::shared_ptr<Obstacles> node;
        if (hi - lo == 1 && !changes.empty()) {
            const auto &page = changes.front();
            ++cost.rebuilt;
            cost.items += page.items.size();
            if (page.items.empty() && page.unavailable.empty() && count != 1)
                return {};
            node = std::make_shared<Obstacles>(page.items, page.unavailable);
            node->occupied = node->coverage.has_value();
        } else {
            node = std::make_shared<Obstacles>(Scene{});
            if (!changes.empty()) {
                ++cost.branches;
                auto mid = lo + (hi - lo) / 2;
                auto left = std::partition_point(changes.begin(), changes.end(),
                                                 [&](auto &page) { return page.slot < mid; }) -
                            changes.begin();
                for (int i = 0; i < 2; ++i) {
                    auto &child = node->children[i];
                    child = self(self, i ? mid : lo, i ? hi : mid,
                                 i ? changes.subspan(left) : changes.first(left),
                                 prior ? prior->children[i] : Ptr{});
                    if (!child)
                        continue;
                    node->coverage =
                        node->coverage ? unite(*node->coverage, *child->coverage) : child->coverage;
                    node->unknown |= child->unknown;
                    node->occupied += child->occupied;
                }
                if (!node->coverage && hi - lo != count)
                    return {};
            }
        }
        node->slots = hi - lo;
        return node;
    };
    auto result = update(update, 0, count, edits, base);
    if (work)
        *work = cost;
    return result;
}
size_t Obstacles::storageBytes() const {
    size_t bytes = tree.capacity() * sizeof(Node) + items.capacity() * sizeof(Item) +
                   unavailable.capacity() * sizeof(Box);
    for (auto &child : children)
        if (child)
            bytes += sizeof(Obstacles) + child->storageBytes();
    return bytes;
}
std::optional<size_t> Obstacles::candidates(Box b) const {
    validateBounds(b);
    return countCandidates(b);
}
std::optional<size_t> Obstacles::countCandidates(Box b, std::vector<DomainItem> *found,
                                                 DomainId domain, size_t maxItems) const {
    auto touches = [&](Box a) { return overlaps(a,b); };
    if (std::any_of(unavailable.begin(), unavailable.end(), touches))
        return {};
    size_t n = 0;
    for (auto &child : children)
        if (child && touches(*child->coverage)) {
            auto count = child->countCandidates(b, found, domain, maxItems);
            if (!count)
                return {};
            n += *count;
        }
    for (size_t i = 0; i < tree.size();) {
        auto &node = tree[i++];
        if (!touches(node.bounds)) {
            i = node.end;
            continue;
        }
        for (size_t j = node.begin; j < node.begin + node.count; j++) {
            if (!touches(items[j].bounds()))
                continue;
            ++n;
            if (found) {
                if (found->size() >= maxItems)
                    throw std::length_error("domain candidate budget");
                found->push_back({domain,items[j]});
            }
        }
    }
    return n;
}
// Rays and regions share the same placement walk. Each query supplies
// its own conservative rejection test and local evidence requirements.
template<class Test, class Visit>
bool ObstacleField::traverse(Test test, Visit visit) const {
    auto range = [&](size_t begin, size_t end) {
        for (size_t i = begin; i < end; ++i) {
            auto &p = instances[i];
            if (test(p.worldBounds) && !visit(p.id, p.pose, *p.index))
                return false;
        }
        return true;
    };
    if (tree.empty() && !range(0, instances.size()))
        return false;
    for (size_t i = 0; i < tree.size();) {
        auto &node = tree[i++];
        if (!test(node.bounds))
            i = node.end;
        else if (!range(node.begin, node.begin + node.count))
            return false;
    }
    if (!directory)
        return true;
    auto walk = [&](auto &self, const PlacementTree &node) -> bool {
        if (!node.bounds || !test(*node.bounds))
            return true;
        if (node.left)
            return self(self, *node.left) && self(self, *node.right);
        for (auto &[d, bounds] : node.records)
            if (bounds && test(*bounds) && !visit(d.id, d.local, *d.geometry))
                return false;
        return true;
    };
    return walk(walk, *directory);
}
std::optional<std::vector<DomainItem>> Domains::candidates(Box region, size_t maxItems) const {
    validateBounds(region);
    std::vector<DomainItem> result;
    auto visit = [&](DomainId id, const Rigid &pose, const Obstacles &geometry) {
        // Translate before rotating to preserve small displacements.
        Rigid inverse{pose.localPoint(region.lo), pose.localDirection({1,0,0}),
                      pose.localDirection({0,1,0}), pose.localDirection({0,0,1})};
        Box local = inverse.bounds({{},region.hi-region.lo});
        return geometry.countCandidates(local, &result, id, maxItems).has_value();
    };
    if (!field.traverse([&](Box b) { return overlaps(b, region); }, visit))
        return {};
    return result;
}
std::optional<double> Obstacles::distance(Vec o, Vec d, double reach) const {
    double norm = length(d);
    if (!(norm > 0 && reach >= 0 && std::isfinite(norm + length(o) + reach)))
        throw std::invalid_argument("invalid obstacle query");
    d = d * (1 / norm);
    double missing = inf;
    std::optional<Hit> hit;
    probe(o, d, reach, hit, missing, 0);
    if (missing <= reach)
        throw std::runtime_error("incomplete obstacle coverage");
    return hit ? std::optional<double>{reach} : std::nullopt;
}
void Obstacles::probe(Vec o, Vec d, double &reach, std::optional<Hit> &hit, double &missing,
                      DomainId domain) const {
    for (auto &child : children)
        if (child && crosses(*child->coverage, o, d, reach))
            child->probe(o, d, reach, hit, missing, domain);
    for (size_t i = 0; i < tree.size();) {
        auto &node = tree[i++];
        if (!crosses(node.bounds, o, d, reach)) {
            i = node.end;
            continue;
        }
        for (size_t j = node.begin; j < node.begin + node.count; j++) {
            double t = std::visit([&](const auto &s) { return intersect(s, o, d, reach); }, items[j].shape);
            if (t <= reach && (!hit || t < reach || domain < hit->domain ||
                               (domain == hit->domain && items[j].id < hit->id))) {
                hit = Hit{items[j].id, t, domain};
                reach = t;
            }
        }
    }
    for (Box b : unavailable)
        missing = std::min(missing, intersect(b, o, d, reach, true));
}
void ObstacleField::add(std::shared_ptr<const Obstacles> index, Vec translation) {
    place(std::move(index), Rigid{translation}, 0);
}
void ObstacleField::place(std::shared_ptr<const Obstacles> index, const Rigid &pose, DomainId id) {
    pose.validate();
    if (!index)
        return;
    auto b = index->bounds();
    if (b) {
        instances.push_back({std::move(index), pose, id, pose.bounds(*b)});
        tree.clear();
        lookup.clear();
    }
}
void ObstacleField::indexPlacements() {
    if (instances.empty() || !tree.empty())
        return;
    // Sorting the placements is harmless even if tree allocation fails.
    decltype(tree) staged;
    buildTree(staged, instances, [](const Placement &p) { return p.worldBounds; }, 0, instances.size());
    tree.swap(staged);
}
void ObstacleField::prepareMotion() {
    if (directory)
        throw std::invalid_argument("immutable placement directory");
    indexPlacements();
    decltype(lookup) next;
    next.reserve(instances.size());
    for (size_t i = 0; i < instances.size(); i++)
        next.emplace_back(instances[i].id, i);
    std::sort(next.begin(), next.end());
    for (size_t i = 1; i < next.size(); i++)
        if (next[i].first == next[i - 1].first)
            throw std::invalid_argument("ambiguous placement");
    lookup.swap(next);
}
void ObstacleField::refit(size_t i, size_t changed) {
    auto &node = tree[i];
    if (node.count) {
        node.bounds = instances[node.begin].worldBounds;
        for (size_t j = 1; j < node.count; j++)
            node.bounds = unite(node.bounds, instances[node.begin + j].worldBounds);
        return;
    }
    size_t left = i + 1, right = tree[left].end;
    refit(changed < tree[right].begin ? left : right, changed);
    node.bounds = unite(tree[left].bounds, tree[right].bounds);
}
void ObstacleField::relocate(DomainId id, const Rigid &pose) {
    auto found = std::lower_bound(lookup.begin(), lookup.end(), std::pair{id, size_t{}});
    if (found == lookup.end() || found->first != id)
        throw std::invalid_argument("unknown or unprepared placement");
    auto &p = instances[found->second];
    auto bounds = pose.bounds(*p.index->bounds());
    p.pose = pose;
    p.worldBounds = bounds;
    refit(0, found->second);
}
size_t ObstacleField::storageBytes() const {
    return (directory ? directory->bytes : 0) + instances.capacity() * sizeof(Placement) +
           tree.capacity() * sizeof(Obstacles::Node) + lookup.capacity() * sizeof(lookup[0]);
}
Result ObstacleField::first(Vec o, Vec d, double reach, Vec translation) const {
    double norm = length(d);
    if (!(norm > 0 && reach >= 0 && std::isfinite(norm + length(o) + reach + length(translation))))
        throw std::invalid_argument("invalid obstacle query");
    d = {d.x / norm, d.y / norm, d.z / norm};
    double missing = inf;
    Result result;
    traverse([&](Box bounds) { return crosses(bounds, o + translation, d, reach); },
             [&](DomainId id, const Rigid &pose, const Obstacles &geometry) {
                 Vec local = pose.localDirection(o + (translation - pose.origin));
                 geometry.probe(local, pose.localDirection(d), reach, result.closestKnown, missing, id);
                 return true;
             });
    // Unknown space behind a closer solid in another index cannot change the result.
    result.complete = missing > reach;
    return result;
}
std::optional<double> ObstacleField::distance(Vec o, Vec d, double reach, Vec translation) const {
    auto result = first(o, d, reach, translation);
    if (!result.complete)
        throw std::runtime_error("incomplete obstacle coverage");
    return result.closestKnown ? std::optional<double>{result.closestKnown->metres} : std::nullopt;
}
bool ObstacleField::clear(Vec from, Vec to, Vec translation) const {
    Vec delta = to - from;
    double reach = length(delta);
    return reach == 0 || !distance(from, delta, reach, translation);
}
Result Scene::first(Vec o, Vec d, double reach) const {
    double norm = length(d);
    if (!std::isfinite(norm) || norm == 0 || !std::isfinite(length(o)) || !std::isfinite(reach) || reach < 0)
        throw std::invalid_argument("invalid ray");
    d = {d.x / norm, d.y / norm, d.z / norm};
    Result result;
    for (auto &item : items) {
        double t = std::visit([&](const auto &shape) { return intersect(shape, o, d, reach); }, item.shape);
        if (t <= reach && (!result.closestKnown || t < reach || item.id < result.closestKnown->id)) {
            result.closestKnown = Hit{item.id, t};
            reach = t;
        }
    }
    for (auto gap : unavailable)
        if (intersect(gap, o, d, reach, true) <= reach)
            result.complete = false;
    return result;
}
std::optional<Aperture> Scene::opening(Box channel, int axis) const {
    auto paths = passages(channel, axis);
    if (!paths)
        return std::nullopt;
    Aperture result;
    for (Box path : *paths) {
        Vec size = path.hi - path.lo;
        double area = size[(axis + 1) % 3] * size[(axis + 2) % 3];
        result.bottom = result.area ? std::min(result.bottom, path.lo.y) : path.lo.y;
        result.top = result.area ? std::max(result.top, path.hi.y) : path.hi.y;
        result.area += area;
        result.centre = result.centre + (path.lo + path.hi) * (.5 * area);
    }
    if (result.area > 0)
        result.centre = result.centre * (1 / result.area);
    return result;
}
std::optional<std::vector<Box>> Scene::passages(Box channel, int axis) const {
    if (axis < 0 || axis > 2 || !std::isfinite(length(channel.hi - channel.lo)))
        throw std::invalid_argument("invalid channel");
    for (int i = 0; i < 3; ++i)
        if (channel.lo[i] >= channel.hi[i])
            throw std::invalid_argument("empty channel");
    auto overlaps = [&](Box b) {
        for (int i = 0; i < 3; ++i)
            if (b.hi[i] <= channel.lo[i] || b.lo[i] >= channel.hi[i])
                return false;
        return true;
    };
    for (Box missing : unavailable)
        if (overlaps(missing))
            return std::nullopt;

    // Partition at projected edges, so even a very narrow unobstructed strip gets a ray.
    // Each rectangular tile contributes once regardless of overlapping blockers.
    const int u = (axis + 1) % 3, v = (axis + 2) % 3;
    std::vector<double> xs{channel.lo[u], channel.hi[u]}, ys{channel.lo[v], channel.hi[v]};
    Scene local;
    for (auto &item : items) {
        Box bounds = extent(item);
        if (!overlaps(bounds))
            continue;
        local.items.push_back(item);
        xs.push_back(std::max(bounds.lo[u], channel.lo[u]));
        xs.push_back(std::min(bounds.hi[u], channel.hi[u]));
        ys.push_back(std::max(bounds.lo[v], channel.lo[v]));
        ys.push_back(std::min(bounds.hi[v], channel.hi[v]));
    }
    for (auto cuts : {&xs, &ys}) {
        std::sort(cuts->begin(), cuts->end());
        cuts->erase(std::unique(cuts->begin(), cuts->end()), cuts->end());
    }
    constexpr Vec axes[] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    double depth = channel.hi[axis] - channel.lo[axis];
    std::vector<Box> result;
    for (size_t i = 1; i < xs.size(); ++i) {
        // Merge contiguous runs, then extend a matching run from the previous strip.
        size_t first = 0;
        for (size_t j = 1; j < ys.size(); ++j) {
            Vec start = axes[axis] * channel.lo[axis] + axes[u] * ((xs[i] + xs[i - 1]) * .5) +
                        axes[v] * ((ys[j] + ys[j - 1]) * .5);
            bool clear = !local.first(start, axes[axis], depth).closestKnown;
            if (clear && !first)
                first = j;
            if (!first || (clear && j + 1 < ys.size()))
                continue;
            double bottom = ys[first - 1], top = ys[clear ? j : j - 1];
            auto previous = std::find_if(result.rbegin(), result.rend(), [&](Box b) {
                return b.hi[u] == xs[i - 1] && b.lo[v] == bottom && b.hi[v] == top;
            });
            Vec end = axes[axis] * channel.hi[axis] + axes[u] * xs[i] + axes[v] * top;
            if (previous != result.rend())
                previous->hi = end;
            else
                result.push_back(
                    {axes[axis] * channel.lo[axis] + axes[u] * xs[i - 1] + axes[v] * bottom, end});
            first = 0;
        }
    }
    return result;
}
GridBox alignedBox(Box b) {
    GridBox g;
    for (int i = 0; i < 3; i++) {
        g.lo[i] = index(b.lo[i]);
        g.hi[i] = b.hi[i] == limit * pitch ? limit : index(b.hi[i]);
        if (g.lo[i] * pitch != b.lo[i] || g.hi[i] * pitch != b.hi[i])
            throw std::invalid_argument("unaligned");
    }
    g.bounds();
    return g;
}
void gridBox(Scene &s, Box b, std::uint32_t id, std::uint32_t color) {
    s.items.push_back({id, alignedBox(b), color});
}
void meshBox(Scene &s, Box b, std::uint32_t id, std::uint32_t color) {
    auto p = [&](int i) {
        return Vec{i & 1 ? b.hi.x : b.lo.x, i & 2 ? b.hi.y : b.lo.y, i & 4 ? b.hi.z : b.lo.z};
    };
    auto face = [&](int a, int b, int c, int d) {
        s.items.push_back({id, Triangle{p(a), p(b), p(c)}, color});
        s.items.push_back({id, Triangle{p(c), p(d), p(a)}, color});
    };
    face(0, 1, 3, 2);
    face(4, 6, 7, 5);
    face(0, 2, 6, 4);
    face(1, 5, 7, 3);
    face(0, 4, 5, 1);
    face(2, 3, 7, 6);
}
} // namespace spatial
