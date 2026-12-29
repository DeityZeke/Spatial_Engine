#pragma once
#include "mvx_fixture.hpp"
#include <array>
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
constexpr uint32_t fitted=1u<<31;
inline uint32_t planes(const std::vector<uint32_t> &w,uint32_t v) {
    return v&fitted ? w[8]+5*((v&~fitted)>>12) : w[24+((v>>12)&255)*24+(v>>20)];
}
Assets sculpt(const std::map<mvx::Key,mvx::Block> &,const std::vector<uint32_t> &palette,unsigned scale,
              const std::vector<Slope> &slopes={});
unsigned wedge(int normalX,int normalY,int normalZ=0);
// Signed, one-based world axes of local X and Y in the MVX rotation set.
unsigned oriented(unsigned shape,int x,int y);
Assets stove(const std::filesystem::path &root);
Assets load(const std::filesystem::path &root);
} // namespace clearing::inspection
