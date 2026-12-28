#pragma once
#include "natural_water.hpp"

namespace spatial::examples {
// Authored terrain and intervention recipe for the two clients.
struct Valley {
    static constexpr unsigned width=36,depth=24,source=7*width+6,lake=13*width+29,
        dam=10*width+16,cut=13*width+7,landing=11*width+23,outlet=7*width+11;
    NaturalWater water;
    Valley();
    void advance() {water.advance();}
    const char *key(int);
    bool dammed() const {return flags&1;}
    bool diverted() const {return flags&2;}
    bool excavated() const {return flags&4;}
    bool raised() const {return flags&8;}
    save::Bytes checkpoint() const;
    static Valley restore(records::View);
private:
    unsigned flags{};
    Valley(unsigned f,NaturalWater w):water(std::move(w)),flags(f) {}
};
} // namespace spatial::examples
