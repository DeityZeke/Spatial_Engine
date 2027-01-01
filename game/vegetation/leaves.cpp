#include "terrain.hpp"
#include <bitset>

namespace clearing {
using records::valid;
namespace {
forest::Species kindOf(LeafFall::Id id) {return forest::Species((id>>24)&7);}
unsigned mix(unsigned h) {
    h^=h>>16;h*=0x7feb352du;
    h^=h>>15;h*=0x846ca68bu;
    return h^(h>>16);
}
LeafCloud cloud(LeafFall::Id id,unsigned group) {
    auto kind=kindOf(id);
    unsigned random=mix(unsigned(id)^mix(unsigned(id>>32))^mix(group+1));
    return {{},{},LeafFall::layout(kind)[group].count,unsigned(kind),random,false,{0,1,0},id,group};
}
unsigned waveOf(unsigned group) {return (group>>3)&3u;}
constexpr double reach=8;

// Enclose the existing local radial and height tests, including reach.
// These boxes apply only to the current poses during this foliage step.
spatial::Domains shelterBounds(const Harvest &harvest) {
    Scene scene;
    scene.items.reserve(harvest.logs().size());
    for(auto &[id,log]:harvest.logs()) {
        double radius=reach+80*log.scale;
        double top=forest::library().report[kindOf(id)].top*log.scale+reach;
        auto box=log.pose.bounds({{-radius,-reach,-radius},{radius,top,radius}});
        scene.items.push_back({unsigned(id),box,0});
    }
    Domain world{1,0,{},std::make_shared<const Obstacles>(scene)};
    return Domains(1,std::span(&world,1));
}
}
unsigned LeafFall::wave(unsigned x,unsigned y,unsigned z) {
    // Same patch address as the sculpted spray in forest.glsl.
    unsigned h=(x>>2)*73856093u^(y>>2)*19349663u^(z>>2)*83492791u;
    return ((h^(h>>11))>>3)&3u;
}
unsigned LeafFall::missing(Id key,unsigned pieces) const {
    unsigned waves=stage(key);
    if(!waves || !pieces)return 0;
    auto &sprays=layout(kindOf(key));
    unsigned sum=0;
    for(unsigned i=(4-pieces)*32;i<sprays.size();++i)
        if(waveOf(i)<waves)sum+=sprays[i].count;
    return sum;
}
bool Harvest::shed(Terrain &t,unsigned index) {
    if(!t.world().riverlands())return false;
    auto stand=t.stand();
    if(!stand || index>=stand->trees.size())return false;
    auto &tree=stand->trees[index];
    auto key=id(t.world().regionSeed(),tree);
    if(!key || cut(key).stage==stump || foliage.stage(key)>=LeafFall::limit(tree.species))return false;
    Vec foot=tree.p;
    if(t.eastern(foot))foot.y=t.supportHeight(foot.x,foot.z);
    foliage.release(key,index,0,Rigid::rotation({0,1,0},tree.angle,foot),tree.scale,true);
    return true;
}
void LeafFall::release(Id id,unsigned index,unsigned part,const Rigid &pose,double scale,bool shedding) {
    auto &sprays=layout(kindOf(id));
    unsigned waves=stage(id);
    auto take=[&](unsigned i) {
        if(!sprays[i].count)return false;
        return shedding?waveOf(i)==waves:i/32==part && waveOf(i)>=waves;
    };
    unsigned count=0;
    for(unsigned i=0;i<sprays.size();++i)count+=take(i);
    if(!count && !shedding)return;
    auto grow=[count](auto &v) {
        if(v.size()+count>v.capacity())v.reserve(std::max(v.size()+count,v.capacity()*2));
    };
    grow(debris);
    grow(active);
    auto &source=trees.try_emplace(id,Source{index,part,0}).first->second;
    if(shedding)++source.waves;
    for(unsigned i=0;i<sprays.size();++i)if(take(i)) {
        auto c=cloud(id,i);
        c.p=pose.point(sprays[i].sum*(scale/c.count));
        active.push_back(unsigned(debris.size()));
        debris.push_back(c);
        total+=c.count;
    }
    ++changes;
}

Vec LeafFall::breeze(const Terrain &t,const forest::Stand &stand,Vec p) const {
    return windAt(t,stand,p,nullptr);
}
Vec LeafFall::windAt(const Terrain &t,const forest::Stand &stand,Vec p,const Domains *shelter) const {
    auto air=wind();
    double speed=length(air);
    if(!speed)return {};
    auto d=air*(-1/speed);
    double through=1;
    Scene local;
    auto attenuate=[&](Id id,const Rigid &pose,double scale,unsigned pieces) {
        auto kind=kindOf(id);
        Vec q=pose.localPoint(p),dir=pose.localDirection(d);
        auto &report=forest::library().report[kind];
        if(q.y < -reach || q.y>report.top*scale+reach ||
           std::hypot(q.x,q.z)>reach+80*scale)return;
        local.items.clear();
        for(unsigned n=pieces;n;--n)local.items.push_back({n,Harvest::grip(kind,scale,n),0});
        if(auto h=local.first(q,dir,reach).closestKnown)
            through*=.2+.8*h->metres/reach;
        unsigned lost=stage(id);
        if(lost==4)return;
        // A porous crown occupies only the remaining axial interval.
        double r=report.halfWidth*.78*scale;
        double top=(report.top-12)*scale;
        double base=std::max(top*.44,Harvest::grip(kind,scale,pieces).lo.y);
        if(base>=top)return;
        Box crown{{-r,base,-r},{r,top,r}};
        local.items.clear();
        local.items.push_back({1,crown,0});
        auto hit=local.first(q,dir,reach).closestKnown;
        double distance=crown.contains(q)?0.:hit?hit->metres:reach;
        through*=1.-.32*(1.-lost*.25)*(1.-distance/reach);
    };
    std::vector<unsigned> candidates;
    // Include roots outside the ray whose crowns can shade it.
    Vec pad{reach+16,reach+16,reach+16};
    t.timber.nearbyStems(stand,{p-pad,p+pad},candidates);
    for(auto index:candidates) {
        auto &tree=stand.trees[index];
        if(std::hypot(p.x-tree.p.x,p.z-tree.p.z)>reach+80*tree.scale)continue;
        auto key=Harvest::id(t.world().regionSeed(),tree);
        if(t.timber.cut(key).stage==Harvest::stump)continue;
        auto root=tree.p;
        if(t.eastern(root))root.y=t.supportHeight(root.x,root.z);
        attenuate(key,Rigid::rotation({0,1,0},tree.angle,root),tree.scale,3);
    }
    auto &logs=t.timber.logs();
    if(shelter) {
        // All log IDs share the seed prefix. Preserve map order so the
        // product of attenuation factors rounds exactly as in breeze().
        auto hits=shelter->candidates({p,p},logs.size()).value();
        std::ranges::sort(hits,{},[](const DomainItem &hit){return hit.local.id;});
        for(auto &hit:hits) {
            auto key=(Id(t.world().regionSeed())<<32)|hit.local.id;
            auto &log=logs.at(key);
            attenuate(key,log.pose,log.scale,log.pieces);
        }
    } else for(auto &[key,log]:logs)attenuate(key,log.pose,log.scale,log.pieces);
    return air*through;
}
void LeafFall::fit(const Terrain &t,LeafCloud &c) const {
    auto h=[&](double x,double z){return t.supportHeight(c.p.x+x,c.p.z+z);};
    Vec n{h(-.18,0)-h(.18,0),.36,h(0,-.18)-h(0,.18)};
    c.normal=n*(1/length(n));
}
void LeafFall::tick(Terrain &t) {
    auto ground=t.world().revision(),east=t.uplands->bedRevision();
    if(groundStamp!=ground || eastStamp!=east) {
        for(unsigned i=0;i<debris.size();++i) {
            auto &c=debris[i];
            if(!c.resting)continue;
            auto y=t.supportHeight(c.p.x,c.p.z);
            if(y<c.p.y-.001) {
                active.push_back(i);
                c.resting=false;
                settled-=c.count;
            } else {
                c.p.y=y;
                fit(t,c);
            }
            ++changes;
        }
        groundStamp=ground;eastStamp=east;
    }
    if(active.empty() || ++clock%3)return;
    constexpr double dt=3*World::step;
    auto stand=t.stand();
    std::optional<Domains> shelter;
    if(windMode!=2 && active.size()>=32 && t.timber.logs().size()>=32)
        shelter.emplace(shelterBounds(t.timber));
    // Stable compaction keeps integration order identical after reload.
    size_t next=0;
    for(auto i:active) {
        auto &c=debris[i];
        bool needle=limit(c.species)==2;
        double phase=seconds()*(3.+(c.seed&7)*.23)+double(c.seed%777);
        auto drift=windAt(t,*stand,c.p,shelter?&*shelter:nullptr);
        double flutter=needle?.18:.47;
        Vec terminal{drift.x+flutter*std::cos(phase),-(needle?2.2:1.26)+.28*std::sin(phase),
                     drift.z+flutter*std::sin(phase*.75)};
        c.velocity=c.velocity+(terminal-c.velocity)*(needle?.135:.21);
        c.p=c.p+c.velocity*dt;
        c.p.x=std::clamp(c.p.x,-1999.5,1999.5);
        c.p.z=std::clamp(c.p.z,-1999.5,1999.5);
        double surface=t.supportHeight(c.p.x,c.p.z);
        if(c.p.y>surface)active[next++]=i;
        else {
            c.p.y=surface;
            c.velocity={};
            c.resting=true;
            settled+=c.count;
            fit(t,c);
        }
    }
    active.resize(next);
    ++changes;
}

// Stable source plus spray address reconstructs count, species and variation.
// Historical releases without a position stay unlocated.
void LeafFall::write(records::Writer &out) const {
    out.put(unsigned(16+trees.size()*8+debris.size()*32+active.size()*24));
    out.wide(clock);
    out.put(windMode);
    out.put(unsigned(trees.size()));
    for(auto &[id,source]:trees) {
        out.put(unsigned(id));
        out.put(source.first*8+source.waves);
    }
    for(auto &c:debris) {
        out.put(unsigned(c.tree));
        out.put(c.group+(c.resting?128:0));
        out.vec(c.p);
        if(!c.resting)out.vec(c.velocity);
    }
}
LeafFall LeafFall::read(records::View bytes,unsigned seed,const forest::Stand &stand,const Harvest &h) {
    return unpack(bytes,seed,stand,h,false);
}
LeafCloud LeafFall::projected(const Harvest &h,Id key,unsigned group) const {
    auto it=trees.find(key);
    valid(it!=trees.end() && group<128 && group/32>=it->second.first);
    auto log=h.logs().find(key);
    auto retired=h.cut(key).stage!=Harvest::stump?0:log==h.logs().end()?4:4-log->second.pieces;
    valid(group/32<retired || waveOf(group)<it->second.waves);
    auto c=cloud(key,group);
    valid(c.count!=0);
    return c;
}
LeafFall LeafFall::unpack(records::View bytes,unsigned seed,const forest::Stand &stand,const Harvest &h,bool headers) {
    records::Reader r{bytes};
    LeafFall result;
    result.clock=r.wide();
    result.windMode=r.get();
    auto n=r.get();
    valid(result.clock<(1ull<<48) && result.windMode<3 && n<=stand.trees.size() && (n || result.windMode));
    std::map<Id,std::bitset<128>> expected;
    for(unsigned i=0;i<n;++i) {
        Id key=(Id(seed)<<32)|r.get();
        auto code=r.get(),first=code/8,waves=code%8;
        valid((result.trees.empty() || key>result.trees.rbegin()->first) &&
              first<4 && waves<=limit(kindOf(key)) && (!waves || !first));
        auto log=h.logs().find(key);
        auto retired=h.cut(key).stage!=Harvest::stump?0:log==h.logs().end()?4:4-log->second.pieces;
        valid(waves || first<retired);
        result.trees.emplace(key,Source{~0u,first,waves});
        auto &bins=layout(kindOf(key));
        auto &required=expected[key];
        for(unsigned j=first*32;j<bins.size();++j)
            if(bins[j].count && (j/32<retired || waveOf(j)<waves))required.set(j);
        valid(required.any());
    }
    size_t found=0;
    if(n)for(unsigned i=0;i<stand.trees.size();++i) {
        auto it=result.trees.find(Harvest::id(seed,stand.trees[i]));
        if(it==result.trees.end())continue;
        valid(it->second.index==~0u);
        it->second.index=i;
        ++found;
    }
    valid(found==n);
    if(headers) {
        valid(r.rest.empty());
        return result;
    }
    while(!r.rest.empty()) {
        Id key=(Id(seed)<<32)|r.get();
        auto code=r.get(),group=code&127;
        auto it=expected.find(key);
        valid(code<256 && it!=expected.end() && it->second.test(group));
        it->second.reset(group);
        auto c=cloud(key,group);
        c.p=r.vec();
        valid(std::abs(c.p.x)<=2112 && std::abs(c.p.z)<=2112 && c.p.y>=-512 && c.p.y<=768);
        c.resting=code>=128;
        if(c.resting)result.settled+=c.count;
        else {
            c.velocity=r.vec();
            valid(length(c.velocity)<8);
            result.active.push_back(unsigned(result.debris.size()));
        }
        result.total+=c.count;
        result.debris.push_back(c);
    }
    for(auto &[key,bits]:expected)valid(bits.none());
    result.changes=1;
    return result;
}
} // namespace clearing
