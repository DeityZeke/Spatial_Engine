#pragma once
#include "clearing.hpp"
#include "spill.hpp"

namespace clearing {
class SpillLab {
    unsigned kit;
    SpillField field;
    static constexpr unsigned w=19,d=11;
    static constexpr unsigned split=2*w+9,landing=8*w+9;
    static SpillField setup(unsigned);
    static unsigned port(bool right) {return 5*w+(right?11:7);}
public:
    explicit SpillLab(unsigned trial=1):kit(trial),field(setup(trial)) {}
    const char *name() const;
    const auto &body() const {return field;}
    bool resting() const {return field.resting();}
    bool closed(bool right) const;
    bool tallTank() const {return kit==6;}
    bool joined() const {return field.tile(split).floor<.2;}
    struct Reading {double left{},right{},upper{},flight{};};
    Reading measure() const;
    void advance() {field.advance();}
    const char *key(int);
    Scene scene(Style,bool) const;
    save::Bytes checkpoint() const;
    static SpillLab restore(records::View);
};
}
