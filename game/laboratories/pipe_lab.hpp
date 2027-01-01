#pragma once
#include "clearing.hpp"
#include "water_line.hpp"

namespace clearing {
class PipeLab {
    unsigned kit;
    WaterLine line;
    Liquid collector{};
    double gross{};
    static WaterLine setup(unsigned);
    static double startKg(unsigned);
public:
    explicit PipeLab(unsigned trial=1):kit(trial),line(setup(kit)) {}
    const char *name() const;
    const auto &body() const {return line;}
    Liquid spill() const {return collector;}
    double moved() const {return gross;}
    double net() const {return startKg(kit)-line.tank(0).water.kg;}
    bool resting() const {return !line.rate();}
    void advance() {gross+=std::abs(line.advance().signedKg);}
    const char *key(int);
    Scene scene(Style,bool) const;
    save::Bytes checkpoint() const;
    static PipeLab restore(records::View);
};
}
