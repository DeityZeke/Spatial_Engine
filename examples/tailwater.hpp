#pragma once
#include "basin_channel.hpp"

namespace spatial::examples {
struct Tailwater {
    static constexpr unsigned length=36;
    static constexpr double width=2.;
    static constexpr Box bounds{{36,1,10},{42,3.75,14}}; // world
    static std::shared_ptr<const Domains> bed();
    BasinChannel water;
    Tailwater();
    bool closed() const {return !water.opening();}
    const char *key(int);
    void advance() {water.advance();}
    save::Bytes checkpoint() const;
    static Tailwater restore(records::View);
};
} // namespace spatial::examples
