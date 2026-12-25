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
    void advance();
    void publish(std::span<const Value>);
    void validate(Vec) const;
  public:
    explicit AdaptiveTransport(int width,int height,bool insulated=false);
    std::vector<Burner> fires;
    void fill(double degrees,int initialMetres);
    void step();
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
};
using CondensedAir=AdaptiveTransport<true>;
using CondensedHeat=AdaptiveTransport<false>;
} // namespace spatial
