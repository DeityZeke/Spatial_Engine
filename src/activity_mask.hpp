#pragma once
#include <array>
#include <bit>
#include <cstdint>

namespace spatial {
// Ascending set addresses. The caller defines their meaning and lifetime.
template<class Visit> constexpr void eachSetBit(std::uint64_t word,Visit visit) {
    while(word) {
        visit(std::countr_zero(word));
        word&=word-1;
    }
}
template<std::size_t Size,class Visit>
constexpr void eachSetBit(const std::array<std::uint64_t,Size> &bits,Visit visit) {
    for(std::size_t i=0;i<Size;++i)
        eachSetBit(bits[i],[&](int index){visit(64*i+index);});
}

// Half-squares split along min/min to max/max. Bits 2*x and 2*x+1
// denote the north/east and south/west owners. Return every incident
// internal edge, even when only its receiving neighbour is active.
// Input covers the whole rectangle. A missing row cannot imply dry.
template<int Width,std::size_t Rows,class Visit>
constexpr void triangleFrontier(const std::array<std::uint64_t,Rows> &active,Visit visit) {
    static_assert(Width>0 && Width<=32);
    constexpr auto lanes=UINT64_C(0x5555555555555555)>>(64-2*Width);
    constexpr auto interior=lanes>>2;
    std::uint64_t previous=0;
    for(std::size_t z=0;z<Rows;++z) {
        auto a=active[z]&lanes,b=(active[z]>>1)&lanes;
        auto diagonal=a|b, north=z?a|previous:0, east=(a|(b>>2))&interior;
        previous=b;
        eachSetBit(diagonal|north|east,[&](int lane){
            auto bit=UINT64_C(1)<<lane;
            int square=int(z)*Width+lane/2;
            if(diagonal&bit)visit(square,0);
            if(north&bit)visit(square,1);
            if(east&bit)visit(square,2);
        });
    }
}
} // namespace spatial
