#pragma once
#include "mvx_fixture.hpp"
#include <array>
#include <cmath>
#include <map>
#include <cstdint>
#include <filesystem>
#include <vector>

namespace clearing::inspection {
// Shader words. Three asset descriptors, plane directory, clipping planes,
// then palettes, chunk directories and one copy of each populated block.
struct Assets {
    std::vector<uint32_t> words;
    size_t cells[3]{}, chunks[3]{}, shaped[3]{};
};
// Build the same inspection image from authored cells in memory.
// Generated assets may carry fitted cell planes. This extension is local
// to the in-memory single-asset image. Native MVX IDs remain unchanged.
// With this flag the low 12 bits retain their palette index. Bits 12..30
// select a count + float4 record in the side table at descriptor 1.
using Slope=std::array<float,4>;
using Shoulders=std::map<unsigned,std::vector<Slope>>;
constexpr uint32_t fitted=1u<<31;
// A private cut record holds a 25-bit word address and five palette bits.
// It never enters native assets or saved data.
constexpr uint32_t carved=1u<<30;
inline bool isCarved(uint32_t v) {return (v&(fitted|carved))==carved;}
inline unsigned materialIndex(uint32_t v) {return v&(isCarved(v)?31:4095);}
inline bool validSlope(Slope s) {
    const auto [x,y,z,h]=s;
    return std::abs(x*x+y*y+z*z-1)<1e-5 && std::abs(h)<.5f*(std::abs(x)+std::abs(y)+std::abs(z));
}
inline uint32_t planes(const std::vector<uint32_t> &w,uint32_t v) {
    if(!(v&fitted))return w[24+((v>>12)&255)*24+(v>>20)];
    auto addr=w[8]+5*((v&~fitted)>>12);
    return w[addr]?addr:w[addr+1];
}
Assets sculpt(const std::map<mvx::Key,mvx::Block> &,const std::vector<uint32_t> &palette,unsigned scale,
              const std::vector<Slope> &slopes={},const Shoulders &extra={});
unsigned wedge(int normalX,int normalY,int normalZ=0);
// Signed, one-based world axes of local X and Y in the MVX rotation set.
unsigned oriented(unsigned shape,int x,int y);
Assets stove(const std::filesystem::path &root);
Assets stoveData(const mvx::Bytes &data);
Assets load(const std::filesystem::path &root);
} // namespace clearing::inspection
