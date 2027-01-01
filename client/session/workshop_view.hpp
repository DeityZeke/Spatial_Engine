#pragma once
#include "preview.hpp"
#include "river_workshop.hpp"
#include "river_mill.hpp"
#include "size_comparison.hpp"

namespace clearing::shared {
// Derive the same local boxes as the authority. Only changes to the shape,
// material or placement should rebuild the engine's bounds hierarchy.
class WorkshopScene {
    struct Shape {
        std::array<Rock,2> blocks;
        bool bridge,received,door,flue,window,billet,burning,valve,cup,queued;
        unsigned made,bench,hand,fire;
        bool operator==(const Shape &) const=default;
    };
    std::optional<Shape> shape;
    std::optional<RiverMill::Definition> mechanism;
    preview::TerrainInstallation site;
    size_t fixed{};
    std::array<double,4> levels{};

    void append(Box b,unsigned end,unsigned colour) {
        site.nodes.push_back({{float(b.lo.x),float(b.lo.y),float(b.lo.z)},end,
                              {float(b.hi.x),float(b.hi.y),float(b.hi.z)},colour});
    }

    void group(std::span<const RiverHearth::Part> parts) {
        std::vector<Box> boxes;
        boxes.reserve(parts.size());
        for(auto &p:parts)boxes.push_back(p.bounds);
        spatial::bounds_detail::BoundsIndex index(boxes);
        auto &nodes=site.nodes;
        size_t count=parts.size()+index.nodes.size();
        auto base=nodes.size();
        if(!count || base+count+40>site.capacity)throw std::length_error("Installation render capacity");
        nodes.reserve(base+count+40);
        // Insert the primitive boxes at each leaf. BoundsIndex records
        // slots in visit order, so begin at the next subtree gives the
        // number of inserted primitives skipped by this escape link.
        for(auto &group:index.nodes) {
            size_t skipped=group.end==index.nodes.size()?parts.size():index.nodes[group.end].begin;
            append(group.bounds,unsigned(base+group.end+skipped),0);
            for(size_t j=group.begin;j<group.begin+group.count;++j) {
                auto &p=parts[index.slots[j]];
                append(p.bounds,unsigned(nodes.size()+1),p.color);
            }
        }
        fixed=nodes.size();
    }
    void rebuild(std::span<const RiverHearth::Part> parts) {
        site.nodes.clear();
        group(parts);
    }
    void prepareMill(const RiverMill::Definition &d) {
        if(mechanism==d)return;
        auto parts=RiverMill::geometry(d);
        site.nodes.clear();
        for(unsigned body=0;body<4;++body) {
            std::vector<RiverHearth::Part> groupParts;
            for(auto &p:parts)if(p.motion==body)groupParts.push_back({p.bounds,p.color,0});
            group(groupParts);
        }
        mechanism=d;
    }
public:
    bool obstructed(const RiverMill::View &v,Vec eye) {
        auto &d=v.definition;
        prepareMill(d);
        auto p=eye-d.origin;
        double c=std::cos(d.yaw),s=std::sin(d.yaw);
        p={p.x*c-p.z*s,p.y,p.x*s+p.z*c};
        auto pivot=RiverMill::rotor(d);
        size_t next=0;
        for(unsigned body=0;body<4;++body) {
            auto q=p;
            if(body==1 || body==2) {
                auto a=body==1?v.angle:v.shaftAngle;
                auto r=p-pivot;
                q=pivot+Vec{r.x*std::cos(a)+r.y*std::sin(a),r.y*std::cos(a)-r.x*std::sin(a),r.z};
            }
            if(body==3)q.y-=v.gateLift;
            auto i=next;
            next=site.nodes[i].end;
            while(i<next) {
                auto &n=site.nodes[i];
                if(q.x<n.low[0] || q.x>n.high[0] || q.y<n.low[1] || q.y>n.high[1] ||
                   q.z<n.low[2] || q.z>n.high[2]) {i=n.end;continue;}
                if(n.colour)return true;
                ++i;
            }
        }
        return false;
    }
    const preview::TerrainInstallation *project(const RiverMill::View &v) {
        auto &d=v.definition;
        prepareMill(d);
        site.nodes.resize(fixed);
        auto water=[&](Vec a,Vec b,unsigned colour=0x053ba7c2) {
            append({a,b},unsigned(site.nodes.size()+1),colour);
        };
        double half=std::sqrt(d.area)*.5,lip=2.8-half;
        for(int sign:{-1,1}) {
            double x=sign*2.8,h=.2+(sign<0?v.upstreamKg:v.downstreamKg)/(d.area*1000.);
            if(h>.2) {
                water({x-half,.2,-half},{x+half,h,half});
                water({x-.119,.2,half+.083},{x+.119,h,half+.109},0x057edee8);
            }
            // The upstream race has a finite delay line. Its occupancy
            // comes from the host. The return path reports current flow.
            double start=sign<0?-lip+.055:.27,end=sign<0?-.27:lip-.055;
            for(unsigned i=0;i<16;++i) {
                if(sign<0?!(v.raceMask&(1u<<i)):v.arrivalKg<=0)continue;
                double a=std::lerp(start,end,i/16.),b=std::lerp(start,end,(i+1)/16.);
                double h=.2+(RiverMill::rotor(d).y-d.radius-.24)*(sign<0?i:15-i)/15.;
                water({a,h-.04,-.165},{b,h+.07,.165},0x0571d1e5);
            }
        }
        auto &p=d.origin;
        site.header={{float(p.x),float(p.y),float(p.z)},float((v.ticks%216000)*World::step),
            0,0,float(v.flowKg),0,0,float(RiverMill::rotor(d).y),0,0,
            {float(std::cos(d.yaw)),float(std::sin(d.yaw))},
            {float(std::cos(v.angle)),float(std::sin(v.angle))},
            {float(std::cos(v.shaftAngle)),float(std::sin(v.shaftAngle))},
            float(v.gateLift),float(v.clutch)};
        return &site;
    }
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
        Shape key{v.blocks,v.bridge,r.received,r.door,r.flue,r.window,r.billet,r.burning,r.valve,r.cup,v.queued,r.made,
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
