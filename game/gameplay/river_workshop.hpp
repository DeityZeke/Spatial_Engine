#pragma once
#include "river_hearth.hpp"
#include "terrain.hpp"

namespace clearing::shared {
// A single, authored Riverlands site. Positions are in the same metre frame
// as the survey. The cold installation has no spare fuel or private lumber.
struct WorkshopView {
    bool visible{},beam{},bridge{},carryingWood{},carryingRock{},busy{};
    unsigned revision{};
    Vec origin{};
    double usedTimber{};
    unsigned usedParcels{};
    bool queued{};
    unsigned spentBeams{};
    std::array<Rock,2> blocks{};
    RiverHearth::Reading hearth;
    bool operator==(const WorkshopView &) const=default;
};
std::vector<RiverHearth::Part> workshopParts(const WorkshopView &);

class RiverWorkshop {
public:
    using Id=std::uint64_t;
    using Cell=Terrain::Cell;
    enum class Visit {yard,stove,west,east,cistern};
    static constexpr Vec origin{-210.,75.25,-275.};
    static constexpr double beamVolume=RiverHearth::beamKg/Timber::density;
    static constexpr double interest=96.;
    explicit RiverWorkshop(const Terrain &);
    bool available() const {return enabled;}
    unsigned revision() const {return serial;}
    bool active() const {return stove && stove->active();}
    bool changed() const {return serial!=0;}
    bool protects(Cell) const;
    bool reserved(Cell) const;
    bool blocks(Vec from,Vec to) const;
    Walker approach(Visit) const;
    WorkshopView view(Vec eye,Id player) const;
    void leave(Id player);
    bool gather(Terrain &,Id player,Id tree,const Walker &,unsigned expectedPieces);
    bool stone(const Terrain &,Id player,const Walker &,Cell offered,Id material,std::span<const Vec> eyes);
    bool timber(Id player,const Walker &,std::span<const Vec> eyes);
    bool process(Id player,const Walker &,std::span<const Vec> eyes);
    bool deliverWater(const Walker &);
    unsigned waterReceipts() const {return stove?stove->waterReceipts():0;}
    bool replenished() const {return waiting || !spent.empty() || waterReceipts();}
    bool operate(RiverHearth::Operation,const Walker &,std::span<const Vec> eyes);
    void advance();
    save::Bytes checkpoint() const;
    static RiverWorkshop restore(const Terrain &,records::View,std::uint64_t elapsed);
private:
    // A parcel remains the unique GEO1 material assembly. Its placement binds
    // the original address and persistent material revision, never a copy.
    struct Parcel {
        Cell cell{};
        Id key{};
        Rock kind{};
    };
    bool enabled{};
    unsigned serial{};
    std::optional<RiverHearth> stove;
    mutable std::optional<RiverHearth::Reading> reading;
    std::array<Parcel,2> pier{};
    Id rail{},fuel{},waiting{};
    std::map<Id,unsigned> spent; // retired beam credits grouped by original tree
    unsigned claimed(Id tree) const;
    struct Cart {
        Id carrier{},timber{};
        Parcel rock{};
    } cart;
    static bool covers(const Terrain &,Id tree,unsigned count);
};
} // namespace clearing::shared
