#pragma once
#include "spatial.hpp"

namespace spatial {
// Local metres and relative linear RGB. Sources have finite support.
// An unlit source keeps its identity and has zero output.
struct PointLight {
    float x,y,z,radius;
    float red,green,blue;
    uint32_t id;
    bool active() const { return red>0 || green>0 || blue>0; }
    Vec centre() const { return {x,y,z}; }
    Vec output() const { return {red,green,blue}; }
    bool operator==(const PointLight &) const=default;
};
static_assert(sizeof(PointLight)==32);
struct DirectSample {
    Vec rgb{};
    uint32_t candidates{}, shadows{}, contributing{};
};

// A bounded local index. Each tile holds indices in the source's stable order.
// Project onto XZ only for discovery, then test the full 3D distance.
class LightField {
    std::vector<PointLight> lights;
    std::vector<uint32_t> offsets,refs;
    int x0{},z0{};
    uint32_t width{},depth{},on{};
  public:
    static constexpr int pitch=4;
    // Nonzero leaf size compiles tile lists from a shared regional index
    // instead of distributing each light directly into the tiles.
    explicit LightField(std::vector<PointLight> sorted,unsigned regionMetres=0);
    std::span<const PointLight> sources() const { return lights; }
    std::span<const uint32_t> starts() const { return offsets; }
    std::span<const uint32_t> indices() const { return refs; }
    std::array<int,4> layout() const { return {x0,z0,int(width),int(depth)}; }
    uint32_t active() const { return on; }
    std::span<const uint32_t> candidates(Vec p) const;

    // Unit surface normal. The caller supplies the opaque segment test, so
    // this query does not depend on a camera, geometry provider or renderer.
    template<class Blocked>
    DirectSample sample(Vec p,Vec normal,Blocked blocked,bool exhaustive=false) const {
        DirectSample s;
        auto visit=[&](const PointLight &l) {
            ++s.candidates;
            if(!l.active()) return;
            auto v=l.centre()-p;
            double d2=dot(v,v),r2=double(l.radius)*l.radius;
            double cosine=dot(v,normal);
            if(d2>=r2 || cosine<=0 || d2<=1e-8) return;
            ++s.shadows;
            if(blocked(p,l.centre())) return;
            double edge=1-d2/r2;
            s.rgb=s.rgb+l.output()*(cosine/std::sqrt(d2)*edge*edge/(.3+d2));
            ++s.contributing;
        };
        if(exhaustive) for(auto &l:lights) visit(l);
        else for(auto i:candidates(p)) visit(lights[i]);
        return s;
    }
};
} // namespace spatial
