#pragma once
#include "inspection.hpp"
#include "indexed.hpp"
#include <array>
#include <map>
#include <set>

namespace clearing::inspection {
enum class Path { native, skip, faces, greedy, archive, tree };
inline constexpr const char *names[]{"Native","Skip empty","Faces","Greedy","Field Lab","Tree"};
inline bool rasterized(Path p) { return p==Path::faces || p==Path::greedy || p==Path::archive; }
struct Surfaces {
    preview::Indexed mesh;
    std::array<preview::IndexRange,3> ranges{};
    size_t rectangles{}, units{}, clipped{};
};
Surfaces sculptSurface(const Assets &);
Surfaces buildSurfaces(const Assets &assets, Path path, const std::filesystem::path &root);
// Scratch overrides by source block address, only during extraction.
using Blocks=std::map<uint32_t,std::array<uint32_t,4096>>;
using Ranges=std::map<unsigned,preview::IndexRange>;
preview::Indexed stoveSurface(const Assets &,Path,const Blocks &,const std::set<unsigned> &,Ranges &);
struct EditResult {
    unsigned blocks{}, removed{};
    size_t bytes{}, indices{};
    double rebuildMs{};
};
// Local CPU control. Cut one shared chunk boundary in a scratch copy.
EditResult cutTest(const Assets &, Path path,int centre=0);
} // namespace clearing::inspection
