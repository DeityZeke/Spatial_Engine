#pragma once
#include "strata.hpp"

namespace spatial {
// A local subtraction through rock. The aperture spans X, with a
// cross-section made of half spaces in the local YZ plane.
class RockPassage {
public:
    struct Section {
        double halfWidth{},height{};
        // y <= slope * abs(z) + intercept. Horizontal crown first.
        struct Limit {double slope,intercept;};
        std::vector<Limit> limits;
        double roof(double z) const;
        static Section shoulder(double halfWidth,double height,double radius,unsigned shape);
    };
    Vec origin;
    double reach,web;
    Section bore,cut;
    bool spans(Vec p) const;
    bool inside(Vec p,bool open) const;
    double clearance(Vec p,bool open) const;
    // Report actual rock to air transitions, ignoring internal joins.
    std::optional<double> first(Vec o,Vec d,double limit,bool open,
                                const std::function<bool(Vec)> &solid) const;
    // Intersect the three disjoint pieces of the passage with one
    // bedded chart. No assumption that the mouths end on vertical rock.
    Strata::Ledger removed(const Strata &,bool apertureOnly) const;
};
} // namespace spatial
