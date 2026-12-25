#pragma once
#include "air_field.hpp"
#include "page_store.hpp"

namespace spatial {
// Experimental open-air backend. Copying the field shares all unchanged
// regions. No references to packed solver indices survive publication.
class RegionalAir {
  public:
    enum class Policy { full, local };
    enum class Kernel { diffusion, prescribed, pressureHeat, coupled };
    struct Profile {
        double preparation{},pressure{},transfer{},publish{},summary{};
    };
    // One frozen-topology numerical replay. No source injection or commit.
    double probe(Kernel) const;
  private:
    using Key=std::uint32_t;
    using Mask=std::uint64_t;
    struct Cell {Vec centre;double size;int block;};
    struct Shape {
        Box bounds;
        int stride;
        Mask fine;
        std::vector<AirField::Block> blocks;
        std::vector<Cell> cells;
        int index(Vec) const;
    };
    // A lane is relative to the owning spatial key. 0 is self, 1..3
    // are +X,+Y,+Z, 4..6 are -X,-Y,-Z and 7 is the exterior.
    struct Face {
        uint16_t a,b;
        uint8_t lane,axis;
        float area,distance;
    };
    struct Term {uint16_t cell;uint8_t lane,weight;};
    struct Graph {
        std::vector<Face> faces;
        std::vector<Term> terms;
        std::vector<unsigned> ends;
    };
    using Contents=std::vector<Gas>;
    using Rates=std::vector<double>;
    struct Page {
        AirField::Page flags;
        bool pressure{},transfer{},flow{};
        std::shared_ptr<const Shape> shape;
        std::shared_ptr<const Graph> graph;
        std::shared_ptr<const Contents> gas;
        std::shared_ptr<const Rates> rates;
    };
    PageStore<Page> pages;
    SparseSummaries heat;
    int width,height;
    size_t resident{};
    uint64_t ticks{};
    Gas generated{},exported{};
    struct Change { Key key; int stride; Mask fine; }; // 0 removes a page
    struct Frame;
    static std::shared_ptr<Shape> shape(Box,int,Mask);
    static Key key(Vec);
    void validate(Vec) const;
    void remesh(std::span<const Change>);
    void connect(const std::vector<Key> &);
    void refineSources();
    void pressure(std::vector<Frame> &,bool local);
    template<Kernel K,bool commit=false> double solve(Profile *,bool local=false);
    void advance(Profile *,bool local);
    void classify(Page &,std::vector<SummaryChange> &) const;
    std::vector<Frame> frames() const;
  public:
    explicit RegionalAir(int width,int height);
    std::vector<Burner> fires;
    double wind{};
    struct Work {
        size_t resized{},retired{},interfaces{},faces{},rows{},gasWrites{},rateWrites{};
        size_t residentRows{},pressureRows{},scratchRows{},residentFaces{},transfers{},revisited{};
    } work;
    // Logical support in this field. Offsets and edge are in half metres.
    // A held address identifies space, never a particular gas revision.
    struct Address {
        Key page;
        uint8_t x,y,z,edge;
        bool operator==(const Address &) const =default;
    };
    std::optional<Address> address(Vec) const;
    struct Identity {
        const void *shape{},*graph{},*gas{},*rates{};
        bool operator==(const Identity &) const =default;
    };
    // Compare addresses only while holding both snapshots.
    Identity identity(Vec) const;
    FieldReading at(Vec) const;
    SummaryResult thermal(Box) const;
    Aggregate thermal() const {return heat.all();}
    struct Population {
        size_t guard{},density{},heat{},oxygen{},smoke{},densityOnly{},pressureOnly{},below{},fine{},unit{},coarse{};
    };
    Population population() const;
    size_t pageCount() const {return pages.size();}
    size_t cellCount() const;
    size_t bytes() const;
    Gas residual() const;
    bool refine(Vec); // exact preparation inside a resident page
    void step(Policy policy=Policy::full,Profile *profile=nullptr);
    Gas exports() const {return exported;}
    Gas production() const {return generated;}
    save::Bytes save() const;
    static RegionalAir load(records::View);
};
} // namespace spatial
