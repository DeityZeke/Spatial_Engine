#include "terrain.hpp"
#include <chrono>
#include <iostream>
#include <set>
#include <source_location>

using namespace clearing;
namespace {
using Clock=std::chrono::steady_clock;
void check(bool ok,std::source_location line=std::source_location::current()) {
    if(!ok)throw std::runtime_error("Harvest check on line "+std::to_string(line.line()));
}

// Independent enumeration of the authored wood in every nonempty brick.
// Recover coordinates from packed offsets instead of looking up the lower
// trunk from an XYZ coordinate. Include carved bark and exclude leaves.
using Cell=std::array<unsigned,3>;
std::vector<Cell> wood(forest::Species kind) {
    auto &data=forest::library().words;
    std::vector<Cell> result;
    for(unsigned b=0;b<11200;++b) {
        auto base=data.at(data.at(kind)+b);
        if(!base)continue;
        for(unsigned k=0;k<512;++k) {
            auto w=data.at(base+k);
            if(!w || ((w&4095) && ((w>>18)&255)))continue;
            result.push_back({b%20*8+k%8,b/400*8+k/64,(b/20)%20*8+(k/8)%8});
        }
    }
    check(result.size()==size_t(forest::library().report[kind].wood));
    return result;
}
void audit(const std::vector<Cell> &source,const forest::Instance &tree,Harvest::Cut cut) {
    auto bounds=Harvest::band(tree.species,cut);
    unsigned retained=0;
    for(auto p:source) {
        auto axis=p[cut.side<2?0:2];
        if(cut.stage==4 && p[1]>=22)continue;
        if(p[1]>=22 && p[1]<26) {
            if(cut.stage && (cut.side%2 ? axis<cut.edge:axis>=cut.edge))continue;
            check(bounds && bounds->contains({p[0]+.5,p[1]+.5,p[2]+.5}));
        }
        ++retained;
    }
    check(retained && retained+cut.cells==source.size());
    check(std::abs(cut.volume-cut.cells*std::pow(tree.scale,3))<1.e-10);
    check(bool(bounds)==(cut.stage!=4));
}
void reject(save::Bytes damaged) {
    // Exercise structural validation past the outer accidental corruption check.
    damaged.resize(damaged.size()-4);
    records::Writer w{std::move(damaged)};
    records::seal(w);
    Walker camera{{1,2,3},.1,.2};
    try { (void)Terrain::restore(w.data,camera); }
    catch(const std::invalid_argument &) {
        check(camera.eye==Vec{1,2,3} && camera.yaw==.1 && camera.pitch==.2);
        return;
    }
    check(false);
}
}
int main() {
    constexpr unsigned seed=3701;
    Terrain t;
    check(!t.stand() && !t.chop(0,0));
    t.populate(true,true,seed,true,Uplands::Recipe::wild,Geology::Layout::riverlands);
    Walker w;
    t.visitWest(w,6);
    auto first=t.checkpoint(w);
    auto start=Clock::now();
    auto trees=t.stand();
    auto standMs=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
    check(trees && trees==t.stand() && t.checkpoint(w)==first);
    std::array<std::vector<unsigned>,forest::reed> selected;
    std::set<Harvest::Id> keys;
    unsigned unsupported=unsigned(trees->trees.size());
    for(unsigned i=0;i<trees->trees.size();++i) {
        auto &tree=trees->trees[i];
        auto key=Harvest::id(seed,tree);
        if(tree.species>=forest::reed){check(!key);unsupported=i;continue;}
        check(key && keys.insert(key).second && key!=Harvest::id(1,tree));
        selected[tree.species].push_back(i);
    }
    check(unsupported<trees->trees.size() && !t.chop(unsupported,0));
    check(!t.chop(unsigned(trees->trees.size()),0) && !t.chop(selected.front().front(),4));
    check(t.timber.stock()==0. && !t.timber.revision() && t.checkpoint(w)==first);

    double sum=0.,us=0.;
    unsigned strokes=0;
    auto packet=trees->publish();
    for(unsigned k=0;k<forest::reed;++k) {
        check(selected[k].size()>4);
        auto source=wood(forest::Species(k));
        for(unsigned side=0;side<4;++side) {
            auto index=selected[k][side];
            auto &tree=trees->trees[index];
            auto key=Harvest::id(seed,tree);
            auto prior=t.timber.cut(key);
            check(!prior.stage);
            audit(source,tree,prior);
            for(unsigned stage=1;stage<=4;++stage) {
                start=Clock::now();
                check(t.chop(index,(side+stage-1)%4));
                us+=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
                auto cut=t.timber.cut(key);
                check(cut.stage==stage && cut.side==side && cut.index==index && cut.cells>prior.cells);
                check(t.timber.revision()==++strokes);
                audit(source,tree,cut);
                sum+=cut.volume-prior.volume;
                check(std::abs(t.timber.stock()-sum)<1.e-9);
                prior=cut;
            }
            check(!t.chop(index,side) && t.timber.revision()==strokes);
        }
    }
    check(t.timber.entries().size()==32 && trees->publish()==packet);
    auto index=selected[forest::oak].back();
    auto &tree=trees->trees[index];
    check(!t.eastern(tree.p) && t.chop(index,2));
    auto key=Harvest::id(seed,tree);
    auto &east=*t.uplands;
    east.publish([](unsigned,auto){});
    east.retire();
    check(!east.live() && t.chop(index,3));
    auto volume=t.timber.stock();
    auto saved=t.checkpoint(w);
    check(saved.size()==first.size()+8+12*33);
    Walker restored;
    auto clean=Terrain::restore(first,restored);
    check(clean.checkpoint(restored)==first && !clean.timber.revision());
    auto replay=Terrain::restore(saved,restored);
    check(replay.checkpoint(restored)==saved && replay.timber.stock()==volume);
    check(replay.timber.cut(key).stage==2 && replay.timber.cut(key).side==2);
    check(replay.stand()->publish()==packet && replay.timber.revision()==strokes+2);
    check(replay.chop(index,0) && t.chop(index,3));
    check(replay.checkpoint(restored)==t.checkpoint(w));
    std::cout<<"seed "<<seed<<" stems "<<keys.size()<<" admission_ms "<<standMs
             <<" strokes "<<strokes<<" mean_chop_us "<<us/strokes<<" total_m3 "<<sum
             <<" survey_B "<<first.size()<<" edited_B "<<saved.size()<<std::endl;

    // Lower a station supporting an existing stump. Its fitted Y changes,
    // but stem identity, wood ownership and the original seed do not.
    auto &land=*replay.uplands;
    bool lowered=false;
    for(auto &[id,c]:replay.timber.entries()) {
        auto p=trees->trees[c.index].p;
        if(!replay.eastern(p) || c.stage!=4)continue;
        double before=land.top(p.x,p.z);
        land.grade(p,false);
        if(!land.count())continue;
        double after=land.top(p.x,p.z);
        check(after<before && land.stock().volume==4.);
        auto graded=replay.checkpoint(restored);
        auto again=Terrain::restore(graded,restored);
        check(again.uplands->top(p.x,p.z)==after && again.timber.stock()==replay.timber.stock());
        check(again.timber.cut(id).stage==4 && again.checkpoint(restored)==graded);
        lowered=true;
        break;
    }
    check(lowered);

    // Unbookmarked, no gallery or limestone. SRVB tag, profile, controls,
    // harvest size and seed are followed by sorted root keys and receipts.
    auto damaged=saved;
    damaged[16]^=1;
    reject(damaged);
    damaged=saved;
    damaged[23]&=31;
    reject(damaged);
    damaged=saved;
    damaged[24]^=1;
    reject(damaged);
    damaged=saved;
    std::fill_n(damaged.begin()+20,3,0); // no stem at the southwest map corner
    reject(damaged);
    damaged=saved;
    std::copy_n(damaged.begin()+20,12,damaged.begin()+32);
    reject(damaged);
}
