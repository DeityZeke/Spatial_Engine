#pragma once
#include "village.hpp"
#include "visibility.hpp"
#include <map>
#include <string>

namespace clearing {
// Integer half-open runs in module space. Each stamp paints or clears
// complete cells. Later stamps take precedence. Keep the recipe for queries.
struct Stamp {
    int lo[3],hi[3];
    unsigned material;
    bool detail;
};
struct Module {
    std::vector<Stamp> stock;
    void fill(int x,int y,int z,int w,int h,int d,unsigned material,bool detail=false);
    unsigned cell(int x,int y,int z) const;
    Box bounds{};
    preview::IndexRange fine,coarse;
    uint64_t occupied{};
};
struct Carpentry {
    struct Piece {
        std::string name;
        Vec at, x,y,z;
        enum Motion { fixed, sliding, awning, glow, dark, removable } motion;
    };
    std::map<std::string,Module> library;
    std::vector<Piece> plan;
    preview::Indexed surfaces;
    uint64_t occupied{};
    Carpentry();
    std::vector<preview::Instance> place(const World &,const Village &) const;
};
} // namespace clearing
