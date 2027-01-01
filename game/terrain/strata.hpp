#pragma once
#include "geology.hpp"
#include <functional>

namespace spatial {
// A nonuniform chart of triangular prisms in metres. The same diagonal
// governs floor, void and overburden. No vertical samples inside a layer.
class Strata {
public:
    static constexpr DomainId domain=0x47454f32;
    struct Knot {
        double ground{},soffit{},crest{};
        Rock base{},cap{};
        unsigned baseGroup{},capGroup{};
    };
    struct Bed {
        double base;
        Rock rock;
    };
    // A local rectangle of row-major, absolute X positions. Z and the
    // outer rim stay fixed. Rows remain strictly ordered across the join.
    struct Warp {
        unsigned x{},z{},width{};
        std::vector<double> positions;
        bool reverse{}; // reflect all cells rooted in the patch, or just marked ones
        std::vector<uint8_t> diagonals{};
        bool row(unsigned j) const {
            return j>=z && size_t(j-z)*width<positions.size();
        }
    };
    // The two floor planes are described by their chosen height at the
    // original vertex and their signed difference A - B. A missing entry
    // means equality. A local cut moves both planes by the same amount.
    struct Fold {unsigned knot; double delta;};
    struct Layout {
        std::vector<double> x,z;
        std::vector<Knot> nodes;
        double bottom{};
        // A roof may cross the low (1) or high (2) Z boundary.
        unsigned openZ{};
        // Ascending inclusive bases. The first entry (base <= bottom)
        // supplies the material below all interfaces, down to bottom.
        std::vector<Bed> beds;
        DomainId owner=domain;
        // Each subsequent interface is y = base + dipX*x + dipZ*z
        // in chart coordinates. All layers share this gradient.
        double dipX{},dipZ{};
        // Roofless tiles only. Stage matching open-Z edits on both
        // participants before publishing the joined surface.
        bool joinedFloor{};
        Warp warp{};
        std::vector<Fold> folds{};
        bool lowerEnvelope{}; // min(A,B) instead of max(A,B)
        // Interior islands in a bedded chart. A nonzero difference
        // reserves its four incident cells for the two floor planes.
        bool localFolds{};
        double delta(unsigned knot) const {
            if(folds.empty() || knot<folds.front().knot || knot>folds.back().knot)return 0.;
            auto p=std::lower_bound(folds.begin(),folds.end(),knot,
                [](const Fold &f,unsigned k){return f.knot<k;});
            return p->knot==knot?p->delta:0.;
        }
        bool foldCell(unsigned root) const {
            if(folds.empty())return false;
            if(!localFolds)return true;
            auto next=root+unsigned(x.size());
            if(next+1<folds.front().knot || root>folds.back().knot)return false;
            return delta(root) || delta(root+1) || delta(next) || delta(next+1);
        }
        bool warped(unsigned knot) const {
            if(warp.positions.empty())return false;
            auto i=knot%x.size();
            return i>=warp.x && i-warp.x<warp.width && warp.row(unsigned(knot/x.size()));
        }
        size_t patchIndex(unsigned knot) const {
            return (knot/x.size()-warp.z)*warp.width+knot%x.size()-warp.x;
        }
        bool reversed(unsigned root) const {
            return warp.reverse && warped(root) &&
                   (warp.diagonals.empty() || warp.diagonals[patchIndex(root)]);
        }
        double stationX(unsigned knot) const {
            return warped(knot)?warp.positions[patchIndex(knot)]:x[knot%x.size()];
        }
    };
    enum Part : unsigned { floor, ceiling, top, edge, underside };
    struct Face {
        Triangle triangle;
        Rock rock; // representative at centroid, resolved at contact for Pick
        unsigned group;
        Part part;
        std::array<unsigned,3> knots; // original supporting stations, including on clipped faces
        unsigned plane{}; // 1 or 2 on a clipped floor, 0 otherwise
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
    using Ledger=std::array<Inventory,unsigned(Rock::unknown)>;
    struct Cut {unsigned knot; Part part; double previous,value;};
    explicit Strata(Layout);
    const Layout &layout() const {return chart;}
    Box bounds() const;
    std::optional<Column> column(double x,double z) const;
    // Material within rock, independent of footprint and occupancy.
    // The height-only query returns unknown when the beds incline.
    Rock rockAt(Vec point,Rock fallback) const;
    Rock rockAt(double y,Rock fallback) const;
    Rock sample(Vec) const; // unknown outside the horizontal support or below the base
    // Open floor only. Minimum escape level to this chart's rim and
    // volume of the connected depression just below that level. Folded
    // floors require extra spill vertices and currently return no result.
    struct Pocket { double spill,volume; };
    std::optional<Pocket> pocket(double x,double z) const; // seed at a knot
    // Surface excludes the artificial perimeter and bottom unless closed is requested.
    std::vector<Face> surface(bool closed=false) const;
    // Visit whole triangles from chart cells touching the XZ rectangle.
    // The caller clips these candidates against its exact support.
    void visitProjected(Vec a,Vec b,const std::function<void(const Face &)> &) const;
    // Incident faces and their one-ring neighbours for derived surfaces.
    std::vector<Face> patch(unsigned knot) const;
    std::optional<Pick> first(Vec eye,Vec direction,double reach,
                              const std::function<bool(Vec)> &accept={}) const;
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
    template<class F> void emit(unsigned root,Ids,F) const;
    bool change(unsigned knot,Part part,double value,bool returning);
};
} // namespace spatial
