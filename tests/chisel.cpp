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
    BasinSite site(g,BasinSite::Recipe::outcrop),old(g,BasinSite::Recipe::joined);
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
    check(t.basin()->scars().size()==3 && t.basin()->supportCount()==1 && flush()==48);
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

void overlappingSurvey() {
    Terrain t,one;
    Walker w;
    t.visit(w,49);
    t.chiselLevel=1;
    t.excavate(w);
    auto &s=*t.basin();
    auto first=Strata::total(s.chips());
    auto firstSupport=s.support();
    check(s.overlapping() && s.scars().size()==1 && first.volume>0);
    t.chiselLevel=0;
    auto outer=t.aimedCell(w,t.target(w)).value();
    auto next=s.preview(outer).value();
    t.excavate(w);
    one.excavate(w);
    auto project=[](Terrain &terrain) {
        packBasin(terrain,[](unsigned,auto){});
        terrain.fullBasin=terrain.dirtyChips=false;
        return terrain.basinWords;
    };
    check(s.scars().size()==2 && s.supportCount()==1);
    check(s.support()==one.basin()->support() && project(t)==project(one));
    check(Strata::total(s.lastReceipt()).volume==Strata::total(next.ledger).volume);
    check(std::abs(Strata::total(s.chips()).volume-Strata::total(one.basin()->chips()).volume)<1e-12);
    auto large=t.basinWords;
    t.centeredChisel=true;
    auto cross=t.aimedCell(w,t.target(w)).value();
    check(Outcrop::overlap(outer,cross) && cross.lo.z==629.25);
    t.excavate(w);
    auto edited=project(t);
    check(edited!=large && s.scars().size()==3);
    auto image=t.checkpoint(w);
    auto last=Strata::total(s.lastReceipt());
    auto support=s.support();
    t.toggleSection(w);
    check(t.section && t.sideSlice);
    auto origin=w.eye;
    t.move(w,0,1,0,.1);
    check(w.eye.z>origin.z && w.eye.x==origin.x);
    t.toggleSection(w);
    check(t.checkpoint(w)==image);
    t.retireDistantBasin({0,0,0});
    check(!t.basin() && t.checkpoint(w)==image);
    t.visit(w,49);
    check(project(t)==edited && t.basin()->support()==support);
    Walker camera;
    auto loaded=Terrain::restore(image,camera);
    check(loaded.centeredChisel && loaded.checkpoint(camera)==image && project(loaded)==edited);
    check(Strata::total(loaded.basin()->lastReceipt()).mass==last.mass);
    loaded.replace(camera);
    check(project(loaded)==large);
    // A light in newly removed material must block undo. An observer or
    // light in the earlier cut still has air after the larger cut returns.
    camera.eye.z=629.20;
    check(loaded.materialAt(camera.eye)==Rock::air);
    loaded.lantern=camera.eye+Vec{0,0,.1};
    loaded.replace(camera);
    check(loaded.basin()->scars().size()==2 && !loaded.dirtyChips);
    loaded.lantern=camera.eye;
    loaded.replace(camera);
    check(loaded.basin()->scars().size()==1 && loaded.basin()->support()==firstSupport);
    check(Strata::total(loaded.basin()->chips()).volume==first.volume);
    check(loaded.materialAt(camera.eye)==Rock::air && loaded.materialAt(camera.eye+Vec{0,0,.1})==Rock::shale);
    check(std::abs(loaded.target(camera)->metres-.05)<1.e-9);
    loaded.lantern.reset();
    loaded.replace(camera);
    check(loaded.basin()->scars().size()==1);
    // Prior V5 surveys retain disjoint-only tools on both sides of reload.
    Terrain old(true,true,BasinSite::Recipe::outcrop);
    old.visit(w,49);
    old.chiselLevel=1;old.excavate(w);
    auto v5=old.checkpoint(w);
    auto prior=Terrain::restore(v5,w);
    prior.chiselLevel=0;prior.excavate(w);
    check(!prior.basin()->overlapping() && prior.checkpoint(w)==v5);
}

void wedgeSurvey() {
    auto project=[](Terrain &t) {
        packBasin(t,[](unsigned,auto){});
        t.fullBasin=t.dirtyChips=false;
        return t.basinWords;
    };
    Strata::Ledger totals{};
    std::vector<Box> control;
    for(bool startWedge:{false,true}) {
        Terrain t;
        Walker w;
        t.visit(w,49);
        auto &s=*t.basin();
        auto base=project(t);
        auto carve=[&](bool wedge) {
            t.wedgeChisel=wedge;
            t.chiselLevel=wedge?0:1;
            auto box=t.aimedCell(w,t.target(w)).value();
            auto expected=s.preview(box,wedge).value().ledger;
            t.excavate(w);
            check(t.dirtyChips && s.wedgeAt(s.scars().size()-1)==wedge);
            check(Strata::total(expected).mass==Strata::total(s.lastReceipt()).mass);
        };
        carve(startWedge);
        auto first=project(t);
        double mass=Strata::total(s.chips()).mass;
        if(startWedge) {
            // Head-on, the first solid point lies on the rising diagonal.
            auto toSlope=629+(w.eye.y+4.5625)-w.eye.z;
            check(std::abs(t.target(w)->metres-toSlope)<1.e-10);
            Walker walking=w;
            t.move(walking,1,0,0,toSlope-.001);
            auto inside=walking.eye;
            check(std::abs(inside.z-w.eye.z-toSlope+.001)<1.e-10);
            t.move(walking,1,0,0,.002);
            check(walking.eye==inside && t.materialAt(inside)==Rock::air);
            t.toggleSection(walking);
            t.replace(walking);
            check(s.scars().size()==1);
            t.toggleSection(walking);
            check(walking.eye==inside);
            // A repeated grid stroke has no new material.
            t.excavate(w);
            check(!t.dirtyChips && s.scars().size()==1);
        }
        carve(!startWedge);
        auto second=project(t);
        check(s.scars().size()==2 && s.supportCount()==3);
        if(startWedge) {
            check(control[0]==s.scars()[1] && control[1]==s.scars()[0]);
            for(size_t i=1;i<totals.size();++i)
                check(std::abs(totals[i].volume-s.chips()[i].volume)<1.e-13);
        } else {totals=s.chips();control=s.scars();}
        auto save=t.checkpoint(w);
        t.toggleSection(w);
        check(t.sideSlice && w.eye==(s.scars().back().lo+s.scars().back().hi)*.5);
        t.toggleSection(w);
        check(t.checkpoint(w)==save);
        t.retireDistantBasin({0,0,0});
        check(!t.basin() && t.checkpoint(w)==save);
        t.visit(w,49);
        check(project(t)==second);
        auto loaded=Terrain::restore(save,w);
        check(loaded.wedgeChisel!=startWedge && loaded.checkpoint(w)==save && project(loaded)==second);
        loaded.replace(w);
        check(project(loaded)==first && Strata::total(loaded.basin()->chips()).mass==mass);
        loaded.replace(w);
        check(project(loaded)==base);
    }
    // The box and ramp share bounds. The upper half stays empty when
    // undo restores just the newly removed rock beneath the ramp.
    Terrain hollow;
    Walker w;
    hollow.visit(w,49);
    Box b=Outcrop::cell({-105.75,-7.5,630.25},.5);
    auto floor=b.lo.y+.25;
    Vec above{-105.75,floor+.125,630.25},below{-105.75,floor-.125,630.25};
    check(hollow.carve(b,true) && hollow.carve(b,false));
    hollow.lantern=below;
    hollow.replace(w);
    check(hollow.basin()->scars().size()==2);
    hollow.lantern=above;
    hollow.replace(w);
    check(hollow.basin()->scars().size()==1 && hollow.materialAt(above)==Rock::air &&
          Geology::solid(hollow.materialAt(below)));
    // Parallel rays just inside the cavity reach the far side, with no
    // second contact on the diagonal. The plane itself belongs to air.
    auto rock=[&](Vec p){return Geology::solid(hollow.materialAt(p));};
    for(double dy:{0.,.03125}) {
        auto hit=Outcrop::first(hollow.basin()->voids(),{above.x,floor+dy,above.z},{1,0,0},2.,rock);
        check(hit && *hit==.25);
    }
    // Open a shaft above the wedge. Ground following must find the
    // actual inclined floor rather than the bottom of the tool bounds.
    for(auto y=b.hi.y;y<-.0625;y+=.5) {
        Box next=Outcrop::cell({above.x,y,above.z},.5);
        if(hollow.basin()->preview(next))check(hollow.carve(next,false));
    }
    hollow.follow=true;
    w.eye={above.x,floor+2.4,above.z};
    hollow.move(w,1,0,0,.1);
    for(int i=0;i<80;++i)hollow.move(w,0,0,0,0);
    check(std::abs(w.eye.z-above.z-.1)<1.e-10 && std::abs(w.eye.y-floor-2.5)<1.e-8);
    Terrain old(true,true,BasinSite::Recipe::overlapping);
    old.visit(w,49);
    old.excavate(w);
    auto prior=old.checkpoint(w);
    auto legacy=Terrain::restore(prior,w);
    check(!legacy.basin()->wedges() && !legacy.carve(b,true) && legacy.checkpoint(w)==prior);
}
}
void chamberSurvey() {
    Terrain terrain;
    Walker w;
    using C=formations::Chamber;
    terrain.visitChamber(w);
    auto &t=terrain;
    check(t.chamberView(w.eye) && t.section && !t.sideSlice && !t.survey->reading->path.connected);
    auto count=t.basin()->scars().size();
    t.replace(w);
    check(count==t.basin()->scars().size());
    t.excavate(w);
    check(t.survey->reading->area==.125 && t.survey->reading->below==.03125);
    auto saved=t.checkpoint(w);
    t.centreChamber(w,true);
    t.wedgeChisel=false;
    t.excavate(w);
    check(t.survey->reading->area==.25 && t.survey->reading->below==.125);
    t.toggleSection(w);
    check(C::room.contains(w.eye));
    t.move(w,1,0,0,1.8);
    check(C::tool.contains(w.eye));
    t.toggleSection(w);
    t.replace(w);
    check(t.survey->reading->area==.125);
    t.replace(w); // cannot bury the previous 3D camera
    check(t.survey->reading->area==.125);
    t.toggleSection(w);
    t.move(w,-1,0,0,1.);
    t.replace(w);
    check(!t.survey->reading->path.connected);
    auto back=Terrain::restore(saved,w);
    back.visitChamber(w);
    check(back.survey->reading->area==.125 && back.basin()->scars().size()==count+1);
    back.visit(w,49);
    check(!back.survey && !back.chamberView(w.eye));
    Terrain conflict;
    check(conflict.carve(C::tool,true));
    conflict.visitChamber(w);
    check(!conflict.survey && conflict.basin()->scars().size()==1);
}
int main() {ownership();play();overlappingSurvey();wedgeSurvey();chamberSurvey();}
