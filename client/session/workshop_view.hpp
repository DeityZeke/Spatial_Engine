#pragma once
#include "preview.hpp"
#include "river_workshop.hpp"

namespace clearing::shared {
// Derive the same local boxes as the authority. Only changes to the shape,
// material or placement should rebuild the engine's bounds hierarchy.
class WorkshopScene {
    struct Shape {
        std::array<Rock,2> blocks;
        bool bridge,received,door,flue,window,billet,burning,valve,cup;
        unsigned made,bench,hand,fire;
        bool operator==(const Shape &) const=default;
    };
    std::optional<Shape> shape;
    preview::TerrainInstallation site;
    size_t fixed{};
    std::array<double,4> levels{};

    void append(Box b,unsigned end,unsigned colour) {
        site.nodes.push_back({{float(b.lo.x),float(b.lo.y),float(b.lo.z)},end,
                              {float(b.hi.x),float(b.hi.y),float(b.hi.z)},colour});
    }

    void rebuild(std::span<const RiverHearth::Part> parts) {
        std::vector<Box> boxes;
        boxes.reserve(parts.size());
        for(auto &p:parts)boxes.push_back(p.bounds);
        spatial::bounds_detail::BoundsIndex index(boxes);
        auto &nodes=site.nodes;
        size_t count=parts.size()+index.nodes.size();
        if(!count || count+4>site.capacity)throw std::length_error("Workshop render capacity");
        nodes.clear();
        nodes.reserve(count+4);
        // Insert the primitive boxes at each leaf. BoundsIndex records
        // slots in visit order, so begin at the next subtree gives the
        // number of inserted primitives skipped by this escape link.
        for(auto &group:index.nodes) {
            size_t skipped=group.end==index.nodes.size()?parts.size():index.nodes[group.end].begin;
            append(group.bounds,unsigned(group.end+skipped),0);
            for(size_t j=group.begin;j<group.begin+group.count;++j) {
                auto &p=parts[index.slots[j]];
                append(p.bounds,unsigned(nodes.size()+1),p.color);
            }
        }
        fixed=nodes.size();
    }
public:
    const preview::TerrainInstallation *project(const WorkshopView &v) {
        if(!v.visible)return nullptr;
        auto &r=v.hearth;
        Shape key{v.blocks,v.bridge,r.received,r.door,r.flue,r.window,r.billet,r.burning,r.valve,r.cup,r.made,
                  r.benchMask,r.handMask,r.fireMask};
        std::array next{r.flowKg,r.reservoirKg,r.cupKg,r.panKg};
        if(shape!=key || levels!=next) {
            if(shape!=key)rebuild(workshopParts(v));
            // At most four changing liquid surfaces follow the static
            // bounds tree. They never become obstacles or solid support.
            site.nodes.resize(fixed);
            for(auto &part:RiverHearth::waterGeometry(r))
                append(part.bounds,unsigned(site.nodes.size()+1),part.color);
            levels=next;
            shape=key;
        }
        auto &p=v.origin;
        bool moving=r.watts>0. || (r.valve && r.flowKg>0.);
        site.header={{float(p.x),float(p.y),float(p.z)},moving?float((r.ticks%216000)*World::step):0.f,
                     float(r.watts),float(r.plateC),float(r.flowKg),float(r.shaftFlow),
                     float(r.burning),0.f,float(r.window),float(r.door)};
        return &site;
    }
};
} // namespace clearing::shared
