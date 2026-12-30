#pragma once
#include "changes.hpp"
#include <limits>

namespace spatial {
// Convex faces wind counterclockwise about a unit outward normal.
// Empty or lower-dimensional intersections have no positive area.
struct SpaceFace {
    Vec normal;
    std::vector<Vec> vertices;
    double area() const;
    double below(double y) const;
    Vec centre() const;
    SpaceFace overlap(const SpaceFace &other) const;
};

struct ConvexSpace {
    std::vector<SpaceFace> faces;
    static ConvexSpace box(Box);
    // Keep dot(normal, x-point) <= 0. False leaves an empty polyhedron.
    bool clip(Vec normal,Vec point);
    double volume() const;
    Box bounds() const;
    bool contains(Vec) const; // closed test, including boundary
};

enum class SpaceStatus { known,unavailable,unsupported,invalid,limit };
struct SpaceStamp {
    DomainId owner{};
    Revision geometry{},edits{};
    DomainId group{}; // nonzero when multiple owners share an edits generation
    bool operator==(const SpaceStamp &) const=default;
};
struct SpaceSolid {
    ConvexSpace poly;
    unsigned material{};
};

// One measured support, fully partitioned if known. Geometry providers
// supply non-overlapping convex parts in a common frame.
struct SpaceRegion {
    Box region;
    SpaceStamp stamp;
    SpaceStatus status=SpaceStatus::unavailable;
    std::vector<ConvexSpace> free;
    std::vector<SpaceSolid> solids;
    bool known() const {return status==SpaceStatus::known;}
    std::optional<double> capacity(double below=std::numeric_limits<double>::infinity()) const;
    std::optional<double> occupied(std::optional<unsigned> material={}) const;
};

struct SpaceLink {
    size_t a,b; // free node indices
    SpaceFace opening; // oriented from a to b
    double sill,top;
};
struct SpaceWall {
    size_t node; // free node
    unsigned material;
    SpaceFace face; // from rock to free space
};
struct SpacePath {
    bool connected;
    double spill; // minimum stage reaching both points, +infinity if disconnected
};
class SpaceGraph {
public:
    struct Node {size_t region,piece,component;};
    std::vector<Node> nodes;
    std::vector<SpaceLink> links;
    std::vector<SpaceWall> walls;
    size_t components{};
    // Inputs stay alive and immutable for the lifetime of the graph.
    explicit SpaceGraph(std::span<const SpaceRegion>);
    bool known() const {return status==SpaceStatus::known;}
    SpaceStatus status=SpaceStatus::unavailable;
    std::optional<SpacePath> path(Vec from,Vec to) const;
    std::optional<double> aperture(size_t a,size_t b,double below=std::numeric_limits<double>::infinity()) const;
private:
    std::span<const SpaceRegion> regions;
};
} // namespace spatial
