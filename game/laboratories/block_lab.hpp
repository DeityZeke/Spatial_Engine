#pragma once
#include "block_motion.hpp"
#include "clearing.hpp"

namespace clearing {
class BlockLab {
    unsigned kit,selection{};
    mechanics::BlockRig rig;
public:
    explicit BlockLab(unsigned trial=1);
    const char *name() const;
    const auto &body() const {return rig;}
    unsigned selected() const {return selection;}
    unsigned samples() const {return kit==2?1:2;}
    bool shelf() const {return kit==5;}
    void advance() {rig.advance();}
    const char *key(int);
    Scene scene(Style,bool) const;
    save::Bytes checkpoint() const;
    static BlockLab restore(records::View);
};
}
