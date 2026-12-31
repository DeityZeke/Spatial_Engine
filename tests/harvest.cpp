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
using Foliage=std::array<unsigned,forest::height>;
std::vector<Cell> wood(forest::Species kind,Foliage *counts=nullptr) {
    auto &data=forest::library().words;
    std::vector<Cell> result;
    for(unsigned b=0;b<11200;++b) {
        auto base=data.at(data.at(kind)+b);
        if(!base)continue;
        for(unsigned k=0;k<512;++k) {
            auto w=data.at(base+k);
            if(!w)continue;
            if((w&4095) && ((w>>18)&255)){
                if(counts)++(*counts)[b/400*8+k/64];
                continue;
            }
            result.push_back({b%20*8+k%8,b/400*8+k/64,(b/20)%20*8+(k/8)%8});
        }
    }
    check(result.size()==size_t(forest::library().report[kind].wood));
    if(counts) {
        for(int i=forest::height-2;i>=0;--i)(*counts)[i]+=(*counts)[i+1];
        check((*counts)[0]==unsigned(forest::library().report[kind].leaves));
    }
    return result;
}
void audit(const std::vector<Cell> &source,const forest::Instance &tree,Harvest::Cut cut,unsigned owned=0) {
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
    check(retained && retained+cut.cells+owned==source.size());
    check(std::abs(cut.volume-cut.cells*std::pow(tree.scale,3))<1.e-10);
    check(bool(bounds)==(cut.stage!=4));
}
// Every accepted woody parent above the current axial saw plane belongs
// to the same detached owner, including all remaining limbs. For ground
// contact search all outward woody faces of every original row.
// This oracle has no knowledge of the smaller contact proxy's binning.
void detached(const Terrain &t,Harvest::Id id,const forest::Instance &tree,
              const std::vector<Cell> &source,bool touching) {
    const auto &log=t.timber.logs().at(id);
    auto cut=t.timber.cut(id);
    check(log.index==cut.index && log.low>=Harvest::high && log.low<log.high && log.pieces>0 && log.pieces<=3);
    check(log.grip.hi.y>log.grip.lo.y && log.grip.lo.y>0.);
    log.pose.validate();
    unsigned count=0,gripped=0;
    unsigned axis=cut.side<2?0:2;
    int sign=(cut.side&1)?1:-1;
    Vec direction=spatial::Rigid::rotation({0,1,0},tree.angle).direction(axis?Vec{0,0,1}:Vec{1,0,0});
    double best=1.e6,lo=1.e6,hi=-1.e6;
    auto sample=[&](Vec p) {
        if(axis)p.z+=.5*sign;else p.x+=.5*sign;
        Vec q=log.pose.point(p*tree.scale);
        double gap=std::abs(q.y-t.supportHeight(q.x,q.z));
        best=std::min(best,gap);
        if(gap<.002) {
            lo=std::min(lo,dot(q,direction));
            hi=std::max(hi,dot(q,direction));
        }
    };
    Vec sum{};
    for(auto c:source) {
        if(c[1]<log.low)continue;
        auto p=Vec{c[0]-79.5,c[1]-12.,c[2]-79.5};
        sum=sum+p+Vec{0,.5,0};
        if(touching &&
           !Harvest::wood(tree.species,int(c[0])+(axis?0:sign),c[1],int(c[2])+(axis?sign:0)))sample(p);
        if(c[1]<log.high && log.grip.contains((p+Vec{0,.5,0})*tree.scale))++gripped;
        ++count;
    }
    check(gripped && count==log.cells && log.volume==count*tree.scale*tree.scale*tree.scale);
    if(!touching)return;
    check(log.settled && !log.omega && !log.dropSpeed && log.angle>0.);
    check(best<1.e-6);
    double centre=dot(log.pose.point(sum*(tree.scale/count)),direction);
    check((lo<=centre+.001 && centre<=hi+.001) || log.angle<=.1 || log.angle>=.82*std::acos(-1.));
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
    std::array<Foliage,forest::reed> foliage{};
    auto packet=trees->publish();
    for(unsigned k=0;k<forest::reed;++k) {
        check(selected[k].size()>4);
        auto source=wood(forest::Species(k),&foliage[k]);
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
                if(stage==4) {
                    auto &log=t.timber.logs().at(key);
                    check(!log.settled && log.pieces==3 && log.omega>0 && !log.angle);
                    auto root=tree.p;
                    if(t.eastern(root))root.y=t.uplands->top(root.x,root.z);
                    check(length(log.pose.origin-root)<1e-8);
                    check(log.leaves==foliage[k][log.low] && cut.litter+log.leaves==foliage[k][22]);
                    check(!t.timber.gather(key) && log.leaves>0);
                    detached(t,key,tree,source,false);
                    audit(source,tree,cut,log.cells);
                } else audit(source,tree,cut);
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
    check(t.timber.logs().size()==32);
    for(int step=0;step<9;++step)t.timber.tick(t,false);
    for(auto &[id,log]:t.timber.logs())check(!log.settled && log.angle>0 && log.omega>.28);
    auto volume=t.timber.stock();
    auto saved=t.checkpoint(w);
    auto &f=t.timber.foliage;
    check(f.released()==t.timber.litter() && f.flying()==f.clouds().size());
    check(saved.size()==first.size()+8+12*33+52*32+
          (f.persistent()?20+8*f.sources().size()+56*f.flying():0));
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

    // Smoothed hills cross the local hinge at different angles. The same
    // angular positions, contacts and credits must resume without a camera.
    int ticks=0;
    double ticksUs=0.;
    bool restartedOnContact=false;
    auto settle=[&](bool both) {
        for(int step=0;step<1200;++step) {
            auto &logs=t.timber.logs();
            if(std::all_of(logs.begin(),logs.end(),[](auto &p){return p.second.settled;}))return;
            start=Clock::now();
            t.timber.tick(t,false);
            ticksUs+=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
            ++ticks;
            if(both)replay.timber.tick(replay,false);
            if(both && !restartedOnContact &&
               std::any_of(logs.begin(),logs.end(),[](auto &entry){return entry.second.rocking;})) {
                auto landing=t.checkpoint(w);
                check(landing==replay.checkpoint(restored));
                auto again=Terrain::restore(landing,restored);
                check(again.checkpoint(restored)==landing);
                replay.timber=std::move(again.timber);
                restartedOnContact=true;
            }
        }
        check(false);
    };
    settle(true);
    check(restartedOnContact && !t.uplands->live() && replay.uplands->live());
    check(t.checkpoint(w)==replay.checkpoint(restored));
    auto held=t.timber.logRevision();
    t.timber.tick(t,false);
    check(t.timber.logRevision()==held);
    double minAngle=4.,maxAngle=0.;
    for(auto &[id,log]:t.timber.logs()) {
        minAngle=std::min(minAngle,log.angle);maxAngle=std::max(maxAngle,log.angle);
    }
    check(maxAngle-minAngle>.01 && minAngle>.25);
    for(unsigned pieces=3;pieces>0;--pieces) {
        settle(false);
        for(unsigned k=0;k<forest::reed;++k) {
            auto source=wood(forest::Species(k));
            for(unsigned side=0;side<4;++side) {
                auto &f=trees->trees[selected[k][side]];
                auto id=Harvest::id(seed,f);
                auto before=t.timber.logs().at(id);
                check(before.pieces==pieces);
                detached(t,id,f,source,true);
                auto old=t.timber.cut(id);
                check(t.timber.gather(id));
                auto cut=t.timber.cut(id);
                auto after=pieces==1?Harvest::Log{}:t.timber.logs().at(id);
                check(cut.cells>old.cells && cut.cells+after.cells==old.cells+before.cells);
                check(cut.litter+after.leaves==old.litter+before.leaves);
                check(after.leaves==(pieces==1?0:foliage[k][after.low]));
                audit(source,f,cut,after.cells);
                if(pieces>1)check(before.high==after.low && !after.settled);
                check(!t.timber.gather(id));
            }
        }
        if(pieces==3) {
            auto split=t.checkpoint(w);
            auto mid=Terrain::restore(split,restored);
            check(mid.checkpoint(restored)==split && mid.timber.litter()==t.timber.litter());
        }
    }
    check(t.timber.logs().empty() && t.timber.litter()>0);
    // Full WQ9 stump records have no suffix. Loading an already credited
    // owner must neither reissue the upper wood nor create a second log.
    check(t.timber.foliage.released()==t.timber.litter());
    t.timber.foliage={}; // emulate WQ9 without any recorded litter positions
    auto priorFormat=t.checkpoint(w);
    check(priorFormat.size()==first.size()+8+12*33);
    auto old=Terrain::restore(priorFormat,restored);
    check(old.checkpoint(restored)==priorFormat && old.timber.logs().empty());
    check(!old.chop(selected[0][0],0) && old.timber.stock()==t.timber.stock());
    std::cout<<"angles_rad "<<minAngle<<".."<<maxAngle<<" ticks "<<ticks
             <<" mean_tick_us "<<ticksUs/ticks<<" final_m3 "<<t.timber.stock()
             <<" recovered_32_m3 "<<t.timber.stock()-t.timber.cut(key).volume
             <<" released_foliage_cells "<<t.timber.litter()<<" recovered_B "<<priorFormat.size()<<std::endl;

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
        auto changed=land.bedRevision();
        land.grade(p,true);
        land.grade(p,false);
        check(land.count()==1 && land.bedRevision()>changed && land.top(p.x,p.z)==after);
        check(after<before && land.stock().volume==4.);
        auto graded=replay.checkpoint(restored);
        auto again=Terrain::restore(graded,restored);
        check(again.uplands->top(p.x,p.z)==after && again.timber.stock()==replay.timber.stock());
        check(again.timber.cut(id).stage==4 && again.checkpoint(restored)==graded);
        replay.timber.tick(replay,false);
        again.timber.tick(again,false);
        check(replay.checkpoint(restored)==again.checkpoint(restored));
        check(!replay.timber.logs().at(id).settled);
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
    damaged=priorFormat;
    std::copy_n(damaged.begin()+20,12,damaged.begin()+32);
    reject(damaged);

    // The first detached owner may follow the extra, partially cut stem.
    unsigned pos=(saved[23]>>5)>4?20:32;
    check((saved[pos+3]>>5)==7);
    for(auto off:{12,16,20}) {
        damaged=saved;
        damaged[pos+off]^=128; // inconsistent wood, leaves or invalid motion phase
        reject(damaged);
    }
    for(auto off:{24,32,40,48,56}) {
        damaged=saved;
        std::fill_n(damaged.begin()+pos+off,8,255); // non-finite coordinate or velocity
        reject(damaged);
    }
}
