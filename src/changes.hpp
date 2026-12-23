#pragma once
#include "spatial.hpp"
#include <initializer_list>

namespace spatial {
enum class Channel {
    geometry,
    appearance,
    temperature,
    permeability,
    pose,
    representation,
    availability,
    derived
};
using Revision = std::uint64_t;
struct Support {
    Box local, world;
    Support(Box, const Rigid &);
};
struct Change {
    DomainId domain;
    Channel channel;
    std::optional<Support> before, after;
};
struct Commit {
    Revision from, to;
    std::uint64_t origin;
    std::vector<Change> changes;
};
bool overlaps(Box, Box);
// A cursor belongs to one history. Consumers choose channels and their own
// support. A retired cursor always requires a fresh observation.
class Journal {
    Revision head;
    std::vector<Commit> history;

  public:
    static constexpr size_t capacity = 32;
    explicit Journal(Revision revision = 1);
    Revision revision() const { return head; }
    std::span<const Commit> records() const { return history; }
    Journal stage(Revision expected, std::uint64_t origin, std::vector<Change> changes) const;
    // Domain zero selects world bounds across all domains.
    bool affects(Revision since, DomainId domain, std::initializer_list<Channel> channels,
                 std::optional<Box> region = {}) const;
};
// Compare one ordered, fully available part. A pure colour change preserves
// occupancy. The caller must keep material semantics independent of colour.
std::optional<Change> comparePart(DomainId, const Rigid &, const Scene &before, const Scene &after);
} // namespace spatial
