#pragma once
#include "indexed.hpp"
#include <algorithm>
#include <cmath>
#include <span>

namespace preview {
// Same layout as the indirect selection shader. Camera looks along +Z.
struct Instance {
    float origin[4],x[4],y[4],z[4];
    float centre[4],extent[4];
    uint32_t first,count,coarse,lowCount;
    bool operator==(const Instance &) const=default;
};
static_assert(sizeof(Instance)==112);
enum class Visibility : unsigned { all, cpu, gpu, detail, region8, region16, region32, region64 };
inline constexpr const char *modes[]{"Full","CPU","GPU","GPU + LOD","Regions 8 m","Regions 16 m","Regions 32 m","Regions 64 m"};
inline unsigned regionSize(Visibility v) {
    return v<Visibility::region8?0:8u<<(unsigned(v)-unsigned(Visibility::region8));
}
inline bool inView(const Instance &m,const float *eye,const float *f) {
    float scale=1/std::sqrt(f[0]*f[0]+f[2]*f[2]);
    float right[]{f[2]*scale,0,-f[0]*scale};
    float up[]{f[1]*right[2],f[2]*right[0]-f[0]*right[2],-f[1]*right[0]};
    auto outside=[&](const float *side,float factor,float sign) {
        float d=0;
        for(int i=0;i<3;++i) {
            float n=f[i]*factor+sign*side[i];
            d+=n*(m.centre[i]-eye[i])+std::abs(n)*m.extent[i];
        }
        return d<-.002f;
    };
    for(float s:{-1.f,1.f})
        if(outside(right,512.f/475,s)||outside(up,288.f/475,s)) return false;
    return true;
}
} // namespace preview
