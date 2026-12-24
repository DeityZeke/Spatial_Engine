#include "lighting.hpp"
#include "regions.hpp"

namespace spatial {
namespace {
int tile(double x) {
    if(!std::isfinite(x) || std::abs(x)>1e7) throw std::invalid_argument("Light extent outside local region");
    return int(std::floor(x/LightField::pitch));
}
struct Range { int left,right,front,back; };
Range bounds(const PointLight &l) {
    // Include touching tiles and guard float roundoff at a tile boundary.
    double r=double(l.radius)+.001;
    return {tile(l.x-r),tile(l.x+r),tile(l.z-r),tile(l.z+r)};
}
}
LightField::LightField(std::vector<PointLight> sorted,unsigned regionMetres):lights(std::move(sorted)) {
    constexpr size_t maxTiles=4'000'000, maxRefs=64'000'000;
    if(lights.size()>1'000'000) throw std::length_error("Light source budget");
    int x1=0,z1=0;
    size_t total=0;
    for(size_t i=0;i<lights.size();++i) {
        auto &l=lights[i];
        if((i && lights[i-1].id>=l.id) || !(l.radius>0) || !std::isfinite(l.y) ||
           !std::isfinite(l.red) || !std::isfinite(l.green) || !std::isfinite(l.blue) ||
           l.red<0 || l.green<0 || l.blue<0) throw std::invalid_argument("Invalid light or source order");
        auto [a,b,c,d]=bounds(l);
        if(!l.active()) continue;
        x0=on?std::min(x0,a):a;
        z0=on?std::min(z0,c):c;
        x1=on?std::max(x1,b):b;
        z1=on?std::max(z1,d):d;
        ++on;
        uint64_t count=uint64_t(b-a+1)*(d-c+1);
        if(count>maxRefs-total) throw std::length_error("Light overlap budget");
        total+=size_t(count);
    }
    if(on) {
        width=uint32_t(x1-x0+1);
        depth=uint32_t(z1-z0+1);
    }
    if(uint64_t(width)*depth>maxTiles) throw std::length_error("Light tile budget");
    offsets.resize(width*depth+1);
    if(regionMetres && on) {
        std::vector<RegionEntry> entries;
        entries.reserve(on);
        for(uint32_t i=0;i<lights.size();++i) if(lights[i].active()) {
            auto &l=lights[i];
            auto p=l.centre();
            double r=l.radius+.001;
            Vec d{r,r,r};
            entries.push_back({{p-d,p+d},i});
        }
        RegionIndex regions(entries,regionMetres);
        refs.reserve(total);
        // Project conservative groups to all receiver tiles regardless of
        // the camera. Keep the same summation order as exhaustive evaluation.
        for(unsigned i=0;i<width*depth;++i) {
            int x=int(i%width)+x0,z=int(i/width)+z0;
            regions.visit([&](Box b) {
                return b.lo.x<(x+1)*pitch && b.hi.x>=x*pitch &&
                       b.lo.z<(z+1)*pitch && b.hi.z>=z*pitch;
            },[&](uint32_t id) {
                auto b=bounds(lights[id]);
                if(x>=b.left && x<=b.right && z>=b.front && z<=b.back) refs.push_back(id);
            });
            std::sort(refs.begin()+offsets[i],refs.end());
            offsets[i+1]=uint32_t(refs.size());
        }
        if(refs.size()!=total) throw std::logic_error("Regional light coverage mismatch");
        return;
    }
    auto distribute=[&](auto put) {
        for(uint32_t i=0;i<lights.size();++i) if(lights[i].active()) {
            auto [a,b,c,d]=bounds(lights[i]);
            for(int z=c;z<=d;++z)
                for(int x=a;x<=b;++x)
                    put((z-z0)*width+(x-x0),i);
        }
    };
    distribute([&](unsigned slot,unsigned){++offsets[slot+1];});
    for(size_t i=1;i<offsets.size();++i) offsets[i]+=offsets[i-1];
    auto cursor=offsets;
    refs.resize(total);
    distribute([&](unsigned slot,unsigned i){refs[cursor[slot]++]=i;});
}
std::span<const uint32_t> LightField::candidates(Vec p) const {
    auto x=uint32_t(tile(p.x)-x0),z=uint32_t(tile(p.z)-z0);
    if(x>=width || z>=depth) return {};
    unsigned i=z*width+x;
    return indices().subspan(offsets[i],offsets[i+1]-offsets[i]);
}
} // namespace spatial
