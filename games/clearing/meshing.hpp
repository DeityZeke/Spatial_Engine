#pragma once
#include "inspection.hpp"
#include "indexed.hpp"
#include <array>

namespace clearing::inspection {
enum class Path { native, skip, faces, greedy, archive, tree };
inline constexpr const char *names[]{"Native","Skip empty","Faces","Greedy","Field Lab","Tree"};
inline bool rasterized(Path p) { return p==Path::faces || p==Path::greedy || p==Path::archive; }
struct Surfaces {
    preview::Indexed mesh;
    std::array<preview::IndexRange,3> ranges{};
    size_t rectangles{}, units{}, clipped{};
};
Surfaces buildSurfaces(const Assets &assets, Path path, const std::filesystem::path &root);
struct EditResult {
    unsigned blocks{}, removed{};
    size_t bytes{}, indices{};
    double rebuildMs{};
};
// Local CPU control. Cut one shared chunk boundary in a scratch copy.
EditResult cutTest(const Assets &, Path path,int centre=0);
} // namespace clearing::inspection
