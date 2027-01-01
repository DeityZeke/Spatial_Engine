#pragma once
#include "preview.hpp"
#include <array>
#include <cstring>
#include <stdexcept>

namespace preview {
// One exact GPU image per device. The terrain shader reads only the
// projection, active markers and the published word buffer before HUD.
// Input order and float bit patterns matter. No probabilistic key.
class TerrainFrame {
    Camera camera{};
    std::array<WindTrail,16> markers{};
    bool valid{},staged{};
public:
    void invalidate(){valid=staged=false;}
    // A draw can be abandoned before present() queues it. Only a queued
    // write, ordered before the next draw by the device fence, can be read.
    void submitted(){
        if(staged)valid=true;
        staged=false;
    }
    bool prepare(Camera view,std::span<const WindTrail> active) {
        static_assert(sizeof(Camera)==128 && sizeof(WindTrail)==48);
        if(active.size()>markers.size())throw std::length_error("Terrain marker capacity");
        view.trailCount=unsigned(active.size());
        if(valid && std::memcmp(&view,&camera,sizeof(view))==0 &&
           (active.empty() || std::memcmp(markers.data(),active.data(),active.size_bytes())==0))
            return true;
        camera=view;
        if(!active.empty())std::memcpy(markers.data(),active.data(),active.size_bytes());
        valid=false;
        staged=true;
        return false;
    }
};
}
