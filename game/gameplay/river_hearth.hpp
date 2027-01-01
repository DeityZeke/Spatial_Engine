#pragma once
#include "clearing.hpp"

namespace clearing::shared {
// One installed, initially fuel-free range. The surrounding transaction
// validates the incoming beam and binds its lineage to this single inlet.
class RiverHearth {
public:
    static constexpr double beamKg=Timber::count*Timber::pieceKg;
    enum class Operation {saw,split,take,load,fire,door,flue,window,pour,valve,cup,decant};
    struct Part {
        Box bounds;
        unsigned color,id;
        bool operator==(const Part &) const=default;
    };
    struct Reading {
        bool received{},active{},burning{},door{},flue{},window{},billet{};
        unsigned made{},benchMask{},handMask{},fireMask{},doses{};
        // oxygen is a fraction, smoke residual room and plume tracer, steamKg
        // cumulative water leaving the pan. Shaft flow is positive inward.
        double consumedKg{},fuelJ{},plateC{},roomC{},oxygen{},smoke{},watts{},panKg{},steamKg{},shaftFlow{};
        std::uint64_t ticks{};
        bool valve{},cup{}; // cup is under tap when true, on indoor shelf when false
        // flowKg is the last discharge rate in kg/s. Misses include
        // overflow. Transfer is cumulative accepted cup water in the pan.
        double reservoirKg{},cupKg{},flowKg{},missedKg{},transferKg{};
        bool operator==(const Reading &) const=default;
    };
    RiverHearth();
    bool deposit();
    bool refill();
    bool spent() const {return delivered && world.wood.number(Timber::Place::spent)==Timber::count;}
    unsigned retired() const {return completed;}
    unsigned waterReceipts() const {return incoming;}
    static constexpr double capacityKg=1000.*(.078125*.625*.125);
    bool apply(Operation);
    void advance();
    bool active() const {return scheduled;}
    bool received() const {return delivered;}
    Reading read() const;
    std::span<const Part> parts() const;
    static std::vector<Part> geometry(const Reading &);
    static std::vector<Part> waterGeometry(const Reading &);
    save::Bytes checkpoint() const;
    static RiverHearth restore(records::View);
private:
    struct Fixture;
    World world;
    bool delivered{},scheduled{};
    unsigned completed{},incoming{};
    std::uint64_t clock{};
    std::shared_ptr<const Fixture> fixture;
    void rebuild();
    bool change(Operation);
};
} // namespace clearing::shared
