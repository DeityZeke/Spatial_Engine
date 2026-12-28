#pragma once
#include "channel.hpp"

namespace spatial::examples {
struct Reach {
    static constexpr unsigned length=36,gate=27;
    static constexpr double width=2.;
    OpenChannel water;
    Reach();
    void advance() {water.advance();}
    const char *key(int);
    bool closed() const {return !water.opening();}
    save::Bytes checkpoint() const;
    static Reach restore(records::View);
private:
    explicit Reach(OpenChannel w):water(std::move(w)) {}
};
} // namespace spatial::examples
