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
static double total(const World &w) {
    auto &m=w.moisture;
    double j=w.airState.room.energy(w.residualShell())+w.airState.lost+w.fuelJ()+w.stove->water().joules+
        m.vapourJ+m.surfaceJ+m.netOutJ+w.vessels.accountedJ()+w.panel->solid().inventory().energy+w.panelToOutside;
    for(int i=0;i<4;++i) j+=w.stove->piece(i).inventory().energy;
    return j;
}
static void workload(Style style) {
    // Identical starting weather, occupancy and fires. The ordinary village
    // retains the legacy shell. Exclude scene construction and rendering.
    for(bool walls:{false,true}) {
        Village trial(style,20,Village::Start::mixed,1,false,walls);
        for(int i=0;i<30;++i) trial.tick();
        auto begin=std::chrono::steady_clock::now();
        for(int i=0;i<600;++i) trial.tick();
        double elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();
        std::cout<<(walls?"20 panels ":"shell only ")<<elapsed/600<<" ms/tick"<<std::endl;
    }
}
static void cycle(Style style) {
    Village v(style,1,Village::Start::cooking,1,false,true);
    auto &w=v.current;
    w.apply(Action::door);
    v.rebuild(0,false);
    Walker eye{{-5.6,1.57,1},1.57079632679,0};
    auto frame=build(style,w,Layout::village);
    double initial=total(w);
    auto cold=w.panelReading();
    double area=219.*338/(128.*128);
    check(cold.area[0]==area && cold.area[1]==area && cold.outside==0,"Exposed broad faces");
    // Independent indoor area integral. Both layers at 13 C give the same
    // 1 K difference, so the integrated conductance must equal watts in.
    auto uniform=w;
    uniform.airState.room.low.degrees=uniform.airState.room.high.degrees=13;
    double expected=0;
    auto &body=w.panel->solid().body;
    for(auto &[i,f]:Panel::skin().faces()) {
        if(f.axis!=2 || !f.positive) continue;
        auto &r=body.field().regions[i];
        double k=w.panel->definitions()[r.value.material].conductivity;
        auto b=f.bounds;
        double height=std::max(0.,b.hi.y-std::max(.075,b.lo.y));
        expected+=height*(b.hi.x-b.lo.x)/(.2+(r.support.hi.z-r.support.lo.z)/(2*k));
    }
    check(uniform.panelReading().high==0,"Upper layer above panel");
    uniform.airState.room.low.volume=40;
    uniform.airState.room.high.volume=35;
    auto films=uniform.panelReading();
    check(films.low<0 && films.high<0 && std::abs(expected+films.low+films.high)<1e-10,
          "Room-side floor clipping or layer split");
    auto shell=w.residualShell();
    auto mass=w.panel->solid().inventory().mass;
    auto &a=w.airState;
    auto start=a.room.mean();
    auto advance=[&] {
        for(int i=0;i<3600;++i) v.tick();
        std::cout<<"  "<<a.room.mean()<<" room, "<<w.panelReading().degrees[0]<<" / "
                 <<w.panelReading().degrees[1]<<" C, "<<w.panelToRoom<<" room J, "
                 <<w.panelToOutside<<" outdoor J, "<<total(w)-initial<<" residual J"<<std::endl;
        check(w.panel->solid().inventory().mass==mass && std::abs(total(w)-initial)<1e-4,"Coupled heat imbalance");
    };
    check(shell.capacity<w.shell.capacity && shell.exterior<w.shell.exterior && shell.film<w.shell.film,
          "Missing shell deduction");
    advance();
    auto hot=w.panelReading();
    check(a.room.mean()>start && hot.degrees[0]>cold.degrees[0] && hot.degrees[0]>hot.degrees[1]
          && w.panelToRoom<0,"No cabin heating");
    v.apply(Action::daylight);
    double room=w.panelToRoom;
    v.movePanel(0,true,eye,frame);
    auto rack=w.panelReading();
    check(rack.low==0 && rack.high==0 && rack.outside>0 && hot.degrees[0]==rack.degrees[0] &&
          hot.degrees[1]==rack.degrees[1] && shell.capacity==w.residualShell().capacity,"Rack placement");
    v.apply(Action::wind);
    check(w.panelReading().outside<rack.outside,"Wind sensitivity");
    v.apply(Action::wind);
    advance();
    auto cool=w.panelReading();
    check(w.panelToRoom==room && cool.degrees[0]<hot.degrees[0] && cool.degrees[1]<hot.degrees[1],
          "Detached surface cooling");
    v.movePanel(0,false,eye,frame);
    auto back=w.panelReading();
    check(back.degrees[0]==cool.degrees[0] && back.degrees[1]==cool.degrees[1] &&
          back.low<0 && back.high<0,"Cold panel should draw room heat");
    // Identical reinstalled geometry. The second panel has extra stored
    // heat and should transfer it back to the same initially cool room.
    auto warm=v;
    auto hotter=std::make_shared<MaterialAssembly>(*w.panel);
    hotter->advance(Panel::first,{.01,2e9,{{0,0,-.1},{2,3,.3}}});
    warm.current.panel=hotter;
    auto reading=warm.current.panelReading();
    check(reading.low+reading.high>0,"Expected reversed heat flow");
    auto control=v;
    control.tick();
    warm.tick();
    check(warm.current.airState.room.mean()>control.current.airState.room.mean() &&
          std::abs(warm.current.panelToRoom-room-(reading.low+reading.high)*World::step)<1e-7,
          "Missing heat return to air");
    advance();
    check(w.panelToRoom<room && w.panelReading().degrees[0]>cool.degrees[0],"Reinstalled heat exchange");
}
int main() {
    Carpentry kit;
    auto &module=kit.library.at("wall-219-338");
    for(auto style:{Style::grid,Style::mesh}) {
        workload(style);
        cycle(style);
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
        auto failed=v;
        auto priorPanel=failed.current.panel;
        failed.lots.back().air.count=999;
        reject([&]{failed.tick();});
        check(failed.current.panel==priorPanel && !failed.current.panelToOutside,"Rejected step leaked");
        double initial=total(w);
        // Same smoke, fuel and weather, independent opening geometry.
        for(auto *a:{&v,&shut}) {
            check(a->current.airState.room.high.smoke==1.6,"Initial reservoir");
            for(int i=0;i<90;++i) a->tick();
        }
        check(std::abs(total(w)-initial)<1e-4 && w.panelToOutside>0 && w.panelToRoom==0 &&
              shut.current.panelToRoom<0,"Heat exchange or inventory balance");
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
        check(w.panel->solid().inventory().energy<stock.energy && original->solid().inventory().energy==stock.energy,
              "Panel cooling or snapshot isolation");
        original=w.panel;
        stock=original->solid().inventory();
        verify(smoky.current,true);
        auto resumed=v;
        smoky.tick();
        resumed.tick();
        check(smoky.encode(loaded)==resumed.encode(eye),"Restart changed next step");
        auto mismatch=v;
        mismatch.current.panelToRoom+=5;
        auto corrupted=mismatch.encode(eye);
        reject([&]{Village::decode(corrupted,style,loaded,true);});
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
