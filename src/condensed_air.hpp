#pragma once
#include "air_field.hpp"

namespace spatial {
// Two independent finite-volume experiments sharing only partition machinery.
// An empty field has no partition. Geometry includes numerical receivers,
// while authoritative records exist only for nonzero departures.
struct TransferMesh;
template<bool coupled> class AdaptiveTransport {
    using Value=std::conditional_t<coupled,Gas,double>;
    struct Entry {unsigned cell; Value value;};
    std::shared_ptr<const TransferMesh> mesh;
    std::vector<Entry> entries;
    int width,height;
    bool sealed;
    uint64_t ticks{};
    Gas generated{},exported{},stored{};
    struct Meter;
    void advance(bool reuse,Meter &);
    void publish(std::span<const Value>);
    void validate(Vec) const;
  public:
    explicit AdaptiveTransport(int width,int height,bool insulated=false);
    std::vector<Burner> fires;
    void fill(double degrees,int initialMetres);
    // Disable reuse to reconstruct the graph on each partition change.
    // Optional phase timings in milliseconds, excluded from snapshots.
    struct Profile {double scratch{},adapt{},graph{},remap{},solve{},publish{};};
    void step(bool reuse=true,Profile *profile=nullptr);
    struct Build {size_t patches{},retained{},faces{},retainedFaces{};};
    Build maintenance() const {return lastBuild;}
    // Opaque allocation identities, comparable only while snapshots are held.
    const void *topologyAt(Vec) const;
    const void *interfaceBetween(Vec,Vec) const;
    // Snapshot-only explanation of the next partition decision.
    enum Channel:unsigned {temperature=1,oxygen=2,smoke=4,density=8};
    struct Retention {
        Vec lo,span;
        unsigned path;
        int level;
        bool blocked,source,hysteresis,front,oneLevel,structural;
        unsigned sufficient,necessary;
    };
    std::vector<Retention> retention() const;
    FieldReading at(Vec) const;
    Gas inventory() const {return stored;}
    Gas exports() const {return exported;}
    Gas production() const {return generated;}
    Gas residual() const {return stored+exported+generated*(-1);}
    struct Stats {
        size_t records{},cells{},faces{},bytes{};
        std::array<size_t,11> levels{}; // nominal 0.5, 1, 2, ... 512 m
    };
    Stats stats() const;
    save::Bytes save() const;
    static AdaptiveTransport load(records::View);
  private:
    Build lastBuild{};
};
using CondensedAir=AdaptiveTransport<true>;
using CondensedHeat=AdaptiveTransport<false>;
} // namespace spatial
