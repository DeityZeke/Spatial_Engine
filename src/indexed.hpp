#pragma once
#include <cstdint>
#include <cstddef>
#include <vector>

namespace preview {
// Triangle lists share one allocation. Index offsets are in elements.
struct Vertex {
    float point[3], normal[3];
    uint32_t color;
};
struct IndexRange {
    uint32_t first{}, count{};
    uint32_t placement{UINT32_MAX}; // default uses draw order
};
struct Indexed {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    size_t bytes() const { return vertices.size()*sizeof(Vertex)+indices.size()*sizeof(uint32_t); }
};
} // namespace preview
