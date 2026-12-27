#pragma once
#include "basin.hpp"
#include "spill.hpp"

namespace spatial {
// One physical owner at a time. The settled representation has a W1
// inventory plus signed differences from its uniform hydrostatic projection.
// These partition that inventory for exact W2 reconstruction.
class BasinSpill {
    struct Run {
        unsigned end; // exclusive row-major index
        double floor, deltaKg, deltaJ;
    };
    struct Settled {
        SettledBasin basin;
        unsigned width, depth;
        double pitch, rim;
        SpillTank tank;
        Liquid collected;
        records::U64 tick;
        std::vector<Run> runs;
        Liquid projected(double floor) const;
        size_t storageBytes() const;
    };
    std::variant<SpillField,Settled> owner;
    static SpillField expand(const Settled &);

public:
    enum class Result { accepted, unchanged, active, wall, shape, boundary, head, temperature, precision, storage };
    struct Report {
        Result result;
        unsigned runs{};
        double maxDepthError{}, absoluteKg{}; // before applying signed differences
    };

    explicit BasinSpill(SpillField field) : owner(std::move(field)) {}
    bool compact() const {return std::holds_alternative<Settled>(owner);}
    // Uniform W1 projection for aggregate queries. Use tile() for exact samples.
    const SettledBasin *settled() const {
        auto p=std::get_if<Settled>(&owner);
        return p ? &p->basin : nullptr;
    }
    bool resting() const {return compact() || std::get<SpillField>(owner).resting();}
    // Call at a rest transition. Failed qualification keeps the original field.
    Report settle();
    // Return the active owner for an edit. References expire on transition.
    SpillField &activate();
    // Explicit finite transfer from a separate W1 donor into an empty
    // elevated W2 tank. Tank outlet and transit use the original solver.
    void feed(SettledBasin &donor, double kg);
    SpillStep advance();
    SpillTile tile(unsigned i) const;
    size_t storageBytes() const;
    save::Bytes checkpoint() const; // ordinary SPL1, no scheduler or residual cache
};
} // namespace spatial
