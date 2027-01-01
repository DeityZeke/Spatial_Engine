#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <map>
#include <span>
#include <optional>
#include <stdexcept>
#include <variant>
#include <vector>

namespace spatial {
struct Vec {
    bool operator==(const Vec &) const = default;
    double x{}, y{}, z{};
    Vec operator+(Vec b) const { return {x + b.x, y + b.y, z + b.z}; }
    Vec operator-(Vec b) const { return {x - b.x, y - b.y, z - b.z}; }
    Vec operator*(double k) const { return {x * k, y * k, z * k}; }
    double operator[](int i) const { return i == 0 ? x : i == 1 ? y : z; }
};
inline double dot(Vec a, Vec b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
inline Vec cross(Vec a, Vec b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline double length(Vec a) {
    return std::hypot(a.x, a.y, a.z);
}
struct Box {
    bool operator==(const Box &) const = default;
    Vec lo, hi;
    bool contains(Vec p) const {
        return lo.x <= p.x && p.x < hi.x && lo.y <= p.y && p.y < hi.y && lo.z <= p.z && p.z < hi.z;
    }
};
struct Triangle {
    bool operator==(const Triangle &) const = default;
    Vec a, b, c;
};
using Cell = std::int64_t;
constexpr Cell limit = Cell{1} << 40;
constexpr double pitch = 1. / 1024;
Cell index(double metres);
struct GridBox {
    bool operator==(const GridBox &) const = default;
    std::array<Cell, 3> lo, hi;
    Box bounds() const;
    std::uint64_t count() const;
    // Exact difference of two aligned half-open boxes. At most six disjoint slabs.
    std::vector<GridBox> subtract(const GridBox &cut) const;
};
using Shape = std::variant<Box, Triangle, GridBox>;
struct Item {
    bool operator==(const Item &) const = default;
    Box bounds() const;
    std::uint32_t id;
    Shape shape;
    std::uint32_t color;
};
using DomainId = std::uint64_t;
struct Hit {
    std::uint32_t id;
    double metres;
    DomainId domain{};
};
struct Result {
    std::optional<Hit> closestKnown;
    bool complete = true;
};
struct Aperture {
    double area{};
    Vec centre{};
    double bottom{}, top{}; // vertical span of the clear tiles
};
struct Scene {
    std::vector<Item> items;
    std::vector<Box> unavailable;
    // Forward surface crossings, including zero, two-sided triangles. Lowest ID wins exact ties.
    Result first(Vec origin, Vec direction, double reach) const;
    // Straight-through area in a bounded rectangular channel. End planes must be in air.
    // For boxes and rectangular mesh panels. Missing coverage invalidates the measurement.
    std::optional<Aperture> opening(Box channel, int axis) const;
    // Disjoint clear rectangular paths through the same channel. Missing coverage is unknown.
    std::optional<std::vector<Box>> passages(Box channel, int axis) const;
};
// One complete replacement per changed slot, sorted by slot. Empty clears it.
struct GeometryPage {
    size_t slot;
    std::span<const Item> items;
    std::span<const Box> unavailable{};
};
struct PageWork {
    size_t rebuilt{}, reused{}, items{}, branches{};
};
struct DomainItem {
    DomainId domain;
    Item local;
};
namespace bounds_detail {
struct BoundsNode {
    Box bounds;
    size_t end;
    size_t begin, count;
};
// Preorder and skip links for immutable, caller-owned bounds. Each leaf
// indexes a run of slots. Payload and spatial identity stay with the caller.
struct BoundsIndex {
    std::vector<BoundsNode> nodes;
    std::vector<size_t> slots;
    explicit BoundsIndex(std::span<const Box>);
};
}
// Immutable snapshot for repeated segment queries. Throw on incomplete
// coverage so an unavailable region cannot silently become open air.
class Obstacles {
    using Node = bounds_detail::BoundsNode;
    std::vector<Node> tree;
    std::optional<Box> coverage;
    std::vector<Item> items;
    std::vector<Box> unavailable;
    std::array<std::shared_ptr<const Obstacles>, 2> children{};
    size_t slots{}, occupied{};
    bool unknown{};
    friend class ObstacleField;
    friend class Domains;
    std::optional<size_t> countCandidates(Box, std::vector<DomainItem> * = nullptr,
                                          DomainId = 0, size_t limit = 0) const;
    void probe(Vec, Vec, double &, std::optional<Hit> &, double &, DomainId) const;

  public:
    explicit Obstacles(const Scene &);
    Obstacles(std::span<const Item>, std::span<const Box>);
    static std::shared_ptr<const Obstacles> publish(size_t slots, std::span<const GeometryPage>,
                                                    std::shared_ptr<const Obstacles> base = {},
                                                    PageWork * = nullptr);
    size_t pageCount() const { return slots; }
    bool complete() const { return !unknown; }
    std::optional<Box> bounds() const { return coverage; }
    // Closed AABB candidates. A zero extent selects a point. Unknown
    // coverage makes the count unavailable. No triangle containment implied.
    std::optional<size_t> candidates(Box region) const;
    size_t storageBytes() const;
    std::optional<double> distance(Vec origin, Vec direction, double reach) const;
};
// Right-handed basis columns and translation in metres. No scale or shear.
struct Rigid {
    Vec origin{}, x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1};
    static Rigid rotation(Vec axis, double radians, Vec origin = {});
    void validate() const;
    Vec direction(Vec d) const { return x * d.x + y * d.y + z * d.z; }
    Vec normal(Vec n) const { return direction(n); }
    Vec displacement(Vec v) const { return direction(v); }
    Vec point(Vec p) const { return origin + displacement(p); }
    Vec localDirection(Vec v) const { return {dot(x, v), dot(y, v), dot(z, v)}; }
    Vec localPoint(Vec p) const { return localDirection(p - origin); }
    Rigid compose(const Rigid &child) const;
    Rigid relativeTo(const Rigid &other) const;
    Box bounds(Box local) const;
};
struct PlacementTree;
// Immutable local indices placed in one shared coordinate frame. Query
// offsets keep small local displacements independent of a large common origin.
class ObstacleField {
    friend class Domains;
    std::shared_ptr<const PlacementTree> directory;
    struct Placement {
        std::shared_ptr<const Obstacles> index;
        Rigid pose;
        DomainId id;
        Box worldBounds;
    };
    std::vector<Placement> instances;
    std::vector<Obstacles::Node> tree;
    std::vector<std::pair<DomainId, size_t>> lookup;
    void refit(size_t node, size_t changed);
    template<class Test, class Visit> bool traverse(Test, Visit) const;

  public:
    void add(std::shared_ptr<const Obstacles>, Vec translation = {});
    void place(std::shared_ptr<const Obstacles>, const Rigid &, DomainId);
    // Optional broad phase for repeated queries. Placing another object
    // drops the acceleration structure and preserves linear semantics.
    void indexPlacements();
    // Unique IDs, resolved poses, single writer. Copy before moving to
    // retain an older query snapshot. Append invalidates motion preparation.
    void prepareMotion();
    void relocate(DomainId, const Rigid &);
    size_t storageBytes() const;
    Result first(Vec origin, Vec direction, double reach, Vec translation = {}) const;
    std::optional<double> distance(Vec origin, Vec direction, double reach, Vec translation = {}) const;
    bool clear(Vec from, Vec to, Vec translation = {}) const;
};
struct Domain {
    DomainId id, parent; // Zero designates the world.
    Rigid local;
    std::shared_ptr<const Obstacles> geometry;
};
struct DomainWork {
    size_t rebuilt{}, reused{}, branches{};
    bool full{};
};
// Build the complete snapshot before replacing the previous one.
class Domains {
    struct Entry {
        Domain domain;
        Rigid world{};
        enum { pending, visiting, resolved } state = pending;
    };
    std::map<DomainId, Entry> entries;
    ObstacleField field;
    std::uint64_t version;

  public:
    Domains(std::uint64_t revision, std::span<const Domain>);
    // Opt into shared pages for independent world placements. Hierarchies
    // use the full resolver. Each ID may occur once across both edit lists.
    static std::shared_ptr<const Domains> paged(std::uint64_t revision, std::span<const Domain>);
    std::shared_ptr<const Domains> updated(std::uint64_t expected, std::span<const Domain> upserts,
                                           std::span<const DomainId> removals = {},
                                           DomainWork *work = nullptr) const;
    std::uint64_t revision() const { return version; }
    const Domain &get(DomainId id) const;
    const Rigid &world(DomainId id) const;
    Rigid relative(DomainId from, DomainId to) const { return world(from).relativeTo(world(to)); }
    const ObstacleField &obstacles() const { return field; }
    // Closed world AABB against this snapshot. Local items retain their
    // originating domain. Unknown coverage returns no usable list.
    std::optional<std::vector<DomainItem>> candidates(Box worldRegion, size_t maxItems) const;
};
void meshBox(Scene &, Box, std::uint32_t id, std::uint32_t color);
GridBox alignedBox(Box);
// A fragment keeps its original material identity even when split into slabs.
struct Fragment {
    Box support;
    size_t source;
};
struct Partition {
    std::vector<Fragment> remainder, removed;
};
Partition partition(std::span<const Box> filled, Box cut);
// Exact full-cuboid recovery and full-face merging inside each provenance.
std::vector<Fragment> recoverSupport(std::vector<Fragment>);
void gridBox(Scene &, Box, std::uint32_t id, std::uint32_t color);
} // namespace spatial
