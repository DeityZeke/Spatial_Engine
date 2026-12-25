#include "carpentry.hpp"
#include "village_view.hpp"
#include <iostream>
#include <chrono>

using namespace clearing;
static void check(bool condition,const char *reason) {
    if(!condition) throw std::runtime_error(reason);
}
template<class F> static void reject(F f) {
    try { f(); } catch(const std::invalid_argument &) { return; }
    throw std::runtime_error("Invalid edit accepted");
}
int main() {
    Carpentry kit;
    auto &module=kit.library.at("wall-219-338");
    for(auto style:{Style::grid,Style::mesh}) {
        Village v(style,20,Village::Start::mixed,1,true,true);
        auto &w=v.current;
        Walker eye{{-5.6,1.57,1},1.57079632679,0};
        v.prepareWallTrial();
        v.apply(Action::rain);
        // Preserve a nonuniform thermal inventory, including through the save.
        auto heated=std::make_shared<MaterialAssembly>(*w.panel);
        auto id=Panel::first+v.focus;
        auto energy=heated->solid().inventory().energy;
        heated->advance(id,{.01,1000,{{0,1,0},{.5,1.5,.15}}});
        w.panel=heated;
        v.rebuild(v.focus,true);
        auto original=w.panel;
        auto stock=original->solid().inventory();
        // Resolve the original recipe independently, including the recessed
        // faces and the overpainted masonry. Count each physical voxel once.
        if(style==Style::grid) {
            std::vector<uint8_t> dense(219*338*30);
            auto at=[&](int x,int y,int z)->uint8_t & {
                return dense.at(x+219*(y+338*(z+4)));
            };
            for(auto &m:original->definitions()) {
                auto b=alignedBox(m.support);
                for(int z=int(b.lo[2]/8);z<b.hi[2]/8;++z)
                    for(int y=int(b.lo[1]/8);y<b.hi[1]/8;++y)
                        for(int x=int(b.lo[0]/8);x<b.hi[0]/8;++x) {
                            check(!at(x,y,z),"Duplicate panel material");
                            at(x,y,z)=m.density==600?4:8;
                        }
            }
            for(int z=-4;z<26;++z) for(int y=0;y<338;++y) for(int x=0;x<219;++x)
                check(at(x,y,z)==module.cell(x,y,z)>>24,"Stock and visible cell differ");
        }
        check(stock.energy>energy+9.99 && stock.volume==module.occupied/(128.*128*128),"Stock inventory");
        auto verify=[&](const World &house,bool rack) {
            auto &part=house.panel->solid();
            auto a=part.inventory();
            check(part.body.field().domain==id && Panel::stored(part)==rack &&
                  a.volume==stock.volume && a.mass==stock.mass && a.energy==stock.energy,"Inventory changed");
            auto field=part.body.field().regions, ref=original->solid().body.field().regions;
            check(field.size()==ref.size(),"Lost thermal regions");
            for(size_t i=0;i<field.size();++i)
                check(field[i].support==ref[i].support && field[i].value.joules==ref[i].value.joules,"Lost heat");
        };
        auto frame=build(style,w,Layout::village);
        auto closed=w.draft(frame.air);
        auto wallParts=[&] {
            return std::count_if(frame.blockers.begin(),frame.blockers.end(),[](Box b) {
                return b.lo.x==-3 && b.hi.x==-2896./1024 && b.lo.z>=0 && b.hi.z<=5;
            });
        };
        check(wallParts()==1,"Initial walk barrier");
        auto oldIndex=frame.air.obstacles;
        auto path=[&] {
            Walker walker=eye;
            for(int i=0;i<80;++i) walker.walk(frame,1,0,World::step,true);
            return walker.inside();
        };
        auto clear=[&](Vec from,Vec to) {
            auto d=to-from;
            return !frame.air.obstacles->distance(from,d*(1./length(d)),length(d));
        };
        auto light=[&] {return clear({-3.6,1.4,.3},{-1.3,1.4,2.4});};
        check(!path() && !light() && !frame.air.count && !frame.air.bucketCovered,"Closed geometry");
        auto before=kit.place(w,v);
        auto prior=v.encode(eye);
        auto other=v.lots[1].exterior;
        reject([&]{v.movePanel(v.focus,true,Walker{{2.2,1.57,-2}},frame);});
        check(v.encode(eye)==prior && oldIndex==frame.air.obstacles,"Rejected move leaked");
        auto start=std::chrono::steady_clock::now();
        v.movePanel(v.focus,true,eye,frame);
        double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
        verify(w,true);
        check(!Panel::stored(original->solid()) && other==v.lots[1].exterior,"Snapshot changed");
        check(path() && light() && frame.air.count==1 && frame.air.bucketCovered,"Passage or rain");
        check(wallParts()==2,"Split walk barrier");
        auto opened=w.draft(frame.air);
        auto area=frame.air.gaps[0].bands.area();
        check(area>3.7 && area<4 && opened.gapFlow<-.1 && opened.exchange>closed.exchange,"Missing exhaust");
        auto changed=kit.place(w,v);
        size_t edits=0;
        for(size_t i=0;i<before.size();++i) edits+=before[i]!=changed.at(i);
        check(edits==1 && before.size()==changed.size(),"Unrelated instances moved");
        VillageView display;
        for(auto &page:display.pages(v,frame,true))
            if(page.scene && page.scene->items.size()>page.capacity)
                throw std::runtime_error("Page overflow "+std::to_string(page.scene->items.size())+
                                         " / "+std::to_string(page.capacity));
        reject([&]{v.movePanel(v.focus,false,Walker{{-2.95,1.57,1}},frame);});
        reject([&]{v.movePanel(v.focus,true,eye,frame);});
        auto bytes=v.encode(eye);
        Walker loaded;
        reject([&]{Village::decode(bytes,style,loaded);});
        auto restored=Village::decode(bytes,style,loaded,true);
        verify(restored.current,true);
        check(restored.encode(loaded)==bytes,"Panel save round trip");
        auto &remote=v.house(1);
        auto index=frame.air.obstacles;
        v.movePanel(1,true,eye,frame);
        check(index==frame.air.obstacles && v.lots[1].air.count==1 && v.lots[1].exterior!=other &&
              Panel::stored(remote.panel->solid()),"Remote edit");
        auto remoteSave=v.encode(eye);
        auto invalid=v;
        invalid.house(1).panel=invalid.current.panel;
        auto wrongOwner=invalid.encode(eye);
        reject([&]{Village::decode(wrongOwner,style,loaded,true);});
        auto remoteLoad=Village::decode(remoteSave,style,loaded,true);
        check(remoteLoad.lots[1].air.bucketCovered && remoteLoad.lots[1].air.count==1 &&
              Panel::stored(remoteLoad.house(1).panel->solid()),"Remote restore");
        v.movePanel(1,false,eye,frame);
        auto shut=v;
        Frame reference=frame;
        shut.movePanel(shut.focus,false,eye,reference);
        // Same smoke, fuel and weather, independent opening geometry.
        for(auto *a:{&v,&shut}) {
            check(a->current.airState.room.high.smoke==1.6,"Initial reservoir");
            for(int i=0;i<90;++i) a->tick();
        }
        bool plume=false;
        for(auto &p:w.airState.plumes.clouds) plume|=p.source>=firstExtra && p.normal.x<0;
        std::cout<<(style==Style::grid?"grid":"mesh")<<"  "<<stock.mass<<" kg, "<<stock.energy<<" J, "
                 <<original->solid().fragments.size()<<" runs, "<<ms<<" ms edit, "<<bytes.size()<<" B save, "
                 <<area<<" m2, "<<opened.gapFlow<<" m3/s, "<<w.airState.room.mean()<<" vs "
                 <<shut.current.airState.room.mean()<<" C, plume "<<plume<<std::endl;
        check(plume && w.airState.room.mean()<shut.current.airState.room.mean(),"Smoke and ventilation");
        check(w.water==0 && shut.current.water>0,"Rain shelter");
        auto smokySave=v.encode(eye);
        auto smoky=Village::decode(smokySave,style,loaded,true);
        check(smoky.encode(loaded)==smokySave,"Plume save round trip");
        v.movePanel(v.focus,false,eye,frame);
        verify(w,false);
        check(!path() && !light() && !frame.air.count && !frame.air.bucketCovered &&
              kit.place(w,v)==before,"Restoration");
        v.tick();
        check(w.water>0 && wallParts()==1,"Rain or walk restoration");
        w.water=w.capacity;
        w.canopy=true;
        w.vessels.valve=2;
        w.vessels.board=true;
        w.windowSteps=0;
        v.rebuild(v.focus,true);
        auto full=build(style,w,Layout::village);
        size_t reserve=0;
        auto pages=display.pages(v,full,true);
        for(auto &page:pages) {
            reserve+=page.capacity+1;
            check(!page.scene || page.scene->items.size()<=page.capacity,"Furnished page overflow");
        }
        check(reserve<=32768 && v.lots[v.focus].exterior->items.size()<=pages.front().capacity,
              "Furnished remote page overflow");
    }
}
