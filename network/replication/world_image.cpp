#include "world_image.hpp"
#include <bit>
#include <set>
#include <type_traits>

namespace clearing {
namespace {
using records::valid;
constexpr unsigned magic=0x31495057; // WPI1

bool recipe(const Terrain &t) {
    const auto &g=t.world();
    return g.riverlands() && g.seed()==Geology::defaultSeed && g.extent()==Terrain::side &&
           g.depth()==384 && t.uplands && t.uplands->profile()==Uplands::Recipe::wild &&
           t.formation() && t.hasBasin();
}
void append(records::Writer &w,const save::Bytes &bytes) {
    valid(w.data.size()+4+bytes.size()<=WorldImage::limit);
    w.put(unsigned(bytes.size()));
    w.data.insert(w.data.end(),bytes.begin(),bytes.end());
}
// Restrict untrusted input to known sites before the owner discovers
// beds or probes any supplied inlet. Restore verifies the full record.
void checkSite(records::View bytes) {
    records::Reader r{bytes};
    auto tag=r.get();
    valid(tag==0x31525457 || tag==0x32525457 || tag==0x33525457);
    const auto &s=tag==0x31525457?Terrain::river:tag==0x32525457?Terrain::lakes:reach::site;
    r.take(20);
    valid(r.get()==unsigned(s.x) && r.get()==unsigned(s.z) && r.get()==s.width &&
          r.get()==s.depth && r.get()==unsigned(s.seedX) && r.get()==unsigned(s.seedZ));
    if(s.receiver)valid(r.get()==unsigned(s.receiver->x) && r.get()==unsigned(s.receiver->z) &&
                        r.get()==unsigned(s.receiver->splitZ));
    if(s.reach)valid(r.get()==unsigned(s.reach->x) && r.get()==unsigned(s.reach->z) &&
                     r.get()==unsigned(s.reach->momentum));
}
}

save::Bytes WorldImage::encodeWater(const TerrainWater &w) const {
    return w.checkpoint(site->ground);
}
std::shared_ptr<const TerrainWater> WorldImage::decodeWater(records::View bytes) const {
    checkSite(bytes);
    return std::make_shared<const TerrainWater>(TerrainWater::restore(bytes,site->ground));
}

bool WorldImage::supports(const Terrain &t) {
    // Historical imports must not quietly discard other physical edits.
    if(!recipe(t) || !t.layers->cuts().empty() || !t.district || !t.district->wedges() ||
       t.district->open() || !t.district->scars().empty() || !t.district->regions[0].cuts().empty() ||
       !t.district->regions[1].cuts().empty() || t.chamberLiquid || t.limestone || t.air ||
       t.gallery || t.lantern || (t.water && !t.water->ready()))return false;
    const auto &u=*t.uplands;
    if(!u.connected() || !u.crown || !u.hollow || u.count())return false;
    for(int i=0;i<Uplands::Basin::regions;++i)if(u.hollow->suspended(i))return false;
    for(int i=0;i<Uplands::Crown::regions;++i)if(!u.crown->available(i))return false;
    const auto &lakes=u.water();
    const auto &l=lakes.state();
    const auto &f=u.fork()->state();
    // The three eastern lakes start partly filled. They may advance idle
    // clocks but P1 does not publish changes to these managed reserves.
    return !l.cuts && l.pools[0].kg==lakes.capacity(0,lakes.sill()-.2)*Uplands::Water::density &&
           l.pools[1].kg==lakes.capacity(1,lakes.sill()-1.25)*Uplands::Water::density &&
           l.pools[2].kg==lakes.capacity(2,lakes.bottom(2)+1.25)*Uplands::Water::density &&
           !f.closed && !f.branch && !f.feed && f.supply.kg==Uplands::Fork::supplyKg &&
           !u.fork()->delta()->cut() && !u.hollow->feeding && u.hollow->reserve()==Uplands::Basin::supply &&
           !u.crown->feeding && u.crown->reserve()==Uplands::Crown::supply &&
           !u.crown->placed() && !u.crown->excavated();
}

bool WorldImage::reuseStand(const Terrain &current,Terrain &replacement) {
    // Stand generation uses the immutable regional recipe and unedited
    // uplands. Never transfer cut records, live timber or a spatial cache.
    if(replacement.population || !current.population || !supports(current) || !supports(replacement))return false;
    const auto &a=current.ground,&b=replacement.ground;
    if(a.regionSeed()!=b.regionSeed() || a.organic()!=b.organic() || a.layout()!=b.layout())return false;
    replacement.population=current.population;
    return true;
}
WorldImage::Ptr WorldImage::capture(const Terrain &t,bool headers) {
    return capture(t,headers,nullptr);
}
WorldImage::Ptr WorldImage::capture(const Terrain &t,bool headers,const WorldImage *previous) {
    valid(supports(t));
    auto image=std::shared_ptr<WorldImage>(new WorldImage);
    // Only the publishing owner supplies a previous image, and only within
    // one lineage. Restore always starts with a fresh site even on a tie.
    if(previous && previous->site->ground.revision()==t.ground.revision()) {
        image->site=previous->site;
    } else {
        auto site=std::make_shared<Site>();
        site->ground=t.ground;
        site->cuts=t.cuts;
        image->site=std::move(site);
    }
    if(!headers)image->water=t.water;
    image->paused=t.paused;
    auto &h=image->timber;
    if(headers) {
        h.changes=t.timber.changes;
        h.detached=t.timber.detached;
        h.strokes=t.timber.strokes;
        h.logChanges=t.timber.logChanges;
        h.foliage.trees=t.timber.foliage.trees;
        h.foliage.windMode=t.timber.foliage.windMode;
        h.foliage.changes=t.timber.foliage.changes;
    } else h=t.timber;
    // Do not pin any of the authority's derived indexes in the mailbox.
    h.stems.reset();
    h.resting.reset();
    h.indexedRevision=h.bedRevision=~std::uint64_t(0);
    return image;
}

void WorldImage::apply(Terrain &t) const {
    install(t,true);
}
void WorldImage::install(Terrain &t,bool replaceSite) const {
    const auto &ground=site->ground;
    const auto &cuts=site->cuts;
    valid(recipe(t) && ground.regionSeed()==t.ground.regionSeed());
    // Stage every allocation before touching the destination. A skipped
    // frame or rewind can remove old cuts as well as introduce new ones.
    auto liquid=water;
    auto wood=timber;
    wood.stems=t.timber.stems;
    if(!replaceSite) {
        t.timber=std::move(wood);
        t.paused=paused;
        return;
    }
    auto land=ground;
    auto nextCuts=cuts;
    static_assert(std::is_nothrow_move_assignable_v<Geology> &&
                  std::is_nothrow_move_assignable_v<Harvest> &&
                  std::is_nothrow_move_assignable_v<decltype(liquid)>);
    if(cuts!=t.cuts) {
        for(auto [x,y,z]:t.cuts)if(!ground.parcel(x,y,z))t.invalidate({x,y,z});
        for(auto [x,y,z]:cuts)if(!t.ground.parcel(x,y,z))t.invalidate({x,y,z});
    }
    t.waterDirty|=bool(t.water) || bool(water);
    t.ground=std::move(land);
    t.cuts=std::move(nextCuts);
    t.water=std::move(liquid);
    t.timber=std::move(wood);
    t.paused=paused;
}

const save::Bytes &WorldImage::Site::bytes() const {
    // Direct embedded play never pays for a wire record.
    std::call_once(prepared,[this] {
        records::Writer w;
        append(w,ground.checkpoint());
        w.put(unsigned(cuts.size()));
        for(auto c:cuts)for(int x:c)w.put(std::bit_cast<unsigned>(x));
        encoded=std::move(w.data);
    });
    return encoded;
}
save::Bytes WorldImage::encode() const {
    const auto &ground=site->ground;
    records::Writer w;
    w.put(magic);
    w.put(ground.regionSeed());
    w.put(paused);
    w.wide(timber.logRevision());
    const auto &f=timber.foliage;
    w.wide(f.revision());
    const auto &block=site->bytes();
    w.data.insert(w.data.end(),block.begin(),block.end());
    append(w,water?water->checkpoint(ground):save::Bytes{});
    // One position and either velocity or resting normal per cloud.
    size_t wood=timber.revision()?8+12*timber.entries().size()+52*timber.logs().size():4;
    size_t leaves=f.persistent()?20+8*f.sources().size()+56*f.clouds().size():4;
    valid(w.data.size()+wood+leaves+4<=limit);
    w.data.reserve(w.data.size()+wood+leaves+4);
    if(timber.revision())timber.write(w,ground.regionSeed());else w.put(0);
    if(f.persistent())f.write(w);else w.put(0);
    // Save files reconstruct normals by sampling the restored world. A
    // transport decoder has no live support cache for this generation.
    for(auto &c:f.clouds())if(c.resting)w.vec(c.normal);
    records::seal(w,save::Budget::largeField);
    valid(w.data.size()<=limit);
    return std::move(w.data);
}

WorldBasis::WorldBasis(Terrain &t)
    :seed(t.world().regionSeed()),stand(t.stand()),layers([&]{
        valid(recipe(t) && stand);
        return *t.formation();
    }()) {}

WorldImage::Ptr WorldImage::decode(records::View bytes,const WorldBasis &basis,bool headers,const WorldImage *previous) {
    valid(bytes.size()<=limit);
    auto r=records::openChecked(bytes,save::Budget::largeField);
    unsigned seed=basis.seed;
    valid(r.get()==magic && r.get()==seed);
    auto paused=r.get();
    valid(paused<=1);
    auto logs=r.wide(),leaves=r.wide();
    auto image=std::shared_ptr<WorldImage>(new WorldImage);
    image->paused=paused;
    if(previous && previous->site->ground.regionSeed()==seed &&
       std::ranges::equal(r.rest.first(std::min(r.rest.size(),previous->site->bytes().size())),previous->site->bytes())) {
        image->site=previous->site;
        r.take(image->site->bytes().size());
    } else {
        auto site=std::make_shared<Site>();
        auto &g=site->ground;
        g=Geology::restore(r.take(r.get()));
        auto n=r.get();
        valid(g.riverlands() && g.regionSeed()==seed && g.seed()==Geology::defaultSeed &&
              g.extent()==Terrain::side && g.depth()==384 && g.count()==n && r.rest.size()>=12ull*n);
        std::set<Terrain::Cell> unique;
        site->cuts.resize(n);
        for(auto &cell:site->cuts) {
            for(auto &x:cell)x=std::bit_cast<int>(r.get());
            auto [x,y,z]=cell;
            Vec p{x+.5,y+.5,z+.5};
            valid(g.parcel(x,y,z) && unique.insert(cell).second && !Uplands::contains(p) &&
                  formations::BasinSite::side(p)<0 && (y< -12 || !basis.layers.column(p.x,p.z)));
        }
        image->site=std::move(site);
    }
    const auto &g=image->site->ground;
    auto wet=r.take(r.get());
    if(!wet.empty()) {
        valid(!headers);
        checkSite(wet);
        image->water=TerrainWater::restore(wet,g);
    }
    auto wood=r.take(r.get());
    auto litter=r.take(r.get());
    auto &h=image->timber;
    auto &f=h.foliage;
    if(!wood.empty() || !litter.empty()) {
        const auto &stand=basis.stand;
        if(!wood.empty())h=Harvest::read(wood,seed,*stand);
        if(!litter.empty()) {
            f=LeafFall::unpack(litter,seed,*stand,h,headers);
            for(auto &[key,log]:h.detached)log.leaves-=f.missing(key,log.pieces);
            for(auto &c:f.debris)if(c.resting) {
                c.normal=r.vec();
                valid(c.normal.y>0 && std::abs(length(c.normal)-1)<1.e-9);
            }
        }
    }
    valid(r.rest.empty());
    h.logChanges=logs;
    f.changes=leaves;
    return image;
}
}
