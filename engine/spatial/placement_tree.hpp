#pragma once
#include "spatial.hpp"

namespace spatial {
// Compressed binary prefix tree. A leaf holds up to 16 consecutive ID slots.
// Only world children are admitted, so their local pose is their world pose.
struct PlacementTree {
    using Ptr = std::shared_ptr<const PlacementTree>;
    struct Record {
        Domain domain;
        std::optional<Box> bounds;
    };
    Ptr left, right;
    std::vector<Record> records;
    std::optional<Box> bounds;
    DomainId first{}, last{};
    size_t count{}, bytes{};
    unsigned present{}; // Low four ID bits address a leaf. Records are packed in bit order.
    const Domain &get(DomainId) const;
    void collect(std::vector<Domain> &) const;
};
} // namespace spatial
