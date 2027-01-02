#pragma once
#include "branch.hpp"
#include "forest.hpp"

namespace clearing::shared {
class GardenStudio {
    using Garden=botany::Garden;
    Garden garden;
    unsigned index{},camera{},role{};
    bool bare{},solo{};
    unsigned mode{},choice{},close{};
    botany::Orchard orchard;
    botany::Fine fine;
    bool hidden{};
    using Style=botany::CrownStyle;
    Style style{};
    unsigned dial{};
    botany::Arrangement settings()const{return {botany::Study(mode-3),choice,index,solo,style};}
    unsigned visibleIndex()const{return solo?0:index;}
    const forest::CrownModel *crown()const{
        if((mode!=1 && mode!=3) || garden.plants.empty() || !botany::woody(chosen().kind))return nullptr;
        return orchard.trees.at(orchard.keys.at(visibleIndex())).get();
    }
    double angle{};
    std::optional<Walker> detached;
    bool flying{},compact{};
    double speed()const{
        if(mode==5)return .12;
        if(mode==4)return .9;
        return !garden.plants.empty() && camera>=2 && camera<=4 && chosen().kind>=botany::daisy?1.:4.;
    }
    void frameSelection(){
        resetView();
        camera=garden.plants.empty()?1:2;
        close=0;angle=0;
    }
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
    void update(Garden g,unsigned at,bool stems,unsigned next,unsigned pick,bool single,
                std::shared_ptr<const botany::Kit> kit={}) {
        g.validate();
        if(g.plants.empty())single=false;
        auto view=single?Garden{{g.plants.at(at)}}:g;
        auto result=botany::Prepared(next>=3?Garden{}:view,stems,next!=0);
        botany::Orchard draft;
        botany::Fine detail;
        if(next){
            if(!kit)kit=orchard.kit?orchard.kit:botany::Kit::load(AuthoredScene::folder()/"parts");
            if(next>=3){
                if(next==3)draft=botany::Orchard(view,kit,0,stems,false,orchard,true);
                else draft=botany::Orchard({},kit,0,false,false,orchard);
                detail=botany::Fine(view,draft,{botany::Study(next-3),pick,0,false,style},stems,hidden,fine);
            }else draft=botany::Orchard(view,kit,pick,stems,next==2,orchard);
        }
        if(!next)draft.kit=orchard.kit;
        fine=std::move(detail);
        orchard=std::move(draft);mode=next;choice=pick;solo=single;
        garden=std::move(g);prepared=std::move(result);
        dirty=true;bare=stems;index=at;
        if(next!=5)outline=false;
        if(next!=4)hidden=false;
    }
    void commit(Garden g,unsigned at,bool stems) {
        update(std::move(g),at,stems,mode,choice,solo);
    }
public:
    const auto &crowns()const{return orchard.words;}
    bool active{},dirty{},outline{};
    bool mature()const{return mode>=3 && style.mature;}
    bool visible()const{return !garden.plants.empty() && (!active || camera!=5);}
    const auto &words()const{return mode>=3?fine.packet.words:prepared.words;}
    void open(const std::filesystem::path &file) {
        auto bytes=save::read(file);
        std::string text(bytes.begin(),bytes.end());
        if(text.starts_with("GARDEN3 ")){
            Garden g;botany::Arrangement recipe;
            auto kit=recipe.read(text,g);
            bool old=hidden;hidden=false;
            auto prior=style;style=recipe.style;
            try{update(std::move(g),recipe.selected,false,3+unsigned(recipe.study),recipe.pick,recipe.solo,kit);}
            catch(...){hidden=old;style=prior;throw;}
        }else if(text.starts_with("GARDEN2 ")){
            Garden g;unsigned pick;
            auto kit=botany::Kit::read(text,g,pick);
            update(std::move(g),0,false,1,pick,false,kit);
        }else {
            update(Garden::read(text),0,false,0,0,false);
            orchard.kit.reset();
        }
        close=0;
        if(mode<3)style={};
        resetView();
        outline=false;camera=mode>=4?2:0;angle=0;message="Reopened and prepared";
    }
    void showStand(){compact=true;camera=1;close=0;angle=0;resetView();}
    void move(double delta){
        if(flying || !delta)return;
        resetView();
        angle+=delta;
    }
    void resetView(){detached.reset();flying=false;}
    void fly(Terrain &terrain){
        if(!detached)detached=view(terrain);
        flying=true;
    }
    void pointer(Terrain &terrain,double yaw,double pitch,double steps){
        if(!yaw && !pitch && !steps)return;
        fly(terrain);
        auto &w=*detached;
        w.yaw+=yaw;
        w.pitch=std::clamp(w.pitch+pitch,-1.55,1.55);
        w.eye=w.eye+w.forward()*(steps*speed()*.12);
    }
    // Integrate once per presented frame. The player and the garden recipe
    // remain untouched even while flying through a crown.
    void travel(const bool *keys,double seconds){
        if(!active || !flying)return;
        auto &w=*detached;
        double dt=std::min(seconds,.08);
        w.yaw+=(keys[VK_RIGHT]-keys[VK_LEFT])*1.5*dt;
        w.pitch=std::clamp(w.pitch+(keys[VK_UP]-keys[VK_DOWN])*1.5*dt,-1.55,1.55);
        Vec right{std::cos(w.yaw),0,-std::sin(w.yaw)};
        Vec motion=w.forward()*(keys['W']-keys['S'])+right*(keys['D']-keys['A'])+
                   Vec{0,double(keys['E']-keys['Q']),0};
        double rate=speed()*(keys[VK_CONTROL]?.15:keys[VK_SHIFT]?3.:1.);
        w.eye=w.eye+motion*(dt*rate/std::max(1.,length(motion)));
    }
    Walker view(Terrain &terrain)const {
        if(detached)return *detached;
        Vec focus{4.7,.65,-2.75},offset{2.1,1.1,-3.9};
        if(camera==1){focus={7.9,5.2,-3.8};offset={-6.3,-3.59,-17.35};}
        if(camera==4){focus={5.05,.02,-2.77};offset={.71,.51,.35};}
        if(!garden.plants.empty()){
            auto &p=chosen();
            if(mode>=4 && camera!=5){
                double s=p.size*.01;
                bool part=mode==5;
                double a=p.yaw*.017453292519943295;
                auto turn=[&](Vec v){return Vec{v.x*std::cos(a)-v.z*std::sin(a),v.y,v.x*std::sin(a)+v.z*std::cos(a)};};
                focus=p.position()+Vec{0,1.5,0}+turn(part?Vec{.064,0,0}:Vec{.61,.42,0})*s;
                offset=turn(Vec{.04,camera==3?-.68:camera==4?.92:part?.89:.31,-1.})*
                       (s*(part?.148:camera==0?3.4:camera==1?2.:mature()?1.47:1.24));
            }else if(close && botany::woody(p.kind)){
                double scale=p.size*.01*(p.kind==botany::hazel?.185:1.);
                focus=p.position()+Vec{0,1.32*scale,0};
                offset=Vec{-1.8,.15,-.65}*scale;
                if(close==2)if(auto m=crown()){
                    auto tip=m->source.at(size_t(m->report.limbs)).start;
                    for(auto &part:m->source)if(part.role==forest::Bough::spray && part.start.x<tip.x)tip=part.start;
                    double a=p.yaw*.017453292519943295;
                    auto turn=[&](Vec v){return Vec{v.x*std::cos(a)-v.z*std::sin(a),v.y,v.x*std::sin(a)+v.z*std::cos(a)};};
                    focus=p.position()+turn(tip-Vec{80,12,80})*(scale/16.);
                    offset=turn(Vec{-.67,.12,-.17})*scale;
                }
            }else if(camera==2 || camera==3){
                constexpr double heights[]{7.4,10.,8.5,.56,.56,.42,.94,.58,1.68};
                constexpr double tall[]{10.06,12.44,12.81};
                double h=(p.kind<=botany::birch && (mode || solo)?tall[p.kind]:heights[p.kind])*p.size*.01;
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
    void key(int k,const std::filesystem::path &folder,Terrain &terrain) {
        try {
            message.clear();
            if(k=='B'){resetView();active=false;return;}
            if(k==VK_F1 && !flying && mode<=3){compact=!compact;return;}
            if(k==VK_SPACE){
                if(flying)flying=false;else fly(terrain);
                return;
            }
            if(k==VK_HOME){
                bool resume=flying;
                frameSelection();
                if(resume)fly(terrain);
                return;
            }
            if(flying && k!='C' && k!='U' && k!='G' && k!=VK_TAB && k!=VK_F7)return;
            if(k=='I')compact=false;
            if(k=='E' && mode==5){outline=!outline;return;}
            if(mode==3 || mode==4){
                if(k=='E' && mature()){dial=(dial+1)%Style::dials;return;}
                if(k=='G' || (mature() && (k=='W' || k==VK_OEM_4 || k==VK_OEM_6))){
                    auto old=style;
                    if(k=='G')style.mature=!style.mature;
                    else if(k=='W')style.prepared=!style.prepared;
                    else{
                        auto &v=style.value[dial];
                        int step=int(Style::step[dial]);
                        v=unsigned(std::clamp(int(v)+(k==VK_OEM_4?-step:step),
                                            int(Style::low[dial]),int(Style::high[dial])));
                    }
                    try{commit(garden,index,bare);}catch(...){style=old;throw;}
                    return;
                }
            }
            if(k=='L' || k=='Y' || k=='F'){
                unsigned target=k=='L'?4:k=='Y'?5:3;
                update(garden,index,false,target,choice,target>3 || (mode<4 && solo));
                resetView();
                if(target>3){camera=2;angle=0;}
                if(target==5)outline=false;
                if(target==4 && hidden)message="Q restores the hidden fork";
                close=0;
                return;
            }
            if(k=='Q' && mode==4){
                hidden=!hidden;
                try{commit(garden,index,bare);}catch(...){hidden=!hidden;throw;}
                return;
            }
            if(k=='M'){
                update(garden,index,false,mode>=3?1:(mode+1)%3,choice<=3?choice:0,solo);
                if(close==2)close=0;
                return;
            }
            if(k=='U'){update(garden,index,bare,mode,choice,!solo);return;}
            if(k=='K'){
                update(garden,index,false,mode>=3?mode:1,choice,solo,botany::Kit::load(AuthoredScene::folder()/"parts"));
                message="Reloaded shelf parts";return;
            }
            if(k=='P'){update(garden,index,false,mode>=3?mode:1,(choice+1)%(mode>=3?6:4),solo);return;}
            if(k=='T'){resetView();camera=2;angle=0;close=(close+1)%(mode==1 || mode==3?3u:2u);return;}
            if(k=='C'){resetView();close=0;camera=(camera+1)%6;angle=0;return;}
            if(k=='I'){
                if(garden.plants.empty())return;
                if(mode>=3){role=(role+1)%botany::roles;return;}
                if(crown()){role=(role+1)%5;return;}
                auto start=prepared.words[1+visibleIndex()*8+6];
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
                auto text=mode>=3?settings().save(*orchard.kit,garden):mode?orchard.kit->save(garden,choice):garden.encode();
                std::filesystem::create_directories(folder);
                save::publish(file,{reinterpret_cast<const uint8_t*>(text.data()),text.size()});
                message=mode==2?"Saved sculpted recipe (reference is a view)":"Saved Studio / garden.flora";return;
            }
            if(k==VK_F8 || k=='O'){
                open(k=='O'?AuthoredScene::folder()/"leaves.plan":file);return;
            }
            if(k=='N'){commit({},0,false);resetView();camera=0;angle=0;close=0;return;}
            if(k=='H')return;
            if(k=='J' && mode!=5){update(garden,index,!bare,mode==2?1:mode,choice,solo);return;}
            auto g=garden;
            auto &items=g.plants;
            unsigned sel=index;
            if(k>='1' && k<='9') {
                auto p=initial(k-'1',nextId());
                while(std::ranges::any_of(items,[&](auto &a){return p.x==a.x && p.z==a.z;}))p.z+=50;
                sel=unsigned(items.size());items.push_back(p);
            }else{
                if(items.empty())return;
                if(k==VK_TAB){
                    unsigned next=(index+1)%unsigned(items.size());
                    if(solo)commit(garden,next,bare);else index=next;
                    if(detached){
                        bool resume=flying;
                        frameSelection();
                        if(resume)fly(terrain);
                    }
                    return;
                }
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
        if(flying){
            line(14,14,mint,"%s","FREE CAMERA    WASD Move    Q Down   E Up    Drag / Arrows Look    Wheel Zoom");
            line(14,44,cream,"%s","Shift Fast    Ctrl Slow    Space Edit here    Home Frame    Tab Next    U Isolate    H Hide");
            return;
        }
        if(compact && mode<=3 && !garden.plants.empty()){
            line(14,14,mint,"%s    %s    Space Fly    Home Frame    Tab Next    U Isolate    C Camera    F1 Tools    H Hide",
                botany::names[chosen().kind],detached?"Custom":views[camera]);
            if(mature())line(14,484,cream,"G G1g    W %s    E Next    [ ] %s   %u    B Furniture",
                style.prepared?"Prepared":"Direct",Style::names[dial],style.value[dial]);
            else line(14,484,cream,"%s    F Attached    M Compare    B Furniture",
                mode==3?"G G1f / G1g":mode==2?"Production":mode==1?"Sculpted":"G1d");
            if(!message.empty())line(14,454,sand,"%s",message.c_str());
            return;
        }
        line(14,194,cream,"%s","Space Fly    Drag Look    Wheel Zoom    Home Frame selection    F1 Tools");
        line(14,14,mint,"GARDEN  /  %s   C View    A D Orbit    B Back    H Hide    %d plants    %d definitions",
             detached?"Custom":views[camera],int(garden.plants.size()),int(mode>=3?fine.packet.definitions:prepared.definitions));
        if(!garden.plants.empty()){
            auto &p=chosen();
            line(14,44,cream,"#%u  %s    Seed %u    %u%%    %u deg    XYZ cm  %d  %d  %d",
                 p.id,botany::names[p.kind],p.seed,p.size,p.yaw,p.x,p.y,p.z);
            if(mode>=3){
                auto part=choice?choice-1:p.kind==botany::pine?2:p.kind==botany::birch?1:0;
                auto &n=orchard.kit->native[part];
                if(mode==4){
                    auto &shoot=fine.blocks.at({3,0,p.kind<=botany::birch?p.kind:botany::oak,part,bare,false})->shape.source;
                    unsigned first=2+(mature()?style.value[Style::forks]:0);
                    auto at=first+2*(role%((shoot.size()-first)/2));
                    line(14,134,sand,"I Shoot 1    Stalk #%u on #%u at %.3f   %s #%u on #%u",
                         unsigned(at+1),shoot[at].parent,shoot[at].socket,botany::parts[shoot[at+1].role],
                         unsigned(at+2),shoot[at+1].parent);
                }
                line(14,104,mint,"%s  %u x %u x %u cells    socket (0, 0.5, %u)    %u cells    %s",
                    botany::files[part],n.length,n.height,n.width,n.width/2,n.cells,mode==5?(outline?"E Sampled sheet":"E Native solid"):mode==4?(hidden?"Q Restore fork":"Q Hide fork"):"");
            }
            if(auto model=crown();model && mode==1){
                constexpr const char *names[]{"Leader","Root","Branch","Twig","Spray"};
                auto r=role%(bare?4:5);
                for(unsigned j=0;j<model->source.size();++j){
                    auto &b=model->source[j];
                    if(unsigned(b.role)==r){
                        line(14,74,sand,"I Inspect   %s #%u on #%u    socket %.3f    %d limbs    %d sprays",
                            names[r],j+1,b.parent,b.socket,model->report.limbs,model->report.sprays);
                        break;
                    }
                }
            }
            auto &prepared=mode>=3?fine.packet:this->prepared;
            unsigned pos=visibleIndex();
            if(mode==3)for(unsigned j=0;j<visibleIndex();++j)if(garden.plants[j].kind==botany::hazel)pos+=2;
            auto start=prepared.words[1+pos*8+6];
            unsigned n=prepared.words[start+1],i=start+2+prepared.words[start]*8;
            for(unsigned r=0;r<botany::roles;++r){
                unsigned type=(role+r)%botany::roles;
                bool found=false;
                for(unsigned j=i;j<i+16*n;j+=16)if((prepared.words[j+3]>>24)==type && std::bit_cast<float>(prepared.words[j+13])>-10.){
                    auto mm=[&](unsigned k){return std::bit_cast<float>(prepared.words[j+k])*10.*p.size;};
                    line(14,74,sand,"I Inspect   %s #%u on #%u   %.1f x %.1f x %.1f mm    %u parts",
                        botany::parts[type],prepared.words[j+14],prepared.words[j+15],mm(11)*2,mm(12)*2,mm(7),n);
                    found=true;break;
                }
                if(found)break;
            }
        }
        if(mode==3 || mode==4){
            if(mature())line(14,164,mint,"G G1g    W %s    E Next    [ ] %s   %u",
                style.prepared?"Prepared":"Direct",Style::names[dial],style.value[dial]);
            else line(14,164,mint,"%s","G G1f  /  G1g crown controls");
        }
        constexpr const char *modes[]{"G1d","Sculpted","Production","G1f","Branch","MVX"};
        line(14,294,sand,"%s","F Attached trees    L Branch    Y Part    P Next blade    Q Hide fork    F2 Appearance");
        line(14,324,mint,"M %s   U %s   T Bark / sprays   P Blade %s   K Reload shelf    %u KiB trees",
            mode==3 && mature()?"G1g":modes[mode],solo?"Solo":"All",choice?botany::files[choice-1]:"Species",unsigned(orchard.words.size()/256));
        line(14,354,sand,"%s",message.c_str());
        line(14,384,cream,"%s","Add   1 Oak   2 Pine   3 Birch   4 Daisy   5 Poppy   6 Grass   7 Reed   8 Weed   9 Hazel");
        line(14,414,cream,"%s","Tab Select   +/- Seed   Z X Size   R Rotate   Arrows Move   PgUp Dn Height   Insert Copy   Del Remove");
        line(14,444,mint,"J %s    F7 Save    F8 Load    O Example    N Clear draft    %u KiB prepared",
            bare?"Show leaves":"Bare stems",unsigned(words().size()/256));
    }
};
}
