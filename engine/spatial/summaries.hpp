#pragma once
#include "spatial.hpp"
#include <functional>

namespace spatial {
// A derived index in one local coordinate space. No implied volume or
// default sample outside the disjoint supports supplied by the provider.
struct Aggregate {
    size_t records{};
    double covered{},unknown{},weight{},total{},low{},high{};
    Box bounds{};
    bool operator==(const Aggregate &) const = default;
    bool empty() const {return !records && !unknown;}
    std::optional<double> mean() const {
        if(!weight || unknown) return {};
        return total/weight;
    }
    void add(const Aggregate &);
    static Aggregate uniform(Box,double value,double weightPerMetre3=1);
    static Aggregate unavailable(Box);
};
struct SummaryChange {
    Box support; // stable key, empty aggregate removes the key
    Aggregate value;
    bool detailed{}; // clipping requires same-revision provider detail
};
struct SummaryResult {
    Aggregate value;
    uint64_t revision{};
    size_t cached{},visited{},clipped{};
};
class SparseSummaries {
    friend class SparseScalar;
    std::optional<SummaryChange> find(Vec) const;
    struct Node;
    std::shared_ptr<const Node> root;
    unsigned pitchMetres;
    uint64_t version{};
    size_t lastChanged{};
  public:
    explicit SparseSummaries(unsigned metres=4);
    // Apply a disjoint batch atomically. Duplicate keys are rejected.
    void publish(std::span<const SummaryChange> changes);
    using Clip=std::function<Aggregate(Box support,Box intersection)>;
    SummaryResult query(Box,const Clip &detail={}) const;
    Aggregate all() const;
    uint64_t revision() const {return version;}
    size_t nodes() const;
    size_t bytes() const;
    size_t updated() const;
};
// Optional owner for exact constant scalar records. A terminal entry holds
// the scalar once. Its cached ancestors never own additional inventory.
// A missing key, a stored zero, and unavailable coverage are distinct.
class SparseScalar {
    SparseSummaries index;
  public:
    struct Value {
        double scalar,weightPerMetre3=1;
    };
    struct Region {
        Box support;
        std::optional<Value> known; // missing value marks unavailable detail
    };
    explicit SparseScalar(unsigned metres=4):index(metres){}
    const SparseSummaries &summaries() const {return index;}
    std::optional<Region> at(Vec) const;
    // Use one batch for moves, splits and joins. Replace the same support
    // directly instead of removing and inserting it in the same batch.
    void edit(std::span<const Box> remove,std::span<const Region> put);
};
} // namespace spatial
