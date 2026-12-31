#pragma once
#include "flora.hpp"
#include "spatial.hpp"
#include <vector>

namespace clearing {
class Terrain;
namespace flora {
// A disposable neighbourhood of 8 m pages. Every 2 m square starts with
// its vertical interval followed by 4 x 4 half-metre root supports.
// Relative word addresses live between the tree list and Crown water.
using Word=std::uint32_t;
constexpr unsigned start=1u<<20, pageWords=16*(2+2*16)+2, pages=64;
constexpr unsigned models=start+pages*pageWords, variants=2;
constexpr unsigned blocks=8*8*16;
constexpr unsigned maxEnd=models+count*variants*blocks*33;
const std::vector<Word> &library();

struct Cover {
    std::vector<Word> packet;
    void invalidate(){seed=0;}
    // Caller prepares the terrain pages and eastern stations first.
    std::vector<unsigned> update(const Terrain &,spatial::Vec eye,bool stationsChanged);
private:
    struct Page {int x,z;};
    std::array<Page,pages> origins{};
    unsigned seed{};
    std::uint64_t revision{};
};
} // namespace flora
} // namespace clearing
