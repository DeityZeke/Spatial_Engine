#include "terrain.hpp"
#include "sun_bounds.hpp"
#include "water_view.hpp"
#include "strata_view.hpp"
#include "basin_view.hpp"
#include "../examples/twin_pools.hpp"
#include <bit>
#include <chrono>
#include <filesystem>
#include <source_location>
#include <thread>
#include <string>
using namespace clearing;

namespace {
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("terrain view test at "+std::to_string(at.line()));
}
// Compare every admitted word, including any publication with only a
// partial Y update, against the blocking path. Poll on a stationary eye to
// exercise successful forecasts without requiring a particular thread speed.
void movingWindow() {
    Terrain::Stream stream;
    Terrain live,reference;
    auto match=[&](Vec eye) {
        auto ids=live.prepareMoving(eye,stream);
        check(ids==reference.prepare(eye));
        check(stream.arrivals.queued<=Terrain::Stream::limit && stream.arrivals.pending<=Terrain::Stream::limit);
        for(auto id:ids) {
            auto &a=live.page(id),&b=reference.page(id);
            check(a.x==b.x && a.z==b.z && a.low==b.low && a.changed==b.changed &&
                  a.ready==b.ready && a.dirty==b.dirty && a.words==b.words);
        }
        return stream.arrivals;
    };
    auto settle=[&](Vec eye) {
        auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(10);
        while(stream.arrivals.pending) {
            check(std::chrono::steady_clock::now()<deadline);
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            match(eye);
        }
    };
    match({-6,42,-12});
    check(match({-3,42,-12}).queued==16);
    settle({-3,42,-12});
    check(match({.5,42,-12}).used==16);
    settle({.5,42,-12});
    auto reverse=match({.25,42,-14});
    check(reverse.discarded==16 && reverse.queued==31);
    settle({.25,42,-14});
    check(match({-1,42,-17}).used==31);
    settle({-1,42,-17});
    // Same modulo slots, wrong absolute positions.
    check(!match({-1+128,42,-25}).used);
    match({126,42,-25});
    settle({126,42,-25});
    check(!match({119,159,-25}).used);

    // Do not depend on whether a worker beats a rapid reversal.
    for(int i=0;i<12;++i)match({i%2?129.:125.,159,-25});
    settle({129,159,-25});
    Walker w,control;
    live.visit(w,7);reference.visit(control,7);
    match({-271,52,-15});
    check(match({-269,52,-15}).queued==16);
    settle({-269,52,-15});
    live.excavate(w);reference.excavate(control);
    check(live.removed().size()==1);
    auto edited=match({-263,52,-15});
    check(edited.used==15 && edited.missed==1);
    check(live.resident({-206,52,-15})==Rock::air);
    live.replace(w);reference.replace(control);
    match({-263,52,-15});
    check(live.checkpoint(w)==reference.checkpoint(control));

    // A replacement may put a different geology behind the same eye.
    settle({-263,52,-15});
    live=Terrain{};
    live.populate(true,true,3701,true,Uplands::Recipe::wild,Geology::Layout::riverlands);
    reference=live;
    auto rebound=match({-255,52,-15});
    check(!rebound.used && rebound.missed==Terrain::slots && rebound.discarded==16);
}
void verifySun(std::span<const uint32_t> atlas) {
    auto bounds=SunBounds::build(atlas);
    check(bounds.size()==250000);
    auto station=[&](int x,int z){return std::bit_cast<float>(atlas[2*(x+z*1001)]);};
    unsigned clear=0,live=0;
    for(int z=0;z<500;z+=3)for(int x=0;x<500;x+=3) {
        float y=std::bit_cast<float>(bounds[x+z*500]);
        if(y>1.e10f){++live;continue;}
        for(float dz:{0.f,3.19f,7.999f})for(float dx:{0.f,5.67f,7.999f}) {
            float px=8*x-2000+dx,pz=8*z-2000+dz;
            check(px<=1260);
            for(float a=15;a<520;a*=1.23f) {
                float q=px-a*.8f,r=pz+a*.317f;
                check(q<320 || r<384 || q>=1856 || r>=1920);
                float u=std::clamp((q-.5f)*.25f+500,0.f,999.999f);
                float v=std::clamp((r-.5f)*.25f+500,0.f,999.999f);
                int i=int(u),j=int(v);
                auto row=[&](int b){return std::lerp(station(i,b),station(i+1,b),u-i);};
                float h=std::lerp(row(j),row(j+1),v-j);
                check((y+a*.51f-h)/a>=.064f);
            }
        }
        clear+=station(2*x,2*z)>=y;
    }
    check(clear>1000 && live>1000);
}
void reliefAtlas() {
    Geology land(Terrain::side,384,Geology::defaultSeed,3701,true,Geology::Layout::riverlands);
    auto atlas=Terrain::atlas(land);
    static_assert(Terrain::mapSize==1001);
    check(atlas.size()==Terrain::mapWords);
    verifySun(atlas);
    // Recompute every station directly, including the clipped outer edge.
    for(int z=0;z<=1000;++z)for(int x=0;x<=1000;++x) {
        auto c=land.column(std::min(1999,4*x-2000),std::min(1999,4*z-2000));
        auto k=2*(x+1001*z);
        auto [a,b]=c.upperGap();
        check(atlas[k]==std::bit_cast<uint32_t>(float(c.elevation)));
        check(atlas[k+1]==(unsigned(land.sample(c,c.top-1))|
              ((unsigned(a)&4095u)<<4)|((unsigned(b)&4095u)<<16)|(c.district<<28)));
    }
}
// Replay the exact partial upload spans on a different buffer, then
// compare every physical word to a separately admitted full window.
void streaming() {
    Terrain t;
    std::vector<uint32_t> published(Terrain::slots*Terrain::pageWords);
    auto publish=[&](Vec eye){
        size_t bytes=0;
        std::optional<std::pair<int,int>> previous;
        for(unsigned id:t.prepare(eye)) {
            auto &p=t.page(id);
            auto origin=std::pair{p.z,p.x};
            check(!previous || *previous<origin);
            previous=origin;
            p.ranges([&](unsigned offset,auto words){
                check(offset+words.size()<=Terrain::pageWords);
                bytes+=words.size_bytes();
                std::copy(words.begin(),words.end(),published.begin()+id*Terrain::pageWords+offset);
            });
        }
        for(unsigned id=0;id<Terrain::slots;id++) {
            auto &p=t.page(id);
            check(std::equal(p.words.begin(),p.words.end(),published.begin()+id*Terrain::pageWords));
            check(p.low==t.floorY() && p.low<=eye.y-64 && p.low+Terrain::height>=eye.y+64);
            for(int y=p.low;y<p.low+Terrain::height;y+=13)
                check(t.resident({p.x,y,p.z})==t.world().sample(p.x,y,p.z));
        }
        return bytes;
    };
    check(publish({0,0,0})==published.size()*4);
    check(publish({64,0,0})==published.size()*2);
    check(publish({0,0,0})==published.size()*2);
    check(!publish({0,0,0}));
    check(publish({0,32,0})==Terrain::slots*Terrain::slabWords*4);
    check(publish({0,31,0})==0);
    check(publish({0,-1,0})==Terrain::slots*Terrain::slabWords*4);
    for(Vec eye:{Vec{8,-59,-8},{17,-178,15},{-20,-337,-8},{8,-239,3},{107,72,64},{0,550,0}}) {
        publish(eye);
        Terrain fresh;
        fresh.prepare({eye.x,double(t.floorY()+96),eye.z});
        for(unsigned i=0;i<Terrain::slots;i++)check(t.page(i).words==fresh.page(i).words);
    }
    Walker w;
    t.visit(w,7);
    check(t.exact && t.inspectRim(w));
    auto rim=t.target(w);
    check(rim && rim->cell==Terrain::Cell{-206,52,-15});
    t.excavate(w);
    check(Terrace::inspect(t.world(),-211,-16).result==Terrace::Result::lower);
    Walker restored;
    auto again=Terrain::restore(t.checkpoint(w),restored);
    check(again.inspectRim(restored));
    again.visit(restored,8);
    check(!again.exact);
    t.replace(w);
    check(Terrace::inspect(t.world(),-211,-16).interior.size()==12);
    t.visit(w,4);publish(w.eye);
    auto c=t.target(w).value().cell;
    t.excavate(w);
    check(t.resident(c)==Rock::unknown);
    check(publish(w.eye)==Terrain::slabWords*4 && t.resident(c)==Rock::air);
    t.replace(w);
    check(publish(w.eye)==Terrain::slabWords*4 && t.resident(c)==Rock::copper);
}
void basinSurvey() {
    Terrain t;
    Walker w;
    auto publish=[&](Terrain &site) {
        size_t bytes=0;
        packBasin(site,[&](unsigned offset,auto words) {
            check(offset+words.size()<=Terrain::districtWords);
            bytes+=words.size_bytes();
        });
        site.fullBasin=site.dirtyProfile=false;
        site.dirtyBasin={};
        return bytes;
    };
    auto n=publish(t);
    check(n>0 && n==t.basinWords.size()*4 && !publish(t));
    auto clean=t.basinWords;
    for(unsigned i=30;i<=39;++i) {
        t.visit(w,i);
        check(t.materialAt(w.eye)==Rock::air);
    }
    auto original=t.formation()->checkpoint();
    // The seam uses contributions from both sides, even on a local cut.
    auto floor=t.basin()->regions[0].column(-70,671.5)->height();
    w={{-70,floor+1.4,671.5},0,-1.48};
    auto edge=t.target(w);
    check(edge && edge->shaped && edge->region==0);
    t.excavate(w);
    check(publish(t)==324);
    auto adjacent=t.basinWords;
    t.fullBasin=true;
    check(publish(t)==n && t.basinWords==adjacent);
    t.replace(w);
    check(publish(t)==324 && t.basinWords==clean);
    for(unsigned i:{0u,1u}) {
        t.visit(w,32+i);
        auto hit=t.target(w);
        check(hit && hit->region==int(i) && hit->shaped);
        auto untouched=t.basin()->regions[1-i].checkpoint();
        t.excavate(w);
        check(t.basin()->regions[i].cuts().size()==1 && t.basin()->regions[1-i].checkpoint()==untouched);
        check(publish(t)==324 && t.basinWords!=clean);
        auto local=t.basinWords;
        t.fullBasin=true;
        check(publish(t)==n && t.basinWords==local);
    }
    auto walk=[&](int count,double sign=1.){
        t.follow=true;
        for(int i=0;i<count;++i){
            auto previous=w.eye;
            t.move(w,sign,0,0,.1);
            check(t.materialAt(w.eye)==Rock::air && t.materialAt((previous+w.eye)*.5)==Rock::air);
        }
    };
    t.visit(w,30);
    walk(800);
    check(std::abs(w.eye.z-712)<.001 && w.eye.y< -6);
    walk(800,-1);
    check(std::abs(w.eye.z-632)<.001);
    t.visit(w,35);
    auto hit=t.target(w);
    check(hit && hit->passage && hit->kind==Rock::sandstone);
    walk(120);
    check(w.eye.x<=-97 && w.eye.x> -97.2);
    t.visit(w,35);
    t.excavate(w);
    check(t.basin()->open() && !t.target(w) && !publish(t));
    walk(70);
    check(std::abs(w.eye.x+96)<.001);
    t.replace(w);
    check(t.basin()->open());
    auto bytes=t.checkpoint(w);
    Walker loaded;
    auto copy=Terrain::restore(bytes,loaded);
    check(copy.checkpoint(loaded)==bytes && copy.basin()->open());
    check(publish(copy)==n && copy.basinWords==t.basinWords);
    walk(160);
    check(std::abs(w.eye.x+80)<.001);
    t.replace(w);
    check(!t.basin()->open() && t.materialAt(loaded.eye)==Rock::sandstone);
    for(unsigned i:{1u,0u}) {
        t.visit(w,32+i);
        t.replace(w);
        check(t.basin()->regions[i].cuts().empty());
    }
    check(publish(t)==648 && t.basinWords==clean);
    check(t.formation()->checkpoint()==original && !t.world().count());
    // Old SRV4 retains the old lake and a standalone causeway.
    Terrain old(true,false);
    old.visit(w,9);
    auto prior=old.checkpoint(w);
    auto legacy=Terrain::restore(prior,loaded);
    check(!legacy.basin() && legacy.formation() && legacy.checkpoint(loaded)==prior);
    // A damaged participant cannot be made valid by resealing SRV5.
    records::Writer spoof;
    spoof.data.assign(bytes.begin(),bytes.end()-4);
    spoof.data[26]^=1;
    records::seal(spoof);
    loaded=w;
    bool bad=false;
    try{copy=Terrain::restore(spoof.data,loaded);}catch(const std::invalid_argument &){bad=true;}
    check(bad && loaded.eye==w.eye && copy.basin()->open());
}
void eastMesa() {
    using Recipe=formations::BasinSite::Recipe;
    auto publish=[](Terrain &s) {
        size_t bytes=0;
        packBasin(s,[&](unsigned,auto range){bytes+=range.size_bytes();});
        s.dirtyBasin={};s.fullBasin=s.dirtyProfile=false;
        return bytes;
    };
    std::vector<uint32_t> prior;
    for(auto recipe:{Recipe::original,Recipe::vault,Recipe::fitted,Recipe::joined})
    for(int editPose:{43,45}) {
        Terrain t(true,true,recipe);
        Walker w;
        for(int pose=41;pose<=48;++pose) {
            t.visit(w,pose);
            check(t.materialAt(w.eye)==Rock::air);
        }
        t.visit(w,35);
        t.excavate(w);
        check(t.wallOpen());
        auto other=t.basin()->regions[1].checkpoint();
        auto full=publish(t);
        auto baseline=t.basinWords;
        if(recipe==Recipe::fitted)prior=baseline;
        if(recipe==Recipe::joined) {
            check(prior.size()==baseline.size() && prior!=baseline);
            for(size_t k=0;k<prior.size();++k)if(prior[k]!=baseline[k]) {
                check(k>=128);
                size_t first=k-(k-128)%9;
                auto x=std::bit_cast<float>(baseline[first]),z=std::bit_cast<float>(baseline[first+1]);
                check(x>=-87 && x<=-79 && z>=643 && z<=652);
            }
        }
        t.visit(w,editPose);
        auto hit=t.target(w);
        check(hit && hit->region==0 && hit->shaped);
        auto original=t.basin()->retained(0);
        auto eye=w.eye;
        auto &s=t.basin()->regions[0];
        unsigned knot=hit->shaped->knot;
        auto &l=s.layout();
        auto old=l.nodes[knot].ground;
        Vec below{l.stationX(knot),old-.3,l.z[knot/l.x.size()]};
        check(Geology::solid(t.materialAt(below)));
        t.excavate(w);
        check(s.cuts().size()==1 && t.materialAt(below)==Rock::air);
        check(publish(t)==324 && baseline!=t.basinWords);
        auto after=t.basin()->retained(0);
        for(unsigned k=1;k<after.size();++k)
            check(std::abs(original[k].volume-after[k].volume-s.stock()[k].volume)<1.e-7);
        auto edited=t.basinWords;
        t.fullBasin=true;
        check(publish(t)==full && t.basinWords==edited);
        auto save=t.checkpoint(w);
        auto snapshot=formations::BasinRead(*t.basin());
        t.retireDistantBasin({0,50,0});
        check(!t.basin() && t.materialAt(below)==Rock::unknown && t.checkpoint(w)==save);
        t.visit(w,editPose);
        check(publish(t)==full && t.basinWords==edited && t.checkpoint(w)==save);
        auto otherRun=Terrain::restore(save,w);
        check(w.eye==eye && otherRun.wallOpen() && otherRun.basin()->fitted()==(recipe>=Recipe::fitted));
        check(otherRun.basin()->joined()==(recipe==Recipe::joined));
        check(otherRun.checkpoint(w)==save && publish(otherRun)==full && otherRun.basinWords==edited);
        otherRun.lantern=below;
        otherRun.replace(w);
        check(otherRun.materialAt(below)==Rock::air && !publish(otherRun));
        otherRun.lantern.reset();
        otherRun.replace(w);
        check(publish(otherRun)==324 && otherRun.basinWords==baseline);
        check(otherRun.basin()->regions[1].checkpoint()==other && Geology::solid(otherRun.materialAt(below)));
        snapshot.admit(otherRun.world(),0);
        check(snapshot.sample(below)==Rock::air);
    }
}
void variableWall() {
    Terrain t;
    Walker w;
    auto sync=[](Terrain &s) {
        size_t bytes=0;
        packBasin(s,[&](unsigned,auto range){bytes+=range.size_bytes();});
        s.dirtyBasin={};
        s.fullBasin=s.dirtyProfile=false;
        return bytes;
    };
    auto n=sync(t);
    auto clean=t.basinWords;
    // Both chart projections have to agree on position, material tags
    // and quantized lighting normals at every shared station.
    auto seam=[&] {
        auto &a=t.basin()->regions[0],&b=t.basin()->regions[1];
        auto side=[](const Strata &s,const Strata &other) {
            std::vector<uint32_t> words(9*s.layout().nodes.size());
            packChartRegion(s,{},words,[](auto,auto){},&other);
            return words;
        };
        auto left=side(a,b),right=side(b,a);
        check(std::equal(left.end()-9*a.layout().x.size(),left.end(),right.begin()));
    };
    seam();
    for(double z:{671.5,672.5}) {
        auto h=t.basin()->regions[z<672?0:1].column(-70,z)->height();
        w={{-70,h+1.4,z},0,-1.48};
        t.excavate(w);
    }
    check(t.fullBasin && sync(t)==n && t.basinWords!=clean);
    seam();
    t.visit(w,40);
    auto before=t.hollowMeasure().value();
    check(std::abs(before.volume-59.6322169309)<1e-8);
    t.excavate(w);
    auto pit=t.hollowMeasure().value();
    check(pit.spill==before.spill && std::abs(pit.volume-before.volume-.3125)<1e-9);
    check(sync(t)==324);
    t.visit(w,35);
    auto closed=t.checkpoint(w);
    using A=Terrain::Adjust;
    for(auto a:{A::narrower,A::narrower,A::lower,A::lower,A::sill,A::sill,A::sill,A::crown})t.adjust(a);
    check(t.checkpoint(w)==closed);
    check(sync(t)==128);
    w.eye.z+=.5;
    auto plan=t.aimedCut(w,t.target(w));
    check(plan && *plan==formations::BasinCut{10,14,3,4,true});
    t.excavate(w);
    check(t.basin()->open() && t.tool()==plan && sync(t)==128);
    auto opened=t.basinWords;
    t.fullBasin=true;
    check(sync(t)==n && t.basinWords==opened);
    auto saved=t.checkpoint(w);
    t.adjust(A::sill);
    check(t.tool()==plan && t.checkpoint(w)==saved);
    t.follow=true;
    auto walk=[&](int count) {
        for(int i=0;i<count;++i) {
            auto prev=w.eye;
            t.move(w,1,0,0,.1);
            check(t.materialAt(w.eye)==Rock::air && t.materialAt((prev+w.eye)*.5)==Rock::air);
        }
    };
    walk(70);
    check(std::abs(w.eye.x+96)<1e-7 && w.eye.y>2.9);
    t.lantern=w.eye;
    walk(65);
    t.replace(w);
    check(t.basin()->open());
    t.lantern.reset();
    t.replace(w);
    check(!t.basin()->open() && sync(t)==128);
    t=Terrain::restore(saved,w);
    check(t.tool()==plan && sync(t)==n && t.basinWords==opened);
    auto bytes=t.storageBytes();
    Vec missing{-96,2,672};
    t.retireDistantBasin(w.eye);
    check(t.basin() && t.materialAt(missing)==Rock::air);
    t.visit(w,1);
    auto away=t.checkpoint(w);
    t.retireDistantBasin(w.eye);
    check(t.hasBasin() && !t.basin() && t.storageBytes()+2000000<bytes);
    check(t.checkpoint(w)==away && t.materialAt(missing)==Rock::unknown && !t.target({missing,0,0}));
    t.visit(w,35);
    check(t.basin() && t.wallOpen() && t.tool()==plan && sync(t)==n && t.basinWords==opened);
    check(t.hollowMeasure()->volume==pit.volume);
    t.retireDistantBasin({0,1,0});
    t.prepare({-96,4,490});
    check(t.basin() && t.wallOpen() && t.materialAt(missing)==Rock::air);
}
void shapedSurvey() {
    Terrain t(true,false); // SRV4 control includes an ordinary GEO1 lake viewpoint.
    Walker w;
    for(unsigned pose=20;pose<28;++pose) {
        t.visit(w,pose);
        check(t.materialAt(w.eye)==Rock::air);
    }
    t.visit(w,20);
    t.follow=true;
    for(int dir:{1,-1}) {
        for(int i=0;i<435;++i) {
            auto previous=w.eye;
            t.move(w,dir,0,0,.1);
            auto p=t.renderEye(previous,w.eye,.5);
            check(t.materialAt(p)==Rock::air && t.materialAt(w.eye)==Rock::air);
            check(std::abs(previous.y-w.eye.y)<.09501 && w.eye.y< -5.);
        }
        check(std::abs(w.eye.z-(dir>0?597.:553.5))<1.e-6);
    }
    t.visit(w,22);
    t.prepare(w.eye);
    check(t.resident({-96,-10,560})==Rock::unknown);
    auto before=packChart(*t.formation());
    check(before.size()<=Terrain::strataWords);
    auto hit=t.target(w).value();
    check(hit.shaped && hit.shaped->face.part==Strata::floor);
    auto p=w.eye+w.forward()*hit.metres;
    check(t.materialAt(p+Vec{0,.001,0})==Rock::air);
    check(t.materialAt(p-Vec{0,.001,0})==hit.kind);
    t.flatFacets=true;
    t.strataDirty=false;
    auto ground=t.world().checkpoint();
    t.excavate(w);
    check(t.target(w)->metres>hit.metres && t.world().checkpoint()==ground);
    auto packed=packChart(*t.formation());
    auto replay=before;
    size_t bytesChanged=0;
    packChartRegion(*t.formation(),t.editedKnot,replay,[&](unsigned,auto range){bytesChanged+=range.size_bytes();});
    check(bytesChanged==324 && replay==packed);
    unsigned changed=0;
    for(size_t i=0;i<packed.size();++i)changed+=before[i]!=packed[i];
    check(changed>0 && changed<=9*9);
    auto displaced=p-Vec{0,.01,0};
    check(t.materialAt(displaced)==Rock::air);
    t.lantern=displaced;
    t.replace(w);
    check(t.formation()->cuts().size()==1);
    t.lantern.reset();
    auto bytes=t.checkpoint(w);
    Walker loaded;
    auto resumed=Terrain::restore(bytes,loaded);
    check(resumed.checkpoint(loaded)==bytes && packChart(*resumed.formation())==packed);
    resumed.replace(loaded);
    check(packChart(*resumed.formation())==before);
    check(Strata::total(resumed.formation()->stock()).mass==0.);
    // Occupy the same XZ address above and below the arch.
    w={{-96,-7,569},0,1.48};
    auto roof=t.target(w).value();
    check(roof.shaped && roof.shaped->face.part==Strata::ceiling);
    t.excavate(w);
    check(t.target(w)->metres>roof.metres);
    w={{-96,8,569},0,-1.48};
    check(t.target(w)->shaped->face.part==Strata::top);
    t.follow=true;
    for(int i=0;i<130;++i)t.move(w,0,0,0,0);
    check(std::abs(w.eye.y-t.formation()->column(-96,569)->crest-2.4)<.001);
    // A wet GEO1 site and GEO2 stock can survive the same restart.
    t.visit(w,14);
    t.pump(19000);
    t.advance();
    auto saved=t.checkpoint(w);
    resumed=Terrain::restore(saved,loaded);
    check(resumed.liquid() && resumed.formation()->cuts().size()==2 && resumed.checkpoint(loaded)==saved);
    // A nearby ordinary cell just outside the patch has its own stock.
    t.visit(w,9);
    w.pitch=-1.4;
    check(t.nearFormation(w.eye) && !t.localStock(w,t.target(w)));
    t.excavate(w);
    check(t.world().count()==1 && t.formation()->cuts().size()==2);
    t.replace(w);
    check(!t.world().count() && t.formation()->cuts().size()==2);
    t.visit(w,20);
    t.replace(w);t.replace(w);
    check(packChart(*t.formation())==before);
}
void followCave() {
    Terrain t;
    Walker w;
    t.visit(w,2);
    t.follow=true;
    const auto &g=t.world();
    auto walk=[&](int count,int dir,double speed=.1) {
        for(int i=0;i<count;++i) {
            Vec before=w.eye;
            t.move(w,dir,0,0,speed);
            if(speed==.1)check(std::abs(w.eye.y-before.y)<=.095001);
            for(double fraction:{.25,.5,.75,1.}) {
                Vec p=before+(w.eye-before)*fraction;
                check(g.sample(int(std::floor(p.x)),int(std::floor(p.y)),
                               int(std::floor(p.z)))==Rock::air);
                check(t.renderEye(before,w.eye,fraction)==p);
            }
        }
    };
    // The first metre of ceiling masks an opening eleven metres high.
    // Taking the highest occupied cell instead ascends the entire scarp.
    check(g.sample(0,72,2)!=Rock::air && g.sample(0,71,2)==Rock::air);
    walk(150,1);
    check(w.eye.z>2 && w.eye.y<65);
    walk(310,1);
    walk(60,0);
    check(std::abs(w.eye.z-33.5)<1e-7 && std::abs(w.eye.y-45.4)<1e-5);
    walk(480,-1);
    check(w.eye.z< -11 && w.eye.y<67 && !g.count());
    t.visit(w,2);
    t.follow=true;
    walk(52,1,.9);
    check(w.eye.z>20 && w.eye.y<62);

    // Cut a shaft and a one-cell-high side passage. The survey eye
    // must descend before crossing, then rise on its way back out.
    constexpr int x=-1001,z=-181;
    int y=g.surface(x,z)-6;
    w={{x+.5,y+6.5,z+.5},0,-1.45};
    for(int i=0;i<6;++i) {
        t.excavate(w);
        w.eye.y-=1;
    }
    w.pitch=0;
    check(g.count()==6 && g.sample(x,y+1,z+1)!=Rock::air);
    t.excavate(w);
    check(g.count()==7 && g.sample(x,y,z+1)==Rock::air);
    walk(60,0);
    check(std::abs(w.eye.y-(y+2.4))<1e-5);
    walk(30,1);
    check(w.eye.z>z+1 && w.eye.z<z+2 && w.eye.y<y+1);
    walk(10,-1);
    walk(60,0);
    check(w.eye.z<z+1 && std::abs(w.eye.y-(y+2.4))<1e-5);
    t.replace(w);
    walk(60,1);
    check(g.count()==6 && w.eye.z<z+1 && w.eye.y<y+3);
}
void followReach() {
    Terrain t;
    Walker w;
    t.visit(w,14);
    t.pump(19000);
    t.earthworks(w,reach::Plan::channel);
    w={{-880.5,50.4,16.5},0,0};
    t.follow=true;
    auto steps=[&](int n,int sign){
        for(int i=0;i<n;++i) {
            Vec before=w.eye;
            double y=w.eye.y;
            t.move(w,sign,0,0,.1);
            check(std::abs(t.renderEye(before,w.eye,.5).y-(w.eye.y+y)*.5)<1e-9);
            check(std::abs(w.eye.y-y)<=.095001);
            check(w.eye.y>=t.world().surface(-881,int(w.eye.z))+.349);
        }
    };
    steps(65,1);
    steps(60,0);
    check(std::abs(w.eye.y-47.4)<1e-5);
    steps(70,-1);
    steps(60,0);
    check(w.eye.z<17 && std::abs(w.eye.y-50.4)<1e-5);
    constexpr unsigned a=reach::index(-881,17),b=reach::index(-881,18);
    for(unsigned tick=1;tick<=9000;++tick) {
        if(tick==241 || tick==1761)t.earthworks(w,reach::Plan::barrier);
        t.advance();
        const auto &water=*t.liquid();
        if(tick==1 || tick==90 || tick==527 || tick==8460) {
            auto intensity=WaterView(water).curtain(a,b,reach::site.width)>>24;
            unsigned count=0,old=0;
            for(auto f:water.flights())if(f.from==a && f.to==b) {
                ++count;
                old+=unsigned(f.m3*15000);
            }
            if(tick==1)check(intensity==0);
            if(tick==90)check(count && intensity);
            if(tick==527)check(!count && intensity);
            if(tick==8460)check(count && !old && intensity);
        }
    }
}

void windAndLight() {
    Terrain t;
    Walker w;
    namespace site=terrain_air_site;
    t.visit(w,4);
    t.lantern=w.eye;
    auto dry=t.checkpoint(w);
    check(Terrain::restore(dry,w).lantern==t.lantern);
    t.lantern.reset();
    t.visit(w,14);
    t.pump(19000);
    t.earthworks(w,reach::Plan::channel);
    t.visit(w,18);
    check(t.target(w) && t.target(w)->cell==site::cut);
    t.visit(w,19);
    check(t.windField()->velocity(w.eye).has_value() && t.target(w) && t.target(w)->cell==site::cut);
    t.visit(w,18);
    for(int i=0;i<240;++i)t.advance();
    auto vent=[&]{return t.windField()->flux(1,site::vent);};
    check(vent()==0);
    t.excavate(w);
    check(vent()<-8);
    t.lantern=site::aim;
    t.replace(w);
    check(vent()<-8);
    auto state=t.checkpoint(w);
    Walker v;
    auto copy=Terrain::restore(state,v);
    check(copy.checkpoint(v)==state);
    check(copy.liquid()->balance().flight>0);
    t.paused=true;
    t.advance();
    t.paused=false;
    check(state==t.checkpoint(w));
    t.visit(w,6);
    t.wind({0,0,-4});
    copy.wind({0,0,-4});
    for(int i=0;i<300;++i){t.advance();copy.advance();}
    check(vent()>8 && vent()==copy.windField()->flux(1,site::vent));
    check(t.liquid()->checkpoint(t.world())==copy.liquid()->checkpoint(copy.world()));
    check(t.windField()->checkpoint(t.world())==copy.windField()->checkpoint(copy.world()));
    t.lantern.reset();
    t.replace(w);
    check(vent()==0 && !t.world().parcel(-256,47,1269) && t.world().count()==22);
    check(copy.windField()->flux(1,site::vent)>8);
    copy.lantern.reset();
    copy.replace(v);
    check(copy.liquid()->checkpoint(copy.world())==t.liquid()->checkpoint(t.world()));
    check(copy.windField()->checkpoint(copy.world())==t.windField()->checkpoint(t.world()));
}

void ridge() {
    Terrain t;
    Walker eye;
    t.visit(eye,14);
    t.pump(19000);
    check(t.atReach(eye) && t.waterView(eye));
    t.prepare(eye.eye);
    auto block=reach::dam;
    check(Geology::solid(t.resident(block)));
    t.earthworks(eye,reach::Plan::channel);
    check(t.world().count()==22 && t.resident(block)==Rock::unknown);
    t.prepare(eye.eye);
    check(t.resident(block)==Rock::air);
    for(int i=0;i<90;++i)t.advance();
    check(t.liquid()->balance().flight>0);
    t.visit(eye,16);
    t.paused=t.ledger=true;
    auto wet=t.checkpoint(eye);
    Walker other;
    auto resumed=Terrain::restore(wet,other);
    check(resumed.atReach(other) && resumed.checkpoint(other)==wet && resumed.ledger && resumed.paused);
    resumed.visit(other,6);
    resumed.prepare(other.eye);
    check(!resumed.waterView(other) && resumed.resident(block)==Rock::unknown);
    for(int i=0;i<150;++i) {t.advance(true);resumed.advance(true);}
    check(t.liquid()->checkpoint(t.world())==resumed.liquid()->checkpoint(resumed.world()));
    t.visit(eye,14);
    t.earthworks(eye,reach::Plan::barrier);
    check(t.world().count()==20 && Geology::solid(t.world().sample(block[0],block[1],block[2])));
    t.earthworks(eye,reach::Plan::barrier);
    check(t.world().count()==22);
    t.visit(eye,15);
    check(t.target(eye).value().cell==reach::sill);
    t.excavate(eye);
    check(t.world().count()==23);
    t.replace(eye);
    check(t.world().count()==22);
    t.earthworks(eye,reach::Plan::bypass);
    check(t.world().count()==34);
    auto copy=Terrain::restore(t.checkpoint(eye),other);
    check(copy.checkpoint(other)==t.checkpoint(eye));
    copy.pump(0);
    check(!copy.liquid() && copy.world().count()==34);
    copy.visit(other,14);
    copy.pump(19000);
    for(int i=0;i<22;++i)copy.advance(true);
    copy.pump(19000);
    for(int i=0;i<720;++i)copy.advance(true);
    check(copy.liquid()->balance().filled>19000 && copy.liquid()->balance().overflow>0);
    copy.pump(0);
    for(int i=0;i<34;++i)copy.replace(other);
    check(!copy.world().count() && copy.world().inventory().mass==0);
    // Water shortcuts select the fill target. Scenic views retain it.
    for(unsigned mark:{0,7,10,11,12,13,8,9}) {
        copy.visit(other,14);
        copy.visit(other,mark);
        copy.pump(1000);
        auto expected=mark>=11?Terrain::lakes:(mark==8 || mark==9?reach::site:Terrain::river);
        check(copy.liquid() && copy.liquid()->site()==expected);
        copy.pump(0);
    }
}
void connected() {
    static_assert(Terrain::lakes==twins::site);
    Terrain t;
    Walker w;
    t.visit(w,13);
    check(t.target(w)->cell==twins::landing);
    t.excavate(w);
    t.visit(w,11);
    auto legacy=t.checkpoint(w);
    t=Terrain::restore(legacy,w);
    check(t.target(w)->cell==twins::mainCut);
    t.pump(6000);t.excavate(w);
    for(int i=0;i<30;i++)t.advance();
    check(t.liquid()->site()==twins::site && t.liquid()->balance().flight>200);
    auto saved=t.checkpoint(w);
    Walker camera;
    auto resumed=Terrain::restore(saved,camera);
    check(resumed.checkpoint(camera)==saved);
    resumed.visit(camera,7);
    resumed.pump(6000);
    check(resumed.liquid()->checkpoint(resumed.world())==t.liquid()->checkpoint(t.world()));
    resumed.prepare(camera.eye);
    for(int i=0;i<270;i++){t.advance();resumed.advance();}
    check(resumed.liquid()->checkpoint(resumed.world())==t.liquid()->checkpoint(t.world()));
    resumed.visit(camera,12);
    check(resumed.target(camera)->cell==twins::bypass);
    resumed.replace(camera);
    check(resumed.world().count()==1);
    resumed.excavate(camera);
    check(resumed.world().count()==2);
    resumed.pump(14000,true);
    resumed.pump(-3000);
    for(int i=0;i<120;i++)resumed.advance();
    check(resumed.liquid()->balance().intoReceiverM3s<0);
    resumed.pump(0);
    resumed.replace(camera);resumed.replace(camera);
    check(!resumed.world().count() && !resumed.liquid());
}
void coupled() {
    Terrain t(false); // Exercise original SRV1/SRV2 layouts independently.
    Walker w;
    t.visit(w,10);
    check(t.target(w)->cell==Terrain::Cell{-202,50,-15});
    t.excavate(w);
    t.visit(w,7);
    auto legacy=t.checkpoint(w);
    check(records::openChecked(legacy).get()==0x31565253);
    t=Terrain::restore(legacy,w);
    check(!t.liquid());
    t.pump(12000);
    t.excavate(w);
    for(int i=0;i<240;i++)t.advance();
    check(t.liquid() && t.liquid()->balance().flight>0);
    t.ledger=t.paused=true;
    auto saved=t.checkpoint(w);
    t.advance();
    check(t.checkpoint(w)==saved);
    auto reject=[&](save::Bytes bad){
        bool failed=false;
        try{t=Terrain::restore(bad,w);}catch(const std::invalid_argument &){failed=true;}
        check(failed && t.checkpoint(w)==saved);
    };
    auto shorter=saved;shorter.resize(shorter.size()-7);reject(shorter);
    records::Writer broken;
    broken.data.assign(saved.begin(),saved.end()-4);
    broken.data.back()^=1;
    records::seal(broken);
    reject(broken.data);
    // Two independently valid participants at different revisions.
    auto r=records::openChecked(saved);
    records::Writer wrong;
    wrong.put(r.get());wrong.put(r.get());wrong.put(unsigned(legacy.size()));
    r.take(r.get());
    wrong.data.insert(wrong.data.end(),legacy.begin(),legacy.end());
    wrong.data.insert(wrong.data.end(),r.rest.begin(),r.rest.end());
    records::seal(wrong);
    reject(wrong.data);
    auto file=std::filesystem::temp_directory_path()/("spatial-basin-"+
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".srv");
    save::publish(file,saved);
    t.advance(true);
    check(t.checkpoint(w)!=saved);
    bool interrupted=false;
    try {save::publish(file,t.checkpoint(w),[](save::Boundary point) {
        if(point==save::Boundary::flushed)throw std::runtime_error("interruption");
    });} catch(const std::runtime_error &){interrupted=true;}
    check(interrupted && save::read(file)==saved);
    Walker view;
    auto resumed=Terrain::restore(save::read(file),view);
    std::filesystem::remove(file);
    check(resumed.paused && resumed.ledger && resumed.checkpoint(view)==saved);
    resumed.advance(true);
    check(resumed.checkpoint(view)==t.checkpoint(w));
    t.paused=resumed.paused=false;
    for(int i=0;i<660;++i) {
        t.advance();resumed.advance();
        if(i%90==0)resumed.visit(view,i%180==0?6:0);
        if(i%10==0)resumed.prepare(view.eye);
        if(i%60==0) {
            check(t.liquid()->checkpoint(t.world())==resumed.liquid()->checkpoint(resumed.world()));
            check(t.world().checkpoint()==resumed.world().checkpoint());
        }
    }
    resumed.visit(view,7);
    check(resumed.checkpoint(view)==t.checkpoint(w));
    t.replace(w);
    check(t.world().count()==1 && t.liquid()->balance().netOutM3s==0);
    t.pump(0);
    t.replace(w);
    check(!t.liquid() && !t.world().count());
}
void compare(Terrain &t,Vec eye) {
    t.prepare(eye);
    int x=int(std::floor(eye.x/8))*8,z=int(std::floor(eye.z/8))*8;
    for(int i=-64;i<64;i+=3) for(int j=-64;j<64;j+=5) {
        for(int y=t.floorY();y<t.floorY()+192;y+=7)
            check(t.resident({x+i,y,z+j})==t.world().sample(x+i,y,z+j));
    }
    check(t.resident({x+64,int(eye.y),z})==Rock::unknown);
    check(t.resident({x,t.floorY()+192,z})==Rock::unknown);
}
}
int main() {
    reliefAtlas();
    eastMesa();
    basinSurvey();
    variableWall();
    followCave();
    shapedSurvey();
    followReach();
    windAndLight();
    ridge();
    connected();
    coupled();
    streaming();
    movingWindow();
    Terrain t(false); // Keep the SRV1 cut-order tamper test at the original offsets.
    check(t.prepare({0,53,0}).size()==256);
    check(t.prepare({.3,46,4}).empty());
    check(t.prepare({8,45,0}).size()==16);
    check(t.prepare({8,96,0}).size()==256);
    compare(t,{-7.1,53,-8.2});
    compare(t,{-1999.1,-350,1999.1});
    Walker w;
    for(int mark:{1,2,3,6,4}) {
        t.visit(w,mark);
        check(t.world().sample(int(std::floor(w.eye.x)),int(std::floor(w.eye.y)),
                               int(std::floor(w.eye.z)))==Rock::air);
    }
    compare(t,w.eye);
    auto hit=t.target(w);
    check(hit && hit->kind==Rock::copper && hit->metres==3.5);
    auto a=hit->cell;
    t.excavate(w);
    check(t.prepare(w.eye).size()==1 && t.resident(a)==Rock::air);
    auto b=t.target(w);
    check(b && b->metres>hit->metres);
    auto mass=t.world().inventory().mass;
    t.excavate(w);
    check(mass>0 && t.world().inventory().mass>mass && t.world().count()==2);
    auto bytes=t.checkpoint(w);
    t.visit(w,6);
    compare(t,w.eye);
    check(t.resident(a)==Rock::unknown);
    t.visit(w,4);
    compare(t,w.eye);
    check(t.resident(a)==Rock::air && t.resident(b->cell)==Rock::air);
    Walker loaded;
    auto second=Terrain::restore(bytes,loaded);
    check(second.checkpoint(loaded)==bytes && second.prepare(loaded.eye).size()==256);
    second.replace(loaded);
    check(second.prepare(loaded.eye).size()==1 && second.resident(b->cell)==b->kind);
    check(second.world().inventory().mass==mass);
    second.move(loaded,1,0,0,4);
    second.replace(loaded);
    check(second.world().count()==1);
    second.move(loaded,-1,0,0,3);
    second.replace(loaded);
    check(!second.world().count() && second.prepare(loaded.eye).size()==1);
    check(second.resident(a)==Rock::copper);
    second.move(loaded,1,0,0,20);
    check(loaded.eye.z<a[2]);
    second.toggleSection(loaded);
    second.move(loaded,1,0,0,1);
    auto selected=second.target(loaded);
    check(second.section && selected && selected->kind==Rock::copper);
    second.excavate(loaded);
    check(!second.world().count());
    auto slice=second.checkpoint(loaded);
    second=Terrain::restore(slice,loaded);
    check(second.section);
    second.toggleSection(loaded);
    check(loaded.eye.y>53.5 && !second.section);
    auto prior=second.checkpoint(loaded);
    auto reject=[&](const save::Bytes &data) {
        bool bad=false;
        try {second=Terrain::restore(data,loaded);} catch(const std::invalid_argument &) {bad=true;}
        check(bad && second.checkpoint(loaded)==prior);
    };
    bytes.back()^=1;
    reject(bytes);
    // Corrupt only the cut order, then re-seal the outer payload.
    records::Writer forged;
    forged.data.assign(bytes.begin(),bytes.end()-4);
    forged.data[52]^=1;
    records::seal(forged);
    reject(forged.data);
}
