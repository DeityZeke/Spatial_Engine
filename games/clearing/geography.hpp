#pragma once
#include "clearing.hpp"
#include "../../examples/formation.hpp"
#include <map>
#include <memory>

namespace clearing {
class Geography {
public:
    using Recipe=formations::Recipe;
    using Mode=formations::RidgeMode;
    using Pair=std::array<std::shared_ptr<const Strata>,2>;
    struct Aim {unsigned side,knot; Rock material; double metres;};
    struct Range {unsigned first,count;};
    struct Frame {
        // Header, then one joined chart. Keep one immutable prefix word
        // for the host renderer. All offsets here exclude that prefix.
        static constexpr unsigned header=48;
        std::vector<uint32_t> words;
        std::vector<Range> writes;
        bool rebuild{};
    };
    static constexpr unsigned views=5;
    static constexpr unsigned detail=5;
    explicit Geography(Recipe key={});
    const Recipe &recipe() const {return setting;}
    const Pair &tiles() const {return regions;}
    unsigned edits() const {return unsigned(order.size());}
    unsigned lastMask() const {return order.empty()?0:order.back();}
    void select(Recipe);
    save::Bytes checkpoint() const;
    void load(records::View);
    std::optional<Aim> pick(const Walker &) const;
    bool change(const Pair &expected,unsigned side,unsigned knot,std::optional<Vec> returnAt={});
    bool cut(const Walker &);
    bool undo(const Walker &);
    void visit(Walker &,unsigned index);
    void ensureClear(Walker &w) {if(!clear(w.eye))visit(w,view);}
    void move(Walker &,Vec delta);
    void publish();
    size_t bytes() const;
    Strata::Ledger ledger(bool stock) const;
    Frame frame;
    unsigned view{},diagnostic{};
    bool section{},inventory{},zoom{};
    double slice{},generationMs{},editMs{},packMs{},gpuMs{};
    // Measured from the current physical chart, including excavation.
    double minCrest{},maxCrest{};
    // Volume under the generated profiles, before cuts. Excludes the
    // sloping rim and the supporting bed below y=0.
    double profileVolume{};
private:
    Recipe setting;
    Pair regions;
    std::vector<uint8_t> order;
    std::map<Recipe,save::Bytes> stored;
    std::array<Strata::Ledger,2> initial{};
    bool full=true;
    mutable std::optional<Walker> lastEye;
    mutable std::optional<Aim> lastHit;
    std::array<std::optional<unsigned>,2> dirty;
    void install(Recipe,records::View);
    double clearance() const {return setting.inspector()?setting.shape.side()*.01:.04;}
    bool clear(Vec world) const;
};
} // namespace clearing
