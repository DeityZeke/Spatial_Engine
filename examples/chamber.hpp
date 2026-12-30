#pragma once
#include "basin_site.hpp"

namespace formations {
// A reproducible set of ordinary survey strokes. No cavity, aperture or
// connectivity flags are saved. The three measurement boxes share faces.
struct Chamber {
    static constexpr spatial::Box room{{-106,-9.5625,630},{-104,-7.5625,632}};
    static constexpr spatial::Box wall{{-106.5,-9.5625,630},{-106,-7.5625,632}};
    static constexpr spatial::Box shaft{{-107,-9.5625,630.5},{-106.5,1,631}};
    static constexpr spatial::Box tool{{-106.5,-8.5625,630.5},{-106,-8.0625,631}};
    static constexpr double sill=tool.lo.y;
    static constexpr spatial::Vec inside{-105.,-9.375,630.75},outside{-106.75,-9.375,630.75};
    static bool prepare(BasinSite &site) {
        if(!site.wedges())return false;
        // Leave a collar around the experiment. Existing work elsewhere
        // in the outcrop is allowed and retains its normal undo order.
        for(auto b:site.scars())
            if(spatial::overlaps(b,{{shaft.lo.x,room.lo.y,room.lo.z},{room.hi.x,shaft.hi.y,room.hi.z}}))
                return false;
        auto stage=site;
        auto dig=[&](spatial::Vec p){
            auto b=Outcrop::cell(p,.5);
            return stage.carve(stage.generation(),b,Outcrop::boxLimit);
        };
        for(double y=room.lo.y;y<room.hi.y;y+=.5)
            for(double z=room.lo.z;z<room.hi.z;z+=.5)
                for(double x=room.lo.x;x<room.hi.x;x+=.5)if(!dig({x,y,z}))return false;
        for(double y=shaft.lo.y;y<Outcrop::bounds.hi.y;y+=.5) {
            spatial::Vec p{shaft.lo.x,y,shaft.lo.z};
            if(stage.preview(Outcrop::cell(p,.5)) && !dig(p))return false;
        }
        if(stage.scars().size()>Outcrop::playLimit || stage.space(room).capacity()!=8. ||
           stage.space(wall).capacity()!=0.)return false;
        auto vent=stage.space(shaft);
        spatial::SpaceGraph graph({&vent,1});
        auto path=graph.path(outside,{outside.x,.75,outside.z});
        if(!path || !path->connected)return false;
        site=std::move(stage);
        return true;
    }
};

// One survey per live site. Only a reported single edit may reuse
// nonintersecting partitions. Rebuild the route across all three.
class ChamberSurvey {
    std::array<spatial::SpaceRegion,3> parts{};
    static constexpr std::array bounds{Chamber::room,Chamber::wall,Chamber::shaft};
    double level{};
public:
    struct Reading {
        double room,channel,area,below,capacity;
        spatial::SpacePath path;
    };
    std::optional<Reading> reading;
    size_t measured{};
    void update(const BasinSite &site,double stage,std::optional<spatial::Box> changed={}) {
        bool dirty=false;
        for(size_t i=0;i<parts.size();++i) {
            auto &r=parts[i];
            if(r.known() && r.stamp.geometry==site.regions[0].revision()) {
                if(r.stamp.edits==site.generation())continue;
                if(changed && r.stamp.edits+1==site.generation() &&
                   !spatial::volume(spatial::intersection(*changed,bounds[i]))) {
                    r.stamp.edits=site.generation();
                    continue;
                }
            }
            r=site.space(bounds[i]);
            ++measured;
            dirty=true;
        }
        if(!dirty && stage==level && reading)return;
        level=stage;
        reading.reset();
        spatial::SpaceGraph graph(parts);
        auto path=graph.path(Chamber::inside,Chamber::outside);
        if(!path || !std::isfinite(stage))return;
        reading=Reading{*parts[0].capacity(),*parts[1].capacity(),*graph.aperture(0,1),
                        *graph.aperture(0,1,stage),*parts[0].capacity(stage),*path};
    }
};
} // namespace formations
