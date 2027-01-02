#pragma once
#include "preview.hpp"
#include "river_workshop.hpp"
#include "river_mill.hpp"
#include "size_comparison.hpp"
#include "authored_scene.hpp"
#include "material_scene.hpp"
#include "sculpted.hpp"
#include <iostream>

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
    std::vector<Box> plinths;
    struct Prepared {
        unsigned id,offset;
        MaterialScene::Geometry geometry;
        std::shared_ptr<const std::vector<unsigned>> words;
    };
    std::vector<Prepared> visible;
    unsigned geometryStart{},geometryLimit{},objectTable{};
    // One shared image per definition. Studio floor drafts use up to 16 poses.
    static constexpr unsigned stride=7+3*MaterialScene::maxCuts;
    using Packet=std::array<unsigned,1+stride*16+6>;
    Packet previous{};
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
        if(!count || base+count+40>site.perSite)throw std::length_error("Installation render capacity");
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
        site.header.millCount=1;
        site.header.mills[0]={{float(p.x),float(p.y),float(p.z)},float((v.ticks%216000)*World::step),
            {float(std::cos(d.yaw)),float(std::sin(d.yaw))},
            {float(std::cos(v.angle)),float(std::sin(v.angle))},
            {float(std::cos(v.shaftAngle)),float(std::sin(v.shaftAngle))},
            float(v.gateLift),float(v.clutch),float(RiverMill::rotor(d).y),0,unsigned(site.nodes.size()),0};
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
    // The last word of the fixed GPU allocation points to this immutable
    // table. Multiple instances reference one native inspection image.
    static unsigned look(const authored::Object &o){return !o.variation?1:o.field?o.field:2;}
    std::vector<uint32_t> objects(unsigned base,bool studio) {
        const auto &scene=AuthoredScene::installed();
        std::vector<uint32_t> result(1+scene.instances.size()*6);
        result[0]=unsigned(scene.instances.size());
        std::vector<unsigned> offsets;
        for(auto &d:scene.definitions) {
            auto image=d.object.display();
            result.insert(result.end(),d.object.paintFields.begin(),d.object.paintFields.end());
            offsets.push_back(base+unsigned(result.size()));
            result.insert(result.end(),image.words.begin(),image.words.end());
        }
        unsigned k=1;
        for(auto &i:scene.instances) {
            result[k++]=offsets.at(i.definition);
            for(int j=0;j<3;++j)result[k++]=std::bit_cast<unsigned>(float(i.origin[j]));
            result[k++]=i.yaw;
            result[k++]=look(scene.definitions.at(i.definition).object);
        }
        // A fixed terrain allocation needs a bounded working area. Reserve
        // at most the largest simultaneously selectable set, without
        // preparing any catalogue images. 64K words covers each directory,
        // native templates, palette and paint fields.
        visible.clear();
        geometryStart=base+unsigned(result.size());
        std::array<unsigned,16> largest{};
        unsigned limit=studio?16:MaterialScene::capacity;
        for(auto &d:MaterialScene::library().definitions){
            auto smallest=std::min_element(largest.begin(),largest.begin()+limit);
            *smallest=std::max(*smallest,d.chunks);
        }
        unsigned chunks=0;
        for(auto size:largest)chunks+=size;
        result.resize(result.size()+4096*std::min(MaterialScene::workingChunks,chunks)+65536*limit);
        geometryLimit=base+unsigned(result.size());
        if(studio)result.resize(result.size()+botany::capacity+botany::treeCapacity);
        // Filled by the initial Vulkan upload, shared by all assets.
        result.resize(result.size()+std::tuple_size_v<appearance::Fields>);
        objectTable=base+unsigned(result.size());
        previous={};
        result.insert(result.end(),previous.size(),0);
        result.push_back(objectTable);
        result.push_back(base);
        return result;
    }
    unsigned fieldStart() const {return objectTable-unsigned(std::tuple_size_v<appearance::Fields>);}
    void upload(preview::Vulkan &renderer,const std::optional<MaterialScene::View> &view,
                unsigned detail,bool dusk,Vec wick={},float flameTime=0,const std::vector<float> *scales=nullptr) {
        // Camera movement, edits and repeated poses share immutable images.
        // Repack only on a change of the distinct definition set.
        auto wanted=[&](unsigned id){
            return view && std::ranges::any_of(view->items,[&](auto &i){return i.pose.definition==id;});
        };
        auto locate=[](const auto &list,unsigned id){
            return std::ranges::find(list,id,&Prepared::id);
        };
        bool change=std::ranges::any_of(visible,[&](auto &d){return !wanted(d.id);});
        if(view)for(auto &item:view->items)
            change|=locate(visible,item.pose.definition)==visible.cend();
        std::vector<Prepared> pending;
        std::vector<preview::Vulkan::Write> writes;
        if(change && view){
            MaterialScene::checkWorkingSet(*view);
            unsigned cursor=geometryStart;
            for(auto &item:view->items){
                unsigned id=item.pose.definition;
                if(locate(pending,id)!=pending.cend())continue;
                auto prior=locate(visible,id);
                if(prior!=visible.cend())pending.push_back(*prior);
                else{
                    auto obj=MaterialScene::acquire(id);
                    auto image=obj->display();
                    for(unsigned slot=1;slot<obj->palette.size();++slot){
                        auto &colour=image.words.at(image.words.at(7)+slot);
                        colour=(colour&0xffffffu)|(unsigned(MaterialScene::binding(id,slot))<<24);
                    }
                    pending.push_back({id,0,obj,std::make_shared<const std::vector<unsigned>>(std::move(image.words))});
                }
                auto &entry=pending.back();
                auto &fields=entry.geometry->paintFields;
                if(fields.size()+entry.words->size()>geometryLimit-cursor)
                    throw std::length_error("Workshop image budget");
                entry.offset=cursor+unsigned(fields.size());
                if(prior==visible.cend() || prior->offset!=entry.offset){
                    writes.push_back({cursor,fields});
                    writes.push_back({entry.offset,*entry.words});
                }
                cursor=entry.offset+unsigned(entry.words->size());
            }
        }
        const auto &images=change?pending:visible;
        Packet next{};
        if(view) {
            next[0]=unsigned(view->items.size());
            unsigned start=1;
            for(auto &item:view->items) {
                auto &p=item.pose;
                unsigned k=start;
                auto &image=*locate(images,p.definition);
                next.at(k++)=image.offset;
                for(int j=0;j<3;++j)next.at(k++)=std::bit_cast<unsigned>(float(p.origin[j]));
                // Studio only. Four yaw values fit in the low mantissa bits.
                auto scale=scales?std::bit_cast<unsigned>(scales->at((start-1)/stride))&~3u:0u;
                next.at(k++)=p.yaw|scale;
                next.at(k++)=look(*image.geometry);
                next.at(k++)=unsigned(item.cuts.size());
                for(auto &cut:item.cuts)for(int v:cut)next.at(k++)=unsigned(v);
                start+=stride;
            }
        }
        unsigned meta=unsigned(next.size())-6;
        next[meta++]=detail;next[meta++]=dusk;
        for(int j=0;j<3;++j)next[meta++]=std::bit_cast<unsigned>(float(wick[j]));
        next[meta]=std::bit_cast<unsigned>(flameTime);
        if(change || previous!=next) {
            // A flickering wick changes only the presentation tail.
            constexpr unsigned tail=std::tuple_size_v<Packet>-6;
            unsigned skip=std::equal(next.begin(),next.begin()+tail,previous.begin())?tail:0;
            preview::Vulkan::Write write{objectTable+skip,std::span(next).subspan(skip)};
            writes.push_back(write);
            renderer.uploadWords(writes);
            if(change){
                visible.swap(pending);
                pending.clear();
                size_t prepared=0;
                for(auto &p:visible)prepared+=p.words->size()+p.geometry->paintFields.size();
                std::cout<<"Workshop catalogue "<<MaterialScene::library().definitions.size()
                         <<" resident "<<MaterialScene::resident()<<" prepared "<<visible.size()
                         <<" bytes "<<prepared*4<<" poses "<<next[0]<<std::endl;
            }
            previous=next;
        }
    }
    static const preview::TerrainInstallation &comparison() {
        static const auto bench=[]{
            using S=SizeComparison;
            std::vector<RiverHearth::Part> parts;
            auto add=[&](Box b,unsigned rgb){parts.push_back({b,rgb,0});};
            add(S::platform,0x01263545);
            add(S::counter,0x02334c59);
            add(AuthoredScene::counter,0x02334c59);
            for(double x:{3.65,6.25})for(double z:{1.1,2.05})
                add({{x,S::floor,z},{x+.12,-.105,z+.12}},0x04775138);
            add({{3.5,-.05,.995},{6.5,-.03,1}},0x03ecb969);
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
    const preview::TerrainInstallation *project(const WorkshopView &v,const std::optional<MaterialScene::View> &objects={}) {
        if(!v.visible)return nullptr;
        auto &r=v.hearth;
        Shape key{v.blocks,v.bridge,r.received,r.door,r.flue,r.window,r.billet,r.burning,r.valve,r.cup,v.queued,r.made,
                  r.benchMask,r.handMask,r.fireMask};
        std::array next{r.flowKg,r.reservoirKg,r.cupKg,r.panKg};
        std::vector<Box> pads;
        if(objects)for(auto &item:objects->items)if(item.supported)pads.push_back(MaterialScene::support(item));
        if(shape!=key || levels!=next || pads!=plinths) {
            if(shape!=key || pads!=plinths) {
                auto parts=workshopParts(v);
                for(auto b:pads)parts.push_back({b,0x043c5156,8201});
                rebuild(parts);
                plinths=std::move(pads);
            }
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
                     float(r.burning),0,float(r.window),float(r.door)};
        return &site;
    }
};

// Preserve each local hierarchy across interest changes. Only the offsets
// and camera-independent body poses change in the combined upload.
class MillScenes {
    static_assert(RiverMill::capacity<=preview::TerrainInstallation::maxMills);
    std::map<unsigned,WorkshopScene> cache;
    preview::TerrainInstallation combined;
public:
    bool obstructed(const RiverMill::View &v,Vec p) {
        return cache[v.definition.id].obstructed(v,p);
    }
    const preview::TerrainInstallation *project(const RiverMill::View &nearest,
                                               std::span<const RiverMill::View> others) {
        std::erase_if(cache,[&](auto &kv) {
            return kv.first!=nearest.definition.id && std::ranges::none_of(others,
                [&](auto &v){return v.definition.id==kv.first;});
        });
        auto first=cache[nearest.definition.id].project(nearest);
        if(others.empty())return first;
        if(others.size()>=RiverMill::capacity)throw std::length_error("Mill projection capacity");
        combined=*first;
        for(auto &v:others) {
            auto local=cache[v.definition.id].project(v);
            auto base=unsigned(combined.nodes.size());
            auto pose=local->header.mills[0];
            pose.begin=base;
            pose.end+=base;
            combined.header.mills[combined.header.millCount++]=pose;
            for(auto n:local->nodes) {
                n.end+=base;
                combined.nodes.push_back(n);
            }
        }
        return &combined;
    }
};
} // namespace clearing::shared
