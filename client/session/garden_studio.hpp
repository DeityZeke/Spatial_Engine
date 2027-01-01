#pragma once
#include "botanical.hpp"
#include "forest.hpp"

namespace clearing::shared {
class GardenStudio {
    using Garden=botany::Garden;
    Garden garden;
    unsigned index{},camera{},role{};
    bool bare{};
    double angle{};
    std::string message;
    botany::Prepared prepared{Garden{}};
    unsigned nextId()const {
        unsigned id=1;
        for(auto &p:garden.plants)id=std::max(id,p.id+1);
        return id;
    }
    static botany::Recipe initial(unsigned i,unsigned id) {
        constexpr int sockets[][3]={{950,-380,88},{1140,-910,94},{960,190,100},
            {499,-290,121},{506,-245,116},{496,-205,110},{555,-395,109},
            {526,-338,124},{620,-484,86}};
        auto &q=sockets[i];
        return {id,i,132+37*i,unsigned(q[2]),0,q[0],-36,q[1]};
    }
    const botany::Recipe &chosen()const{return garden.plants.at(index);}
    void commit(Garden g,unsigned at,bool stems) {
        auto result=botany::Prepared(g,stems);
        garden=std::move(g);prepared=std::move(result);
        dirty=true;bare=stems;index=at;
    }
public:
    bool active{},dirty{};
    bool visible()const{return !garden.plants.empty() && (!active || camera!=5);}
    const auto &words()const{return prepared.words;}
    void open(const std::filesystem::path &file) {
        auto bytes=save::read(file);
        commit(Garden::read({bytes.begin(),bytes.end()}),0,false);
        camera=0;angle=0;message="Reopened and prepared";
    }
    void move(double delta){angle+=delta;}
    Walker view(Terrain &terrain)const {
        Vec focus{4.7,.65,-2.75},offset{2.1,1.1,-3.9};
        if(camera==1){focus={7.9,3.6,-3.8};offset={-6.3,-1.99,-16.45};}
        if(camera==4){focus={5.05,.02,-2.77};offset={.71,.51,.35};}
        if(!garden.plants.empty()){
            auto &p=chosen();
            if(camera==2 || camera==3){
                constexpr double heights[]{7.4,10.,8.5,.56,.56,.42,.94,.58,1.68};
                double h=heights[p.kind]*p.size*.01;
                focus=p.position()+Vec{0,h*(camera==2?.48:.78),0};
                offset=(camera==2?Vec{-1.39,.03,-.52}:Vec{-.465,.12,-.28})*h;
                if(p.kind==botany::birch){
                    offset.x*=-1;
                    offset.z*=-1;
                }
                if(p.kind>=botany::daisy)offset.y+=h*.5;
            }
            if(camera==5)if(auto stand=terrain.stand()){
                auto species=p.kind==botany::pine?forest::pine:p.kind==botany::birch?forest::birch:forest::oak;
                auto &tree=stand->trees.at(stand->focus.at(species));
                focus=tree.p-MaterialScene::origin+Vec{0,tree.scale*(species==forest::pine?96.:73.),0};
                offset=stand->viewpoint[species]-MaterialScene::origin-focus;
                offset.y=0.;
            }
        }
        double a=offset.x,b=offset.z;
        offset.x=a*std::cos(angle)-b*std::sin(angle);
        offset.z=a*std::sin(angle)+b*std::cos(angle);
        return {MaterialScene::origin+focus+offset,std::atan2(-offset.x,-offset.z),
                std::atan2(-offset.y,std::hypot(offset.x,offset.z))};
    }
    void key(int k,const std::filesystem::path &folder) {
        try {
            message.clear();
            if(k=='B'){active=false;return;}
            if(k=='C'){camera=(camera+1)%6;angle=0;return;}
            if(k=='I'){
                if(garden.plants.empty())return;
                auto start=prepared.words[1+index*8+6];
                unsigned count=prepared.words[start+1],first=start+2+prepared.words[start]*8;
                for(unsigned r=0;r<botany::roles;++r) {
                    role=(role+1)%botany::roles;
                    for(unsigned j=first;j<first+16*count;j+=16)
                        if((prepared.words[j+3]>>24)==role)return;
                }
                return;
            }
            auto file=folder/"garden.flora";
            if(k==VK_F7){
                auto text=garden.encode();
                std::filesystem::create_directories(folder);
                save::publish(file,{reinterpret_cast<const uint8_t*>(text.data()),text.size()});
                message="Saved Studio / garden.flora";return;
            }
            if(k==VK_F8 || k=='O'){
                open(k=='O'?AuthoredScene::folder()/"leaves.plan":file);return;
            }
            if(k=='N'){commit({},0,false);camera=0;angle=0;return;}
            if(k=='H')return;
            if(k=='J'){commit(garden,index,!bare);return;}
            auto g=garden;
            auto &items=g.plants;
            unsigned sel=index;
            if(k>='1' && k<='9') {
                auto p=initial(k-'1',nextId());
                while(std::ranges::any_of(items,[&](auto &a){return p.x==a.x && p.z==a.z;}))p.z+=50;
                sel=unsigned(items.size());items.push_back(p);
            }else{
                if(items.empty())return;
                if(k==VK_TAB){index=(index+1)%unsigned(items.size());return;}
                auto &p=items[sel];
                if(k==VK_OEM_PLUS)p.seed=p.seed%65535+1;
                else if(k==VK_OEM_MINUS)p.seed=p.seed==1?65535:p.seed-1;
                else if(k=='R')p.yaw=(p.yaw+15)%360;
                else if(k=='Z')p.size-=5;
                else if(k=='X')p.size+=5;
                else if(k==VK_UP)p.x+=10;
                else if(k==VK_DOWN)p.x-=10;
                else if(k==VK_RIGHT)p.z+=10;
                else if(k==VK_LEFT)p.z-=10;
                else if(k==VK_PRIOR)p.y+=5;
                else if(k==VK_NEXT)p.y-=5;
                else if(k==VK_INSERT){
                    auto copy=p;copy.id=nextId();copy.z+=25;sel=unsigned(items.size());items.push_back(copy);
                }else if(k==VK_DELETE){items.erase(items.begin()+index);sel=0;}
                else return;
            }
            commit(std::move(g),sel,bare);
        }catch(const std::exception &e){message=e.what();}
    }
    void hud(auto line)const{
        auto mint=RGB(149,240,210),cream=RGB(252,248,235),sand=RGB(255,207,143);
        constexpr const char *views[]{"Porch","Stand","Selected","Detail","Bed","Forest reference"};
        line(14,14,mint,"GARDEN  /  %s   C View    A D Orbit    B Back    H Hide    %d plants    %d definitions",
             views[camera],int(garden.plants.size()),int(prepared.definitions));
        if(!garden.plants.empty()){
            auto &p=chosen();
            line(14,44,cream,"#%u  %s    Seed %u    %u%%    %u deg    XYZ cm  %d  %d  %d",
                 p.id,botany::names[p.kind],p.seed,p.size,p.yaw,p.x,p.y,p.z);
            auto start=prepared.words[1+index*8+6];
            unsigned n=prepared.words[start+1],i=start+2+prepared.words[start]*8;
            for(unsigned r=0;r<botany::roles;++r){
                unsigned type=(role+r)%botany::roles;
                bool found=false;
                for(unsigned j=i;j<i+16*n;j+=16)if((prepared.words[j+3]>>24)==type){
                    auto mm=[&](unsigned k){return std::bit_cast<float>(prepared.words[j+k])*10.*p.size;};
                    line(14,74,sand,"I Inspect   %s #%u on #%u   %.1f x %.1f x %.1f mm    %u parts",
                        botany::parts[type],prepared.words[j+14],prepared.words[j+15],mm(11)*2,mm(12)*2,mm(7),n);
                    found=true;break;
                }
                if(found)break;
            }
        }
        line(14,354,sand,"%s",message.c_str());
        line(14,384,cream,"%s","Add   1 Oak   2 Pine   3 Birch   4 Daisy   5 Poppy   6 Grass   7 Reed   8 Weed   9 Hazel");
        line(14,414,cream,"%s","Tab Select   +/- Seed   Z X Size   R Rotate   Arrows Move   PgUp Dn Height   Insert Copy   Del Remove");
        line(14,444,mint,"J %s    F7 Save    F8 Load    O Example    N Clear draft    %u KiB prepared",
            bare?"Show leaves":"Bare stems",unsigned(prepared.words.size()/256));
    }
};
}
