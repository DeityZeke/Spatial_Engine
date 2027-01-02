#pragma once
#include "room_layout.hpp"
#include "garden_studio.hpp"
#include "stone_studio.hpp"
#include <chrono>

namespace clearing::shared {
// A private art preview on the workshop floor. Only the camera and
// presentation packet use this draft. It cannot emit gameplay commands.
class RoomStudio {
    using Room=RoomLayout;
    std::filesystem::path path;
    Room layout;
    unsigned selected{},nextId=1,brush{},angle{},camera{};
    int x{},z{},step=5;
    unsigned support{};
    bool lit{},night{};
    std::string message;
    double orbit{};
    static constexpr const char *quick[]{"urn","parts/trestle","seat","turned","wax","mug-mod","daisy","meadow","slate","granite"};
    bool picking()const{return selected<layout.props.size();}
    void pick(unsigned i) {
        selected=i;
        if(picking()){
            auto p=layout.props[i];
            x=p.x;z=p.z;angle=p.turn;support=p.support;brush=p.def;
        }
    }
    void open(const std::filesystem::path &file) {
        auto next=Room::read(file);
        auto display=next.project();
        nextId=1;
        for(auto p:next.props)nextId=std::max(nextId,p.id+1);
        layout=std::move(next);image=std::move(display);
        pick(0);camera=0;orbit=0;lit=false;
    }
public:
    GardenStudio garden;
    SampleStudio stones;
    bool inspecting()const{return active && (stones.active || garden.active);}
    void pointer(Terrain &terrain,double yaw,double pitch,double steps){
        if(stones.active)stones.pointer(yaw,pitch,steps);
        else garden.pointer(terrain,yaw,pitch,steps);
    }
    void travel(const bool *keys,double dt){
        if(stones.active)stones.travel(keys,dt);
        else garden.travel(keys,dt);
    }
    bool active{},ground{};
    std::optional<MaterialScene::View> image;
    bool dusk()const{return active && night;}
    Vec wick()const {
        if(active && !stones.active && lit && image)for(auto &i:image->items)
            if(Room::defs()[i.pose.definition].file=="wax.mvx")return i.pose.frame().point({0,37./128,0});
        return {};
    }
    Walker view(Terrain &terrain)const {
        if(stones.active)return stones.view();
        if(garden.active)return garden.view(terrain);
        Vec focus{3.65,.54,-2.7},offset{2.27,1.01,.92};
        if(camera==1)offset={1.15,3.6,.2};
        if(camera==2)offset={1.22,.59,.31};
        if(camera==3 && picking()) {
            auto box=image->items[selected].pose.bounds;
            focus=(box.lo+box.hi)*.5;
            auto extent=box.hi-box.lo;
            double r=std::max({extent.x,extent.y,extent.z,.12});
            offset={1.38*r,.88*r,.43*r};
        }
        if(camera==4){focus={6.35,-.38,-2.7};offset={-1.18,1.15,.34};}
        auto a=offset.x,b=offset.z;
        offset.x=a*std::cos(orbit)-b*std::sin(orbit);
        offset.z=a*std::sin(orbit)+b*std::cos(orbit);
        return {MaterialScene::origin+focus+offset,std::atan2(-offset.x,-offset.z),
            std::atan2(-offset.y,std::hypot(offset.x,offset.z))};
    }
    void move(double delta){if(stones.active)stones.move(delta);else if(garden.active)garden.move(delta);else orbit+=delta;}
    void leave(){active=false;stones.active=false;garden.resetView();}
    void begin(const std::filesystem::path &folder) {
        active=true;path=folder/"porch.room";
        if(image)return;
        image.emplace();
        auto example=AuthoredScene::folder()/"porch.plan";
        try {if(std::filesystem::exists(example))open(example);}
        catch(const std::exception &e){message=e.what();}
    }
    void key(int key,Terrain &terrain) {
        message.clear();
        try {
            if(key=='V'){leave();garden.active=false;return;}
            if(key==VK_F6){
                if(stones.active && stones.home)stones={};
                else{
                    SampleStudio trial;
                    trial.household(Room::read(AuthoredScene::folder()/"home.plan"));
                    stones=std::move(trial);
                }
                return;
            }
            if(stones.active && stones.home && key==VK_RETURN){
                open(AuthoredScene::folder()/"home.plan");
                garden.active=false;stones={};return;
            }
            if(key==VK_F5){
                if(stones.home)stones={};
                if(stones.active)stones.active=false;else stones.start();
                return;
            }
            if(stones.active){stones.key(key,path.parent_path());return;}
            if(garden.active){garden.key(key,path.parent_path(),terrain);return;}
            if(key=='B'){garden.active=true;return;}
            if(key=='G' || key=='P' || key=='S'){
                auto example=AuthoredScene::folder();
                GardenStudio plants;
                plants.open(example/(key=='G'?"leaves.plan":key=='S'?"attached.plan":"orchard.plan"));
                if(key=='S')plants.showStand();
                open(example/(key=='G'?"garden.plan":key=='S'?"canopy.plan":"pottery.plan"));garden=std::move(plants);garden.active=true;return;
            }
            if(key=='C'){camera=(camera+1)%5;orbit=0;return;}
            if(key=='K'){ground=!ground;return;}
            if(key=='L'){night=!night;return;}
            if(key=='J'){lit=!lit;return;}
            if(key==VK_F7){
                std::filesystem::create_directories(path.parent_path());
                layout.write(path);message="Saved Studio / porch.room";return;
            }
            if(key==VK_F8 || key=='O'){
                open(key=='O'?AuthoredScene::folder()/"porch.plan":path);
                message="Reopened and checked supports";return;
            }
            if(key=='N') {
                layout={};image.emplace();camera=0;orbit=0;lit=false;
                nextId=1;selected=0;support=angle=0;x=z=0;step=5;return;
            }
            if(key==VK_TAB && !layout.props.empty()){
                pick(picking()?(selected+1)%layout.props.size():0);return;
            }
            if(key==VK_HOME || key==VK_INSERT){
                selected=unsigned(layout.props.size());
                if(key==VK_HOME){x=z=0;support=angle=0;}
                return;
            }
            if(key=='F'){step=step==5?1:5;return;}
            if(key==VK_OEM_PLUS || key==VK_OEM_MINUS) {
                brush=unsigned((brush+Room::defs().size()+(key==VK_OEM_PLUS?1:-1))%Room::defs().size());return;
            }
            auto draft=layout;
            auto px=x,pz=z;
            auto rot=angle,base=support,sel=selected;
            std::string_view extra="QWEYZXMUI[]/";
            auto custom=key==VK_OEM_2?size_t(11):key==VK_OEM_4?size_t(9):key==VK_OEM_6?size_t(10):key<128?extra.find(char(key)):extra.npos;
            if(custom!=extra.npos){
                constexpr const char *file[]{"chair.mvx","crate.mvx","mallet.mvx","caddy.mvx","porcelain.mvx","pinched.mvx","bench.mvx","cultivator.mvx","shelf.mvx","bottle.mvx","tack.mvx","dish.mvx"};
                brush=Room::find(file[custom]);
            }
            if(key>=48 && key<=57)brush=Room::find(std::string(quick[key-48])+".mvx");
            bool place=custom!=extra.npos || key==VK_RETURN || (key>=48 && key<=57);
            if(key==VK_UP)px-=step;
            else if(key==VK_DOWN)px+=step;
            else if(key==VK_LEFT)pz-=step;
            else if(key==VK_RIGHT)pz+=step;
            else if(key=='R')rot=(rot+1)%4;
            else if(key=='T'){
                if(base)base=0;
                else {
                    for(auto p:draft.props)if(Room::defs()[p.def].file=="parts/trestle.mvx" &&
                        std::abs(p.x-x)<30 && std::abs(p.z-z)<35){base=p.id;break;}
                    Room::require(base!=0,"Move above a table first");
                }
            } else if(key==VK_DELETE && picking()) {
                draft.props.erase(draft.props.begin()+selected);
                sel=unsigned(draft.props.size());
            } else if(!place)return;
            Room::require(std::abs(px)<=100 && std::abs(pz)<=210,"Cursor outside pad");
            if(key!=VK_DELETE) {
                if(picking()){
                    auto &p=draft.props[selected];
                    if(place)p.def=brush;
                    p.x=px;p.z=pz;p.turn=rot;p.support=base;
                }else if(place)draft.props.push_back({nextId,brush,px,pz,rot,base});
                else {x=px;z=pz;angle=rot;support=base;return;}
            }
            auto next=draft.project();
            if(draft.props.size()>layout.props.size())++nextId;
            layout=std::move(draft);image=std::move(next);pick(sel);
            if(!picking())support=0;
        } catch(const std::exception &e){message=e.what();}
    }
    void hud(auto line)const {
        if(stones.active)return stones.hud(line,message);
        if(garden.active)return garden.hud(line);
        auto sand=RGB(255,207,143),mint=RGB(149,240,210),cream=RGB(252,248,235);
        line(14,14,mint,"ROOM STUDIO    /    %d objects    /    V Back     H Hide     C Camera    A D Orbit    K Ground %s",int(layout.props.size()),ground?"Tile":"Old");
        line(14,44,cream,"%s #%u    X %+d   Z %+d cm    %u deg    Base #%u    %s",picking()?"Edit":"New",
            picking()?layout.props[selected].id:nextId,x,z,90*angle,support,Room::defs()[brush].file.c_str());
        line(14,74,sand,"%s",message.empty()?"Home New at centre    Insert Copy to cursor    Tab Select    Delete Remove":message.c_str());
        line(14,324,sand,"%s","F6 Household    F5 Stones    S Grove    I Shelf    [ Bottle    ] Tack hammer    / Dish");
        line(14,354,mint,"%s","P Orchard  G Garden  B Plants   Q Chair  W Crate  E Mallet  Y Caddy  Z/X Pots  M Bench  U Fork");
        line(14,384,cream,"%s","1 Table   2 Stool   3 Bowl   4 Candle   5 Mug   6 Daisy   7 Garden   8 9 Rocks   0 Vase");
        line(14,414,cream,"Arrows Move %d cm   F Step   T Table / floor   R Turn   +/- Browse   Enter Set",step);
        line(14,444,mint,"J Wick %s    L %s    F7 Save    F8 Load    O Example    N Clear temporary draft",
             wick().y>0?"lit":"off",night?"Dusk":"Day");
    }
};
}
