#include "timber_contact.hpp"
#include "terrain.hpp"
#include "cylinder_distance.hpp"

namespace clearing {
namespace {
using spatial::mechanics::detail::Solid;
using spatial::mechanics::detail::approach;
constexpr double stemReach=16; // central 32-cell stem region, in parent cells
// Prefix each moving interval with one section boundary, so a recut never
// leaves behind a collision shape from the previously credited section.
struct Cores {
    struct Band {Solid solid; unsigned low;};
    std::vector<Band> bands;
    explicit Cores(forest::Species k) {
        unsigned height=forest::library().report[k].top-Harvest::high;
        for(unsigned i=0;i<9;++i) {
            unsigned lo=Harvest::high+i*height/9,hi=Harvest::high+(i+1)*height/9;
            unsigned y=(lo+hi)/2;
            // Largest all-wood square in this station. Fit the inscribed
            // cylinder and retain the actual lean rather than a species width.
            unsigned width=0;
            Vec centre{};
            std::array<unsigned,33> row{};
            for(int z=64;z<96;++z) {
                unsigned diag=0;
                for(int x=64;x<96;++x) {
                    auto &cell=row[x-63];
                    auto previous=cell;
                    cell=Harvest::wood(k,x,y,z)?1+std::min({row[x-64],cell,diag}):0;
                    diag=previous;
                    if(cell>width) {
                        width=cell;
                        centre={x-79.-width*.5,(lo+hi)*.5-12.,z-79.-width*.5};
                    }
                }
            }
            if(width)bands.push_back({{centre,{0,1,0},width*.5,(hi-lo)*.5},lo});
        }
    }
};
const Cores &cores(forest::Species kind) {
    static const auto all=[]{
        std::vector<Cores> table;
        for(unsigned k=0;k<forest::reed;++k)table.emplace_back(forest::Species(k));
        return table;
    }();
    return all.at(kind);
}
Solid placed(Solid s,spatial::Rigid pose,double scale) {
    return {pose.point(s.c*scale),pose.y,s.radius*scale,s.half*scale};
}
std::shared_ptr<const spatial::Domains> directory(const spatial::Scene &scene) {
    if(scene.items.empty())return {};
    spatial::Domain ground{1,0,{},std::make_shared<const spatial::Obstacles>(scene)};
    return std::make_shared<const spatial::Domains>(1,std::span(&ground,1));
}
spatial::Box bound(const forest::Instance &tree,const Harvest::Log &log) {
    Vec pad{stemReach,0,stemReach};
    Vec low{0,log.low-12.,0},high{0,forest::library().report[tree.species].top-12.,0};
    return log.pose.bounds({(low-pad)*tree.scale,(high+pad)*tree.scale});
}
}
void Harvest::nearbyStems(const forest::Stand &stand,Box region,std::vector<unsigned> &out) const {
    if(!stems) {
        spatial::Scene scene;
        for(unsigned i=0;i<stand.trees.size();++i) {
            auto &tree=stand.trees[i];
            if(tree.species>=forest::reed)continue;
            // Local stem extent rotated by arbitrary yaw. Use generous Y
            // limits because eastern placement follows terrain edits.
            double r=std::sqrt(2.)*stemReach*tree.scale;
            auto p=tree.p;
            Box box{{p.x-r,-1024,p.z-r},{p.x+r,1024,p.z+r}};
            scene.items.push_back({i,box,0});
        }
        stems=directory(scene);
    }
    if(!stems)return;
    auto hits=stems->candidates(region,stand.trees.size()).value();
    for(auto &hit:hits)out.push_back(hit.local.id);
}

namespace timber {
std::shared_ptr<const spatial::Domains> grounded(const forest::Stand &stand,const Harvest &h) {
    spatial::Scene scene;
    for(auto &[id,log]:h.logs())if(log.settled && !log.held)
        scene.items.push_back({log.index,bound(stand.trees.at(log.index),log),0});
    return directory(scene);
}
Neighbours::Neighbours(const Terrain &t,const forest::Stand &stand,const spatial::Domains *rest,
                       const Harvest::Log &from,const Harvest::Log &to) {
    auto &self=stand.trees.at(from.index);
    auto a=bound(self,from),b=bound(self,to);
    // A rotating point deviates from its linear chord by at most R*a²/8.
    double turn=to.angle-from.angle;
    double r=.001+250*self.scale*turn*turn/8;
    Vec pad{r,r,r};
    Box region{Vec{std::min(a.lo.x,b.lo.x),std::min(a.lo.y,b.lo.y),std::min(a.lo.z,b.lo.z)}-pad,
               Vec{std::max(a.hi.x,b.hi.x),std::max(a.hi.y,b.hi.y),std::max(a.hi.z,b.hi.z)}+pad};
    unsigned seed=t.world().regionSeed();
    std::vector<unsigned> candidates;
    t.timber.nearbyStems(stand,region,candidates);
    for(unsigned i:candidates) {
        if(i==from.index)continue;
        auto &other=stand.trees.at(i);
        auto key=Harvest::id(seed,other);
        if(t.timber.cut(key).stage==Harvest::stump)continue;
        auto p=other.p;
        if(t.eastern(p))p.y=t.supportHeight(p.x,p.z);
        entries.push_back({{key,false},Rigid::rotation({0,1,0},other.angle,p),
                           other.species,other.scale,Harvest::high});
    }
    if(rest) {
        auto hits=rest->candidates(region,forest::maxLogs).value();
        for(auto &h:hits) {
            if(h.local.id==from.index)continue;
            auto &other=stand.trees.at(h.local.id);
            auto key=Harvest::id(seed,other);
            auto &log=t.timber.logs().at(key);
            if(log.settled && !log.held)
                entries.push_back({{key,true},log.pose,other.species,other.scale,log.low});
        }
    }
}
double Neighbours::clearance(const forest::Instance &tree,const Harvest::Log &log,
                             double reach,Bearing &bearing) const {
    double best=reach;
    bearing={};
    for(auto &peer:entries)for(auto &moving:cores(tree.species).bands) {
        if(moving.low<log.low)continue;
        auto a=placed(moving.solid,log.pose,tree.scale);
        for(auto &fixed:cores(peer.kind).bands) {
            if(fixed.low<peer.low)continue;
            auto b=placed(fixed.solid,peer.pose,peer.scale);
            double gap=0;
            try {
                auto plane=approach(a,b,best);
                if(!plane)continue;
                gap=std::max(0.,plane->gap);
            } catch(const std::invalid_argument &) {
                // The engine's finite-cylinder solver reports deep overlap
                // or indeterminate separation this way. Fail closed.
            }
            if(gap<best || (gap==best && (!bearing.id || peer.bearing.id<bearing.id))) {
                best=gap;
                bearing=peer.bearing;
            }
        }
    }
    return best;
}
} // namespace timber
} // namespace clearing
