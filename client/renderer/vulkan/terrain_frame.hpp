#pragma once
#include "preview.hpp"
#include <array>
#include <cstring>
#include <stdexcept>

namespace preview {
// One exact GPU image per device. The terrain shader reads only the
// projection, active markers, installation and published word buffer before HUD.
// Input order and float bit patterns matter. No probabilistic key.
class TerrainFrame {
    Camera camera{};
    std::array<WindTrail,16> markers{};
    TerrainInstallation site;
    bool valid{},staged{};
    bool unchanged(const TerrainInstallation *current) const {
        if(!current)return site.nodes.empty();
        return site.nodes.size()==current->nodes.size() &&
               std::memcmp(&site.header,&current->header,sizeof(site.header))==0 &&
               std::memcmp(site.nodes.data(),current->nodes.data(),site.nodes.size()*sizeof(site.nodes[0]))==0;
    }
public:
    void invalidate(){valid=staged=false;}
    // A draw can be abandoned before present() queues it. Only a queued
    // write, ordered before the next draw by the device fence, can be read.
    void submitted(){
        if(staged)valid=true;
        staged=false;
    }
    bool prepare(Camera view,std::span<const WindTrail> active,const TerrainInstallation *installation=nullptr) {
        static_assert(sizeof(Camera)==128 && sizeof(WindTrail)==48);
        if(active.size()>markers.size())throw std::length_error("Terrain marker capacity");
        if(installation && installation->nodes.empty())throw std::invalid_argument("Empty installation");
        view.trailCount=unsigned(active.size());
        if(valid && std::memcmp(&view,&camera,sizeof(view))==0 &&
           (active.empty() || std::memcmp(markers.data(),active.data(),active.size_bytes())==0) &&
           unchanged(installation))
            return true;
        valid=false;
        staged=false;
        if(installation)site=*installation;
        else site.nodes.clear();
        camera=view;
        if(!active.empty())std::memcpy(markers.data(),active.data(),active.size_bytes());
        staged=true;
        return false;
    }
};
}
