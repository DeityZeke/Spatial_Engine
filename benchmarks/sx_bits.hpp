#pragma once
// SX1 trial. A bit carries evidence about one discrete support in this
// specific provider. Cells of mixed material must decline this encoding.
#include <array>
#include <bit>
#include <cstdint>
#include <stdexcept>

namespace sx_bits {
using Word=std::uint64_t;
using Cell=std::uint8_t;
using Page=std::array<Cell,64>;
constexpr Cell unknown=15, partial=16; // IDs 1..14, zero = empty
constexpr unsigned index(unsigned x,unsigned y,unsigned z) {return x+4*y+16*z;}
enum class State {unknown,empty,partial,full};

struct Coverage {
    Word known{},possible{},full{};
    bool valid() const {return !(possible&~known) && !(full&~possible);}
    Word clear(Word q) const {return q&known&~possible;}
    Word candidates(Word q) const {return q&(possible|~known);}
    State summary() const {
        if(known!=~Word{})return State::unknown;
        if(!possible)return State::empty;
        return ~full?State::partial:State::full;
    }
    void add(unsigned i,State s) {
        Word b=Word{1}<<i;
        if(s!=State::unknown)known|=b;
        if(s==State::partial || s==State::full)possible|=b;
        if(s==State::full)full|=b;
    }
};

struct Evidence {
    Coverage coverage;
    std::array<Word,4> id{};
    explicit Evidence(const Page &page) {
        for(unsigned i=0;i<64;++i) {
            Cell v=page[i];
            if(v==unknown)continue;
            if(v==partial || v>=partial+unknown)throw std::invalid_argument("invalid SX1 cell");
            coverage.add(i,v==0?State::empty:v&partial?State::partial:State::full);
            for(unsigned p=0;p<4;++p)id[p]|=Word((v>>p)&1)<<i;
        }
    }
    Word material(unsigned m) const {
        if(!m || m>=unknown)throw std::out_of_range("material unavailable");
        Word match=coverage.possible;
        for(unsigned p=0;p<4;++p)match&=(m>>p)&1?id[p]:~id[p];
        return ~coverage.known|match;
    }
};

// Neighbours are -x,+x,-y,+y,-z,+z. A missing page supplies its own
// explicitly chosen boundary value, never implicitly interpreted as air.
inline Word neighbours(Word here,const std::array<Word,6> &around) {
    constexpr Word low[]{0x1111111111111111ull,0x000f000f000f000full,0xffffull};
    Word result{};
    for(unsigned axis=0;axis<3;++axis) {
        unsigned step=1u<<(2*axis);
        Word lo=low[axis],hi=lo<<(3*step);
        result|=((here&~hi)<<step)|((here&~lo)>>step);
        result|=((around[axis*2]&hi)>>(3*step))|((around[axis*2+1]&lo)<<(3*step));
    }
    return result;
}
// Coordinates wrap only at an explicitly supplied page seam.
inline Word connected(Word traversable,Word seed) {
    Word seen=traversable&seed;
    for(;;) {
        Word next=seen|(traversable&neighbours(seen,{}));
        if(next==seen)return seen;
        seen=next;
    }
}
} // namespace sx_bits
