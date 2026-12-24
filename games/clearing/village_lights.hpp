#pragma once
#include "village.hpp"
#include "lighting.hpp"

namespace clearing {
// Two permanent slots per plot. Use the same local frame as the scene pages.
// Flame brightness follows combustion, with a small rendering-only flicker in GLSL.
struct VillageLights {
    enum Method : unsigned { tiles, all, sky };
    static constexpr const char *names[]{"Tiles","All","Sky"};
    Method method=tiles;
    unsigned sent=3;
    spatial::LightField field{{}};

    void cycle() { method=Method((method+1)%3); }

    bool refresh(const World &world,const Village &v,double localBurn) {
        std::vector<spatial::PointLight> sources;
        unsigned count=v?unsigned(v.lots.size()):1;
        sources.reserve(count*2);
        for(unsigned i=0;i<count;++i) {
            auto &w=v?v.house(i):world;
            auto shift=v?v.lots[i].origin-v.lots[v.focus].origin:Vec{};
            float x=float(shift.x),z=float(shift.z);
            float lamp=w.lit?2.8f:0.f;
            float burn=float(!v || i==v.focus?localBurn:w.burning?w.firePower(v.lots[i].air):0.);
            float fire=6.8f*burn;
            sources.push_back({x+1.1f,1.6f,z-.5f,12,lamp,.57f*lamp,.23f*lamp,2*i});
            sources.push_back({x,.86f,z+3.79f,12,fire,.42f*fire,.12f*fire,2*i+1});
        }
        auto prior=field.sources();
        bool change=!std::equal(prior.begin(),prior.end(),sources.begin(),sources.end());
        if(change) {
            field=spatial::LightField(std::move(sources),16);
            sent=3;
        }
        return sent!=method;
    }
};
} // namespace clearing
