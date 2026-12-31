#pragma once
#include "save_file.hpp"
#include "spatial.hpp"
#include <bit>
#include <limits>

namespace spatial::records {
using U32 = std::uint32_t;
using U64 = std::uint64_t;
using View = std::span<const std::uint8_t>;
static_assert(sizeof(double) == 8 && std::numeric_limits<double>::is_iec559);
inline void valid(bool ok) {
    if (!ok)
        throw std::invalid_argument("invalid checkpoint record");
}
// Accidental corruption check on the payload. No authenticity guarantee.
inline U32 checksum(View v) {
    U32 h = 2166136261u;
    for (auto b : v)
        h = (h ^ b) * 16777619u;
    return h;
}
struct Writer {
    save::Bytes data;
    void put(U32 x) {
        for (int i = 0; i < 4; i++)
            data.push_back(std::uint8_t(x >> (8 * i)));
    }
    void wide(U64 x) {
        put(U32(x));
        put(U32(x >> 32));
    }
    void real(double x) {
        valid(std::isfinite(x));
        wide(std::bit_cast<U64>(x));
    }
    void vec(Vec v) {
        real(v.x);
        real(v.y);
        real(v.z);
    }
    void box(Box b) {
        vec(b.lo);
        vec(b.hi);
    }
};
struct Reader {
    View rest;
    View take(size_t n) {
        valid(n <= rest.size());
        auto part = rest.first(n);
        rest = rest.subspan(n);
        return part;
    }
    U32 get() {
        auto b = take(4);
        return U32(b[0]) | (U32(b[1]) << 8) | (U32(b[2]) << 16) | (U32(b[3]) << 24);
    }
    U64 wide() {
        U64 lo = get();
        return lo | (U64(get()) << 32);
    }
    double real() {
        double x = std::bit_cast<double>(wide());
        valid(std::isfinite(x));
        return x;
    }
    Vec vec() { return {real(), real(), real()}; }
    Box box() { return {vec(), vec()}; }
};

inline void seal(Writer &w,save::Budget budget=save::Budget::ordinary) {
    w.put(checksum(w.data));
    valid(w.data.size()<=save::limit(budget));
}
inline Reader openChecked(View bytes,save::Budget budget=save::Budget::ordinary) {
    valid(bytes.size()>=4 && bytes.size()<=save::limit(budget));
    auto payload=bytes.first(bytes.size()-4);
    valid(checksum(payload)==Reader{bytes.last(4)}.get());
    return {payload};
}
} // namespace spatial::records
