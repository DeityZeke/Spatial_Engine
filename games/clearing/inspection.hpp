#pragma once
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
Assets stove(const std::filesystem::path &root);
Assets load(const std::filesystem::path &root);
} // namespace clearing::inspection
