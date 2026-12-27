#pragma once
#include "mvx_fixture.hpp"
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
Assets sculpt(const std::map<mvx::Key,mvx::Block> &,const std::vector<uint32_t> &palette,unsigned scale);
unsigned wedge(int normalX,int normalY);
Assets stove(const std::filesystem::path &root);
Assets load(const std::filesystem::path &root);
} // namespace clearing::inspection
