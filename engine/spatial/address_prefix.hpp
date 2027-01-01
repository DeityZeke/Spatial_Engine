#pragma once
#include "spatial.hpp"
#include <bit>

// Arithmetic on aligned addresses in ONE frame. No provider coverage, world
// conversion, overflow wrapping or change to spatial::index's admitted range.
namespace spatial::prefix {
using Word = std::uint64_t;
using Point = std::array<Cell,3>;
using Levels = std::array<unsigned,3>;
constexpr Word sign = Word{1} << 63;

// Bias puts signed cell order in [0, 2^64). The root (64 local bits)
// contains both halves. Its exclusive upper endpoint is not a Cell.
constexpr Word rank(Cell c) { return Word(c) ^ sign; }
constexpr Cell unrank(Word r) { return std::bit_cast<Cell>(r ^ sign); }
constexpr Word mask(unsigned bits) {
    if (bits>64) throw std::invalid_argument("address width");
    return bits==64 ? UINT64_MAX : (Word{1} << bits)-1;
}
struct Axis {
    Word base,offset;
};
constexpr Axis split(Cell c,unsigned bits) {
    Word local=mask(bits);
    return {rank(c) & ~local,rank(c) & local};
}
constexpr Cell join(Axis a,unsigned bits) {
    Word local=mask(bits);
    if ((a.base & local) || (a.offset & ~local)) throw std::out_of_range("misaligned address");
    return unrank(a.base | a.offset);
}
constexpr Point origin(Point p, Levels bits) {
    for (int i=0;i<3;++i) p[i]=unrank(split(p[i],bits[i]).base);
    return p;
}
// Minimum common dyadic support per axis. Max of these levels gives the cube.
constexpr Levels common(Point a,Point b) {
    Levels result{};
    for (int i=0;i<3;++i) result[i]=unsigned(std::bit_width(rank(a[i]) ^ rank(b[i])));
    return result;
}

// Separate direction on a cell is the half-open negative mapping -m-1.
// On a displacement the negative mapping is -m. Never conflate the two.
struct DirectedCell {
    bool negative;
    Word magnitude;
    constexpr bool operator==(const DirectedCell &) const = default;
    constexpr Cell decode() const {
        if (magnitude>=sign) throw std::out_of_range("cell outside signed domain");
        return negative ? -1-Cell(magnitude) : Cell(magnitude);
    }
    // Full 64-bit M plus a separate direction supports [-2^64, 2^64).
    // Stay in that representation until the signed conversion is safe.
    constexpr std::optional<DirectedCell> neighbour(bool positive) const {
        if (negative==positive) {
            if (!magnitude) return DirectedCell{!negative,0};
            return DirectedCell{negative,magnitude-1};
        }
        if (magnitude==UINT64_MAX) return {};
        return DirectedCell{negative,magnitude+1};
    }
};
constexpr DirectedCell directed(Cell x) { return {x<0,x<0 ? Word(-1-x) : Word(x)}; }
struct WideDistance {
    bool high;
    Word low;
    constexpr bool operator==(const WideDistance &) const = default;
};
constexpr WideDistance distance(DirectedCell a,DirectedCell b) {
    if (a.negative==b.negative)
        return {false,std::max(a.magnitude,b.magnitude)-std::min(a.magnitude,b.magnitude)};
    // Both origin-adjacent cells have M=0 but lie one address apart.
    // Split a.M + b.M + 1 across two limbs without overflowing either.
    Word room=UINT64_MAX-a.magnitude;
    return b.magnitude>=room ? WideDistance{true,b.magnitude-room}
                             : WideDistance{false,a.magnitude+b.magnitude+1};
}
struct Delta {
    bool negative;
    Word magnitude;
};
constexpr Delta difference(Cell to,Cell from) {
    return to<from ? Delta{true,rank(from)-rank(to)} : Delta{false,rank(to)-rank(from)};
}
constexpr std::optional<Cell> shifted(Cell c,Delta d) {
    Word r=rank(c);
    if (d.negative) {
        if (d.magnitude>r) return {};
        return unrank(r-d.magnitude);
    }
    if (d.magnitude>UINT64_MAX-r) return {};
    return unrank(r+d.magnitude);
}
} // namespace spatial::prefix
