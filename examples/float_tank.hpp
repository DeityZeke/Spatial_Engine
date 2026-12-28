#pragma once
#include "buoyancy.hpp"

namespace spatial::examples {
struct FloatTank {
    static constexpr Box raft{{-1.5,0,-.625},{1.5,.75,.625}},
                         plate{{-.5,0,-.3125},{.5,.125,.3125}},
                         tank{{-3,0,-2},{3,3,2}};
    static constexpr unsigned maxBallast=3;
    Buoyancy rig;
    FloatTank();
    unsigned ballast() const {return static_cast<unsigned>(rig.stock().definitions().size()-1);}
    void advance() {rig.advance();}
    const char *key(int);
    save::Bytes checkpoint() const;
    static FloatTank restore(records::View);
private:
    explicit FloatTank(Buoyancy restored):rig(std::move(restored)) {}
};
} // namespace spatial::examples
