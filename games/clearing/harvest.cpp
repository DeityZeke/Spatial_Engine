#include "terrain.hpp"

namespace clearing {
using records::valid;
namespace {
// Shared specimen measurements. Count the stump and the four rows of
// the tool once per species. The library already counted the whole tree.
struct Slice {
    unsigned edge{},removed{};
    Box bounds{};
};
using Profile=std::array<std::array<Slice,Harvest::stump+1>,4>;
Profile measure(forest::Species kind) {
    using namespace forest;
    auto &model=library();
    auto &data=model.words;
    auto directory=data[kind];
    unsigned below=0;
    std::vector<std::array<unsigned,2>> section;
    for(unsigned y=0;y<Harvest::high;++y)
    for(unsigned z=0;z<width;++z)
    for(unsigned x=0;x<width;++x) {
        constexpr unsigned blocks=width/brick;
        auto ref=data[directory+x/8+blocks*(z/8+blocks*(y/8))];
        if(!ref)continue;
        auto v=data[ref+x%8+8*(z%8)+64*(y%8)];
        if(!v || ((envelope(data,kind,v)>>18)&255u))continue;
        if(y<Harvest::low)++below;
        else section.push_back({x,z});
    }
    valid(below && !section.empty());
    Profile table{};
    for(unsigned side=0;side<4;++side) {
        unsigned axis=side/2;
        auto [a,b]=std::minmax_element(section.begin(),section.end(),
            [axis](auto u,auto v){return u[axis]<v[axis];});
        unsigned lo=(*a)[axis],hi=(*b)[axis]+1;
        auto &path=table[side];
        for(unsigned stage=0;stage<Harvest::stump;++stage) {
            unsigned depth=(hi-lo)*stage/Harvest::stump;
            auto &slice=path[stage];
            slice.edge=(side&1)?lo+depth:hi-depth;
            auto &box=slice.bounds;
            box={{width,Harvest::low,width},{0,Harvest::high,0}};
            for(auto cell:section) {
                if((side&1)?cell[axis]<slice.edge:cell[axis]>=slice.edge) {
                    ++slice.removed;
                    continue;
                }
                box.lo.x=std::min(box.lo.x,double(cell[0]));
                box.lo.z=std::min(box.lo.z,double(cell[1]));
                box.hi.x=std::max(box.hi.x,double(cell[0]+1));
                box.hi.z=std::max(box.hi.z,double(cell[1]+1));
            }
            valid(slice.removed<section.size() && (!stage || path[stage-1].removed<slice.removed));
        }
        // Final stroke recovers the entire upper stem and limbs exactly
        // once, including the notch already credited on earlier strokes.
        valid(model.report[kind].wood>int(below+section.size()));
        path.back().removed=unsigned(model.report[kind].wood)-below;
    }
    return table;
}
const Slice &slice(forest::Species kind,unsigned side,unsigned stage) {
    static const auto profiles=[] {
        std::array<Profile,forest::reed> all;
        for(unsigned i=0;i<all.size();++i)all[i]=measure(forest::Species(i));
        return all;
    }();
    return profiles.at(kind).at(side).at(stage);
}
Harvest::Cut receipt(const forest::Instance &tree,unsigned index,unsigned side,unsigned stage) {
    auto &s=slice(tree.species,side,stage);
    double p=tree.scale;
    return {index,stage,side,s.edge,s.removed,s.removed*p*p*p};
}
}

std::shared_ptr<const forest::Stand> Terrain::stand() {
    if(!uplands || uplands->profile()!=Uplands::Recipe::wild)return {};
    if(!population) {
        uplands->admit(ground);
        population=std::make_shared<const forest::Stand>(uplands->land(),ground);
    }
    return population;
}
bool Terrain::chop(unsigned index,unsigned side) {
    if(!ground.riverlands() || side>=4)return false;
    auto trees=stand();
    return trees && timber.advance(ground.regionSeed(),*trees,index,side);
}

Harvest::Id Harvest::id(unsigned seed,const forest::Instance &tree) {
    if(tree.species>=forest::reed)return 0;
    // Woody candidates are separated by at least 1.3 m on one horizontal
    // axis in the east and 2 m elsewhere. The candidate grids do not overlap.
    auto x=unsigned(int(std::floor(tree.p.x))+Terrain::side/2);
    auto z=unsigned(int(std::floor(tree.p.z))+Terrain::side/2);
    valid(seed && x<Terrain::side && z<Terrain::side);
    static_assert(Terrain::side<=4096 && forest::reed<=8);
    return (Id(seed)<<32)|(unsigned(tree.species)<<24)|(z<<12)|x;
}
std::optional<Box> Harvest::band(forest::Species kind,Cut change) {
    if(kind>=forest::reed || change.stage>=stump)return {};
    return slice(kind,change.side,change.stage).bounds;
}
bool Harvest::advance(unsigned seed,const forest::Stand &stand,unsigned index,unsigned side) {
    if(index>=stand.trees.size())return false;
    auto &tree=stand.trees[index];
    auto key=id(seed,tree);
    auto previous=cut(key);
    if(!key || previous.stage==stump)return false;
    if(previous.stage) {
        if(previous.index!=index)return false;
        side=previous.side;
    }
    auto next=receipt(tree,index,side,previous.stage+1);
    changes.insert_or_assign(key,next);
    ++strokes;
    return true;
}
double Harvest::stock() const {
    // No second mutable balance. Iterate in stable key order on restart.
    double total=0.;
    for(auto &[key,c]:changes)total+=c.volume;
    return total;
}

// The low 27 key bits identify the original root and species. The side
// and stage occupy the remaining bits. Volume is a replay witness, never
// input to the balance. A recipe with different yield needs a migration.
void Harvest::write(records::Writer &out,unsigned seed) const {
    out.put(unsigned(4+changes.size()*12));
    out.put(seed);
    for(auto &[key,c]:changes) {
        valid(unsigned(key>>32)==seed);
        out.put(unsigned(key)|(c.side<<27)|(c.stage<<29));
        out.real(c.volume);
    }
}
Harvest Harvest::read(records::View bytes,unsigned seed,const forest::Stand &stand) {
    records::Reader r{bytes};
    valid(r.get()==seed && !r.rest.empty() && r.rest.size()%12==0 &&
          r.rest.size()/12<=stand.trees.size());
    Harvest result;
    while(!r.rest.empty()) {
        auto packed=r.get();
        Id key=(Id(seed)<<32)|(packed&0x07ffffffu);
        unsigned stage=packed>>29,side=(packed>>27)&3;
        valid(stage && stage<=stump && (result.changes.empty() || result.changes.rbegin()->first<key));
        result.changes.emplace_hint(result.changes.end(),key,Cut{0,stage,side,0,0,r.real()});
        result.strokes+=stage;
    }
    // Resolve keys by regenerated placement, independent of instance
    // ordering. Reject missing or ambiguous roots even on a resealed file.
    size_t found=0;
    for(unsigned i=0;i<stand.trees.size();++i) {
        auto &tree=stand.trees[i];
        auto it=result.changes.find(id(seed,tree));
        if(it==result.changes.end())continue;
        auto &c=it->second;
        auto verified=receipt(tree,i,c.side,c.stage);
        valid(!c.cells && c.volume==verified.volume);
        c=verified;
        ++found;
    }
    valid(found==result.changes.size());
    return result;
}
} // namespace clearing
