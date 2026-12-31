#pragma once
#include "landscape.hpp"

namespace formations {
// WQ7. A versioned fresh world uses exactly these defaults. A preview
// uses the identical station builder but never becomes a survey save.
struct LandformBlueprint {
    enum class Margin {seeded,inland,shore};
    Margin margin=Margin::seeded;
    static constexpr double highstand=92.; // metres, contour only
    double calderaRise=144;     // metres from foot to rim
    double relief=130;          // sandstone table above the playa, metres
    double jointSpacing=38;     // metres across strike
    double strike=.17;          // nominal dx/dz, modified by seed
    double incision=.16;        // fraction of drop per fine pass before resistance
    double diffusion=.10;       // fraction toward neighbour mean per fine pass
    Landscape preview(const spatial::Geology &) const;
private:
    friend class Landscape;
    void compose(Landscape &,unsigned seed) const;
};
}
