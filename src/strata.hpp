#pragma once
#include "geology.hpp"

namespace spatial {
// A nonuniform chart of triangular prisms in metres. The same diagonal
// governs floor, void and overburden. No vertical samples inside a layer.
class Strata {
public:
    struct Knot {
        double ground{},soffit{},crest{};
        Rock base{},cap{};
        unsigned baseGroup{},capGroup{};
    };
    struct Layout {
        std::vector<double> x,z;
        std::vector<Knot> nodes;
        double bottom{};
    };
    enum Part : unsigned { floor, ceiling, top, edge, underside };
    struct Face {
        Triangle triangle;
        Rock rock;
        unsigned group;
        Part part;
        std::array<unsigned,3> knots;
    };
    struct Column {
        double ground,soffit,crest;
        Rock base,cap;
        bool roof() const {return crest>soffit;}
        double height() const {return roof()?crest:ground;}
    };
    struct Pick {
        double metres;
        Face face;
        unsigned knot;
    };
    static constexpr unsigned version=1, maxEdits=2048;
    static constexpr DomainId domain=0x47454f32;
    using Ledger=std::array<Inventory,unsigned(Rock::unknown)>;
    struct Cut {unsigned knot; Part part; double previous,value;};
    explicit Strata(Layout);
    const Layout &layout() const {return chart;}
    Box bounds() const;
    std::optional<Column> column(double x,double z) const;
    Rock sample(Vec) const; // unknown outside the horizontal support or below the base
    // Surface excludes the artificial perimeter and bottom unless closed is requested.
    std::vector<Face> surface(bool closed=false) const;
    // Incident faces and their one-ring neighbours for derived surfaces.
    std::vector<Face> patch(unsigned knot) const;
    std::optional<Pick> first(Vec eye,Vec direction,double reach) const;
    bool dig(Revision expected,unsigned knot,Part part,double depth=.625);
    bool replace(Revision expected);
    const Journal &journal() const {return history;}
    Revision revision() const {return history.revision();}
    std::span<const Cut> cuts() const {return edits;}
    Ledger retained() const;
    const Ledger &stock() const {return removed;}
    static Inventory total(const Ledger &);
    save::Bytes checkpoint() const;
    static Strata restore(Layout,records::View);
    size_t storageBytes() const;
private:
    Layout chart;
    std::vector<Cut> edits;
    Ledger removed{};
    Journal history;
    uint32_t signature{};
    using Ids=std::array<unsigned,3>;
    Ids ids(unsigned root,bool second) const;
    Vec vertex(unsigned i,Part part) const;
    template<class F> void emit(Ids,F) const;
    bool change(unsigned knot,Part part,double value,bool returning);
};
} // namespace spatial
