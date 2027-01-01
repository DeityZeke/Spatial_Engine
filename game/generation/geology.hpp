#pragma once
#include "records.hpp"
#include "transfer.hpp"

namespace spatial {
enum class Rock : std::uint8_t {
    air,soil,sand,gravel,clay,shale,limestone,sandstone,granite,coal,copper,unknown
};

// A dry reference world in a local metre frame. Signed unit cells are
// half-open and aligned with the engine grid. Precomputed columns cache
// only procedural facts. Sample through the owner to see current edits.
class Geology {
public:
    static constexpr unsigned version=1,defaultSeed=3701;
    static constexpr DomainId terrain=1;
    static constexpr size_t editLimit=8192;
    enum class Layout {classic,riverlands};
    struct Column {
        int x{},z{},top{};
        unsigned district{}; // chart code for the generated surface, zero on legacy columns
        double elevation{}; // continuous relief at the cell centre before GEO1 rounding
        // Highest generated cavity for approximate distant views. Excludes
        // edits and other layers. Ask sample() for actual occupancy.
        std::pair<int,int> upperGap() const;
    private:
        friend class Geology;
        unsigned seed{},regions{};
        bool organic{};
        Layout layout{};
        int width{};
        int soil{},weather{},fold{},intrusion{},vein{};
        Rock cover{};
        int capBottom{512};
        Rock cap{};
        std::array<std::pair<int,int>,9> gaps{};
        unsigned n{};
    };
    explicit Geology(int width=4000,int depth=384,unsigned seed=defaultSeed,unsigned regionSeed=0,bool organic=false,
                     Layout layout=Layout::classic);
    int extent() const {return width;}
    int depth() const {return bottom;}
    unsigned seed() const {return key;}
    // Regional recipes are tied to the 4 km reference survey.
    // Zero retains the original GEO1 recipe and its unmodified save format.
    unsigned regionSeed() const {return regional;}
    bool organic() const {return natural;}
    Layout layout() const {return plan;}
    bool riverlands() const {return plan==Layout::riverlands;}
    struct Territory {
        unsigned id;
        const char *name;
        double mixing,warmth,moisture,influence;
    };
    struct View {Vec eye,aim; const char *name;};
    static constexpr unsigned westViews=9;
    Territory territory(double x,double z) const;
    Territory habitat(double x,double z,double surface) const;
    View westView(unsigned) const;
    static const char *name(Rock);
    static Inventory inventory(Rock,double cubicMetres);
    static bool solid(Rock r) {return r>Rock::air && r<Rock::unknown;}
    // Continuous pre-excavation relief for distant views.
    double relief(double x,double z) const;
    Column column(int x,int z) const;
    Rock sample(const Column &,int y) const;
    Rock sample(int x,int y,int z) const;
    int surface(int x,int z) const; // first free y above highest solid, -depth if empty
    // x is fastest, then y, then z. Includes unavailable cells across a world edge.
    // Optional pre-carve elevations reuse generated columns, x fastest.
    // Only covered columns have a meaningful elevation.
    void fill(int x,int y,int z,int w,int h,int d,std::span<Rock> out,
              std::span<float> elevations={}) const;
    // Recover exact material supports using the engine's full-face
    // compactor. The requested window must be completely available.
    std::vector<Fragment> fragments(int x,int y,int z,int w,int h,int d) const;
    Vec overlook() const;
    Vec entrance() const;
    Vec chamber() const;
    Vec oreView() const;
    Vec ore() const;

    // Transfer one intact cubic metre to the stockpile or return it to
    // its original support. Unchanged operations return false.
    bool dig(int x,int y,int z);
    bool replace(int x,int y,int z);
    SolidOwner parcel(int x,int y,int z) const;
    Rock parcelKind(int x,int y,int z) const {
        auto it=removals.find({x,y,z});
        return it==removals.end()?Rock::air:it->second.rock;
    }
    size_t count() const {return removals.size();}
    size_t count(Rock r) const;
    // Sorted, exact edit evidence for cell centres in a half-open query.
    // Results only describe deviations from this recipe's generated support.
    std::vector<std::array<int,3>> removedCells(Box bounds) const;
    Inventory inventory() const {return stock;}
    Revision revision() const {return history.revision();}
    const Journal &journal() const {return history;}
    size_t storageBytes() const;
    save::Bytes checkpoint() const;
    static Geology restore(records::View);
private:
    using Address=std::array<int,3>;
    struct Parcel {Rock rock; SolidOwner piece;};
    int width,bottom;
    unsigned key,regional;
    bool natural;
    Layout plan;
    struct Western {
        double height{},weight{},fold{},ore{};
        int mantle{},capBottom{512};
        Rock cover{},cap{};
        std::pair<int,int> hall{},shaft{};
    };
    Western west(double x,double z) const;
    Journal history;
    std::map<Address,Parcel> removals;
    Inventory stock{};
    bool inside(int x,int z) const;
    Rock baseline(const Column &,int y) const;
    void transfer(Address,Rock,DomainId);
};
} // namespace spatial
