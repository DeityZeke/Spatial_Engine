#pragma once
#include "preview.hpp"
#include "river_workshop.hpp"
#include "size_comparison.hpp"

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
    bool obstructed(const WorkshopView &v,Vec eye) {
        if(!v.visible)return false;
        auto p=eye-v.origin;
        auto &nodes=project(v)->nodes;
        for(size_t i=0;i<fixed;) {
            auto &n=nodes[i];
            if(p.x<n.low[0] || p.x>n.high[0] || p.y<n.low[1] || p.y>n.high[1] ||
               p.z<n.low[2] || p.z>n.high[2]) {i=n.end;continue;}
            if(n.colour && n.colour>>24!=6)return true;
            ++i;
        }
        return false;
    }
    static const preview::TerrainInstallation &comparison() {
        static const auto bench=[]{
            using S=SizeComparison;
            std::vector<RiverHearth::Part> parts;
            auto add=[&](Box b,unsigned rgb){parts.push_back({b,rgb,0});};
            add(S::platform,0x01263545);
            add(S::counter,0x02334c59);
            // Brass lip, recessed apron, hardwood stretchers and trestles.
            for(double z:{-.252,1.24})add({{-2.85,-.035,z},{2.85,-.019,z+.014}},0x03ecb969);
            add({{-2.80,-.21,-.20},{2.80,-.105,1.2}},0x04775138);
            for(double x:{-2.56,-.04,2.48}) {
                add({{x-.04,-.9,-.17},{x+.14,-.84,1.17}},0x04452c29);
                for(double z:{-.13,1.}) {
                    add({{x,-.84,z},{x+.10,-.21,z+.10}},0x04ba7950);
                    add({{x-.01,-.80,z-.01},{x+.11,-.74,z+.11}},0x03cb9958);
                }
            }
            add({{-2.58,-.71,.43},{2.63,-.59,.57}},0x04986541);
            for(int i:{-1,1}) {
                double p=i*7.87;
                add({{-8,S::floor,p-.03},{8,S::floor+.01,p+.03}},0x037ad4ca);
                add({{p-.03,S::floor,-8},{p+.03,S::floor+.01,8}},0x037ad4ca);
            }
            for(auto &b:S::blocks)add(b.box(),0x12000000|b.rgb);
            WorkshopScene projected;
            projected.rebuild(parts);
            return std::move(projected.site);
        }();
        return bench;
    }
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
