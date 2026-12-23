#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>
#include <variant>
#include <vector>

namespace spatial {
struct Vec {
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
    Vec lo, hi;
    bool contains(Vec p) const {
        return lo.x <= p.x && p.x < hi.x && lo.y <= p.y && p.y < hi.y && lo.z <= p.z && p.z < hi.z;
    }
};
struct Triangle {
    Vec a, b, c;
};
using Cell = std::int64_t;
constexpr Cell limit = Cell{1} << 40;
constexpr double pitch = 1. / 1024;
Cell index(double metres);
struct GridBox {
    std::array<Cell, 3> lo, hi;
    Box bounds() const;
    std::uint64_t count() const;
    // Exact difference of two aligned half-open boxes. At most six disjoint slabs.
    std::vector<GridBox> subtract(const GridBox &cut) const;
};
using Shape = std::variant<Box, Triangle, GridBox>;
struct Item {
    std::uint32_t id;
    Shape shape;
    std::uint32_t color;
};
struct Hit {
    std::uint32_t id;
    double metres;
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
// Immutable snapshot for repeated segment queries. Throw on incomplete
// coverage so an unavailable region cannot silently become open air.
class Obstacles {
    struct Node {
        Box bounds;
        size_t end;
        size_t begin, count;
    };
    std::vector<Node> tree;
    std::vector<Item> items;
    std::vector<Box> unavailable;
    void build(size_t first, size_t end);
    friend class ObstacleField;
    void probe(Vec, Vec, double &, bool &, double &) const;

  public:
    explicit Obstacles(const Scene &);
    std::optional<double> distance(Vec origin, Vec direction, double reach) const;
};
// Immutable local indices placed in one shared coordinate frame. Query
// offsets keep small local displacements independent of a large common origin.
class ObstacleField {
    struct Placement {
        std::shared_ptr<const Obstacles> index;
        Vec translation;
    };
    std::vector<Placement> instances;

  public:
    void add(std::shared_ptr<const Obstacles>, Vec translation = {});
    std::optional<double> distance(Vec origin, Vec direction, double reach, Vec translation = {}) const;
    bool clear(Vec from, Vec to, Vec translation = {}) const;
};
void meshBox(Scene &, Box, std::uint32_t id, std::uint32_t color);
void gridBox(Scene &, Box, std::uint32_t id, std::uint32_t color);
} // namespace spatial
