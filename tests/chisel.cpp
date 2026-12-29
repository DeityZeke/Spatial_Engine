#include "basin_view.hpp"
#include <source_location>

using namespace clearing;
using namespace formations;

namespace {
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("chisel at "+std::to_string(at.line()));
}
void invalid(auto attempt) {
    try {attempt();}catch(const std::invalid_argument &){return;}
    check(false);
}
void ownership() {
    Geology g;
    BasinSite site(g),old(g,BasinSite::Recipe::joined);
    auto &a=site.regions[0].layout(),&b=old.regions[0].layout();
    check(a.x==b.x && a.z==b.z && site.regions[1].checkpoint()==old.regions[1].checkpoint());
    // Same stations, unaltered rim, no second surface through the rise.
    unsigned raised=0;
    for(unsigned i=0;i<a.nodes.size();++i) {
        auto x=a.stationX(i),z=a.z[i/a.x.size()];
        auto &v=a.nodes[i],&u=b.nodes[i];
        if(x<=-110 || x>=-102 || z<=628 || z>=636) {
            check(v.ground==u.ground && v.soffit==u.soffit && v.crest==u.crest);
        } else {
            check(v.ground>=u.ground && v.ground==v.soffit && v.ground==v.crest);
            check(site.protectedKnot(0,i));
            raised+=v.ground>u.ground;
        }
    }
    check(raised>0);
    Box first=Outcrop::cell({-105.77,-4.32,629.25},.5);
    auto before=site.checkpoint();
    check(!old.carve(old.generation(),first));
    check(!site.carve(site.generation()+1,first));
    check(!site.carve(site.generation(),Outcrop::cell({-106,-.5,629},.5)));
    check(!site.carve(site.generation(),Outcrop::cell(first.lo,1./256)));
    check(!site.carve(site.generation(),Outcrop::cell(first.lo,1.)));
    auto skew=first;skew.lo.y+=.01;skew.hi.y+=.01;
    check(!site.carve(site.generation(),skew) && site.checkpoint()==before);
    auto base=site.retained(0);
    auto generation=site.generation();
    check(site.carve(generation,first));
    auto cut=site.checkpoint();
    check(!site.mend(generation) && !site.carve(site.generation(),first));
    check(!site.carve(site.generation(),Outcrop::cell({-105.77,-4.32,629.4},.125)));
    check(cut==site.checkpoint() && cut.size()==before.size()+8);
    auto &chips=site.chips();
    check(std::abs(chips[unsigned(Rock::sandstone)].volume-.012393734)<1e-9);
    check(std::abs(chips[unsigned(Rock::shale)].volume-.072740958)<1e-9);
    auto after=site.retained(0);
    for(unsigned i=1;i<chips.size();++i) {
        check(std::abs(base[i].volume-after[i].volume-chips[i].volume)<1.e-9);
        check(std::abs(base[i].mass-after[i].mass-chips[i].mass)<1.e-6);
        check(std::abs(base[i].energy-after[i].energy-chips[i].energy)<.1);
    }
    check(site.receipt().volume==0 && site.regions[0].cuts().empty());
    check(site.excavate(site.generation(),{}));
    check(site.carve(site.generation(),Outcrop::cell({-105.77,-4.32,629.5},.125)));
    auto both=site.checkpoint();
    auto back=BasinSite::restore(g,both,true);
    check(back.open() && back.checkpoint()==both && back.scars()==site.scars());
    check(Strata::total(back.chips()).mass==Strata::total(chips).mass);
    // Reseal damaged records to exercise semantic validation.
    for(unsigned pos:{4,20,24,28,32,36}) {
        records::Writer data;
        data.data.assign(both.begin(),both.end()-4);
        if(pos==32)std::copy_n(data.data.begin()+24,4,data.data.begin()+32);
        else if(pos==24)data.data[pos]^=1; // shift X off its half-metre grid
        else data.data[pos]=pos==28?255:0;
        records::seal(data);
        invalid([&]{BasinSite::restore(g,data.data);});
    }
    auto snapshot=BasinRead(site);
    Vec p{-105.77,-4.32,629.52};
    check(site.mend(site.generation()) && site.sample(p)==Rock::shale);
    snapshot.admit(g,1);
    check(snapshot.sample(p)==Rock::unknown);
    snapshot.admit(g,0);
    check(snapshot.sample(p)==Rock::air);
    snapshot.retire(0);
    check(snapshot.sample(p)==Rock::unknown);
    snapshot.admit(g,0);
    check(snapshot.sample(p)==Rock::air);
}

void play() {
    Terrain t;
    Walker w;
    t.visit(w,49);
    std::vector<uint32_t> gpu(Terrain::districtWords);
    auto flush=[&]() {
        size_t size=0;
        packBasin(t,[&](unsigned offset,auto words){
            size+=words.size_bytes();
            std::copy(words.begin(),words.end(),gpu.begin()+offset);
        });
        check(std::equal(t.basinWords.begin(),t.basinWords.end(),gpu.begin()));
        t.fullBasin=t.dirtyChips=false;
        return size;
    };
    auto bytes=flush();
    auto pristine=t.basinWords;
    auto a=t.aimedCell(w,t.target(w));
    check(a && a->lo==Vec{-106,-4.5625,629});
    for(unsigned i=1;i<=3;++i) {
        t.excavate(w);
        t.retireDistantBasin({0,0,0});
        check(t.basin() && t.dirtyChips && flush()==32+16*i);
        check(std::abs(t.target(w)->metres+w.eye.z-(629+.5*i))<1e-8);
    }
    // No solid interface between adjacent cuts. The floor, ceiling and
    // far wall remain pickable from inside the connected recess.
    auto eye=w.eye;w.eye.z=630.25;
    check(t.materialAt(w.eye)==Rock::air && t.target(w)->kind==Rock::shale);
    check(std::abs(t.target(w)->metres-.25)<1e-8);
    w.pitch=1.48;
    check(t.target(w)->kind==Rock::shale);
    w.pitch=-1.48;
    check(t.target(w)->kind==Rock::sandstone);
    w.pitch=0;
    t.replace(w);
    check(t.basin()->scars().size()==3);
    t.lantern=w.eye;
    w.eye=eye;
    t.replace(w);
    check(t.basin()->scars().size()==3 && !t.dirtyChips);
    t.lantern.reset();
    t.toggleSection(w);
    check(t.section && w.eye.z==630.25);
    t.toggleSection(w);
    check(!t.section && w.eye==eye);
    auto image=t.basinWords;
    auto save=t.checkpoint(w);
    t.retireDistantBasin({0,0,0});
    check(!t.basin() && t.materialAt({eye.x,eye.y,630.25})==Rock::unknown);
    check(t.checkpoint(w)==save);
    t.visit(w,49);
    check(flush()==bytes+48 && t.basinWords==image && t.checkpoint(w)==save);
    while(!t.basin()->scars().empty())t.replace(w);
    check(flush()==32 && pristine==t.basinWords);
    t.visit(w,52);
    t.chiselLevel=6;
    for(int i=0;i<3;++i)t.excavate(w);
    check(t.basin()->scars().size()==3 && flush()==80);
    auto fine=t.checkpoint(w);
    auto loaded=Terrain::restore(fine,w);
    check(loaded.chiselSize()==Outcrop::fine && loaded.checkpoint(w)==fine);
    packBasin(loaded,[](unsigned,auto){});
    check(loaded.basinWords==t.basinWords);
    auto wall=t.target(w)->metres;
    check(wall>.07 && wall<.11);
    t.move(w,1,0,0,wall-.001);
    auto inside=w.eye;
    t.move(w,1,0,0,.002);
    check(w.eye==inside && t.materialAt(w.eye)==Rock::air);
}
}
int main() {ownership();play();}
