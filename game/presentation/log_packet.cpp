#include "harvest.hpp"
#include <algorithm>
#include <bit>

namespace clearing::forest {
namespace {
using spatial::records::valid;
Word bits(double v) {return std::bit_cast<Word>(float(v));}
// The fixed packet covers a full specimen in any orientation. Even
// the largest redwood has a diagonal under 68 m, less than five tile
// pitches. It can cross at most six tiles per axis, including padding.
static_assert((160*160*2+224*224)*(.213*.213)<68*68);
static_assert(logDirectory==1499265 && logStride==17);

// Publish only spans that changed. Bound the number of transfer commands
// when felling or loading a large number of trees at once.
void changes(std::vector<LogPacket::Upload> &writes,unsigned base,
             const std::vector<Word> &before,const std::vector<Word> &after) {
    auto mark=writes.size();
    auto differ=[&](size_t i){return i>=before.size() || before[i]!=after[i];};
    for(size_t i=0;i<after.size();) {
        if(!differ(i)){++i;continue;}
        auto first=i++;
        while(i<after.size() && differ(i))++i;
        if(writes.size()-mark>=64) {
            writes.resize(mark);
            writes.push_back({base,after});
            return;
        }
        writes.push_back({base+unsigned(first),std::span(after).subspan(first,i-first)});
    }
}
}

std::vector<LogPacket::Upload> LogPacket::update(const Stand &stand,const Harvest &owner) {
    std::vector<Upload> writes;
    if(ready && revision==owner.logRevision())return writes;
    valid(stand.regional && owner.logs().size()<=maxLogs);
    bool fresh=!ready;
    ready=false;
    if(fresh){directory.clear();transforms.clear();extents.clear();}
    bool index=fresh || count!=owner.logs().size();
    count=unsigned(owner.logs().size());
    if(index)writes.push_back({logStart,{&count,1}});
    // A zero count makes all prior tile heads and transforms unreachable.
    // No storage per possible stem, or new copies of geometry.
    std::vector<Word> next;
    next.reserve(count*logStride);
    extents.resize(count);
    for(auto &[key,log]:owner.logs()) {
        auto &tree=stand.trees.at(log.index);
        auto &frame=log.pose;
        auto &model=library().report[tree.species];
        valid(tree.species<reed && tree.scale>0 && tree.scale<=.213 &&
              log.low>=Harvest::high && log.low<unsigned(model.top));
        double r=model.halfWidth;
        auto box=frame.bounds({Vec{-r,double(log.low)-12.,-r}*tree.scale,
                               Vec{r,double(model.top)-12.,r}*tree.scale});
        auto tile=[](double x){return std::clamp(int((x+2000.)/16.),0,249);};
        std::array<int,4> bounds{tile(box.lo.x-.015),tile(box.lo.z-.015),
                                 tile(box.hi.x+.015),tile(box.hi.z+.015)};
        auto &previous=extents[next.size()/logStride];
        if(previous!=bounds){previous=bounds;index=true;}
        // The original instance replaces yaw to anchor the wood grain.
        // The Rigid basis follows. The shader clips to [log.low, model.top).
        Word tag=Word(tree.species)|(5u<<8)|(log.low<<13)|(owner.foliage.stage(key)<<24);
        next.insert(next.end(),{bits(frame.origin.x),bits(frame.origin.y),bits(frame.origin.z),
                  bits(tree.scale),stand.instanceWord(log.index),0u,tag,tree.variation});
        for(auto axis:{frame.x,frame.y,frame.z})
            next.insert(next.end(),{bits(axis.x),bits(axis.y),bits(axis.z)});
    }
    changes(writes,logStart+1,transforms,next);
    transforms.swap(next); // preserves the spans returned by changes()
    if(index && count) {
        // A tile refers to any number of detached stems, independent of its
        // standing-tree contents. A rotation inside the same tiles only
        // updates the transform above. References are relative to logStart.
        std::vector<std::pair<unsigned,unsigned>> refs;
        for(unsigned i=0;i<count;++i) {
            auto [x0,z0,x1,z1]=extents[i];
            for(int z=z0;z<=z1;++z)for(int x=x0;x<=x1;++x)
                refs.emplace_back(x+250*z,1+logStride*i);
        }
        std::sort(refs.begin(),refs.end());
        std::vector<Word> tiles(logTiles);
        for(auto [tile,record]:refs) {
            if(!tiles[tile]) {
                tiles[tile]=unsigned(tiles.size());
                tiles.push_back(0);
            }
            ++tiles[tiles[tile]];
            tiles.push_back(record);
        }
        valid(logDirectory+tiles.size()<=logEnd);
        changes(writes,logDirectory,directory,tiles);
        directory.swap(tiles);
    }
    revision=owner.logRevision();
    ready=true;
    return writes;
}
} // namespace clearing::forest
