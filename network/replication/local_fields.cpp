#include "world_image.hpp"
#include <bitset>

namespace clearing {
using records::valid;

LocalFields::Tile LocalFields::tile(Vec p) {
    return {int(std::floor(p.x/64)),int(std::floor(p.z/64))};
}
bool LocalFields::visible(Tile key,Vec eye) {
    auto home=tile(eye);
    return std::abs(home.first-key.first)<=1 && std::abs(home.second-key.second)<=1;
}
bool LocalFields::observes(const TerrainWater &water,Vec eye) {
    // The entire connected participant fits inside this halo, including
    // its 30 m drawing radius. Use the same selector before capture.
    auto s=water.site();
    return visible(tile({s.x+.5*s.width,0,s.z+.5*s.depth}),eye);
}
LocalFields LocalFields::select(const Walker &w) const {
    LocalFields view;
    view.litres=litres;
    view.clock=clock;
    if(water && observes(*water,w.eye))view.water=water;
    // Loose groups travel independently of their tree. A one-tile halo
    // covers the renderer's 42 m range even at negative tile boundaries.
    auto [x,z]=tile(w.eye);
    for(int i=x-1;i<=x+1;++i)for(int j=z-1;j<=z+1;++j)
        if(auto it=pages.find({i,j});it!=pages.end())view.pages.insert(*it);
    return view;
}

void WorldImage::refresh(LocalFields &out,const Terrain &t,bool liquid,bool leaves,bool detail,
                         Settled *base) {
    if(liquid) {
        out.water=t.water && detail?std::make_shared<const TerrainWater>(*t.water):nullptr;
        out.litres=t.water?t.water->capacityKg()-t.water->balance().supply:0.;
    }
    if(!leaves)return;
    const auto &f=t.timber.foliage;
    out.clock=f.clock;
    if(base && (base->ground!=f.groundStamp || base->east!=f.eastStamp ||
                base->prefix>f.clouds().size()))*base={};
    // Moving groups are always in the suffix, even after skipped frames.
    // Preserve source order and drop any vacated page or old moving tail.
    std::map<LocalFields::Tile,std::vector<LeafCloud>> groups;
    for(auto &c:f.clouds().subspan(base?base->prefix:0))
        groups[LocalFields::tile(c.p)].push_back(c);
    decltype(out.pages) pages;
    if(base)for(auto [key,count]:base->counts) {
        auto &old=out.pages.at(key);
        valid(old && count<=old->size());
        if(old->size()==count && !groups.contains(key)) {
            pages.emplace(key,old);
            continue;
        }
        auto &tail=groups[key];
        tail.insert(tail.begin(),old->begin(),old->begin()+count);
    }
    for(auto &[key,v]:groups) {
        auto it=out.pages.find(key);
        if(it!=out.pages.end() && *it->second==v)pages.emplace(key,it->second);
        else pages.emplace(key,std::make_shared<const std::vector<LeafCloud>>(std::move(v)));
    }
    out.pages=std::move(pages);
    // Seal only a fully settled interval. An edit can wake any group,
    // so support changes deliberately take the full regrouping path.
    if(base && !f.flying() && base->prefix!=f.clouds().size()) {
        base->ground=f.groundStamp;
        base->east=f.eastStamp;
        base->prefix=f.clouds().size();
        base->counts.clear();
        for(auto &[key,page]:out.pages)base->counts.emplace(key,page->size());
    }
}

void WorldImage::apply(Terrain &t,const LocalFields &view,const LocalFields *previous,const WorldImage *installed) const {
    // Stage local allocations before the structural install. A visit alone
    // can replace every page even while the world revision stays fixed.
    bool wet=!previous || view.water!=previous->water;
    bool foliage=!previous || view.pages!=previous->pages;
    std::optional<TerrainWater> waterCopy;
    if(wet && view.water)waterCopy=*view.water;
    LeafFall loose;
    if(foliage) {
        for(auto &[key,page]:view.pages)for(auto &c:*page) {
            if(c.resting)loose.settled+=c.count;
            else loose.active.push_back(unsigned(loose.debris.size()));
            loose.total+=c.count;
            loose.debris.push_back(c);
        }
    }
    if(!previous)install(t,!installed || !sharesTerrain(*installed));
    if(wet) {
        t.waterDirty|=bool(t.water) || bool(waterCopy);
        t.water=std::move(waterCopy);
    }
    auto &f=t.timber.foliage;
    f.clock=view.clock;
    if(foliage) {
        f.debris=std::move(loose.debris);
        f.active=std::move(loose.active);
        f.settled=loose.settled;
        f.total=loose.total;
        ++f.changes;
    }
}

save::Bytes WorldImage::encodeClouds(const LocalFields::Page &page) {
    records::Writer w;
    w.data.reserve(page->size()*56);
    for(auto &c:*page) {
        w.put(unsigned(c.tree));
        w.put(c.group+(c.resting?128:0));
        w.vec(c.p);
        w.vec(c.resting?c.normal:c.velocity);
    }
    return std::move(w.data);
}
LocalFields::Page WorldImage::decodeClouds(records::View bytes,LocalFields::Tile key) const {
    valid(!bytes.empty() && bytes.size()%56==0 && bytes.size()/56<=64000);
    auto page=std::make_shared<std::vector<LeafCloud>>();
    page->reserve(bytes.size()/56);
    records::Reader r{bytes};
    while(!r.rest.empty()) {
        auto id=(std::uint64_t(site->ground.regionSeed())<<32)|r.get();
        auto code=r.get();
        valid(code<256);
        auto c=timber.foliage.projected(timber,id,code&127);
        c.p=r.vec();
        valid(std::abs(c.p.x)<=2112 && std::abs(c.p.z)<=2112 && c.p.y>=-512 && c.p.y<=768 &&
              LocalFields::tile(c.p)==key);
        c.resting=code>=128;
        if(c.resting) {
            c.normal=r.vec();
            valid(c.normal.y>0 && std::abs(length(c.normal)-1)<1.e-9);
        } else {
            c.velocity=r.vec();
            valid(length(c.velocity)<8);
        }
        page->push_back(c);
    }
    return page;
}
void WorldImage::checkClouds(const LocalFields &view) const {
    // A page crossing must retire the old owner in the same publication.
    std::map<LeafFall::Id,std::bitset<128>> seen;
    size_t total=0;
    for(auto &[key,page]:view.pages) {
        total+=page->size();
        valid(total<=64000);
        for(auto &c:*page) {
            auto &groups=seen[c.tree];
            valid(!groups.test(c.group));
            groups.set(c.group);
        }
    }
}
} // namespace clearing
