#pragma once
#include "cold_jobs.hpp"
#include "terrain.hpp"
#include <bit>
#include <stdexcept>

namespace clearing {
// One sufficient receiver height per 8 m square. Above it, all far
// smoothstep samples in shadow() are exactly 1. Anything uncertain
// keeps the regular shader. Build from the same immutable height words
// as relief(), once per atlas, independent of the active view or edits.
struct SunBounds {
    static constexpr int side=500;
    static constexpr unsigned count=side*side;
    static std::vector<uint32_t> build(std::span<const uint32_t> atlas) {
        static_assert(Terrain::mapSize==1001 && Terrain::mapPitch==4);
        if(atlas.size()!=Terrain::mapWords)throw std::invalid_argument("sun atlas");
        std::vector<uint32_t> result(count);
        struct Tap {int x0,x1,z0,z1;float rise;};
        std::vector<Tap> taps;
        // Match the western march only. Include the bilinear neighbour
        // and pad both the address and height for floating point roundoff.
        auto first=[](float d){return int(std::floor((d-.5f-.05f)*.25f));};
        auto last=[](float d){return int(std::floor((d+8.f-.5f+.05f)*.25f))+1;};
        for(float a=15;a<520;a*=1.23f) {
            float x=-.8f*a,z=.317f*a;
            taps.push_back({first(x),last(x),first(z),last(z),(.51f-.064f)*a-.05f});
        }
        coldJobs(true,[&](unsigned lane,unsigned lanes) {
            for(int z=int(lane);z<side;z+=int(lanes)) {
                std::array<float,side> row;
                row.fill(-1.e20f);
                for(auto tap:taps) {
                    // Reuse vertical maxima across neighbouring receivers.
                    std::array<float,1001> ridge;
                    ridge.fill(-1.e20f);
                    for(int j=2*z+tap.z0;j<=2*z+tap.z1;++j) {
                        auto offset=2*1001*std::clamp(j,0,1000);
                        for(int i=0;i<=1000;++i)
                            ridge[i]=std::max(ridge[i],std::bit_cast<float>(atlas[offset+2*i]));
                    }
                    for(int x=0;x<side;++x) {
                        float h=-1.e20f;
                        for(int i=2*x+tap.x0;i<=2*x+tap.x1;++i)
                            h=std::max(h,ridge[std::clamp(i,0,1000)]);
                        row[x]=std::max(row[x],h-tap.rise);
                    }
                }
                for(int x=0;x<side;++x) {
                    // The eastern hydraulic bed can change independently.
                    // Exclude even grazing rays, plus all denser eastern marches.
                    int east=8*x-2000+8,north=8*z-2000;
                    bool live=east>=1260 ||
                        (east>=320 && north+8+std::ceil(520*.317f/8)*8>=384 && north<=1920);
                    result[x+side*z]=std::bit_cast<uint32_t>(live?1.e20f:row[x]);
                }
            }
        });
        return result;
    }
};
}
