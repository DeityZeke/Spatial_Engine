#pragma once
#include "room_layout.hpp"
#include "studio_camera.hpp"

// Presentation recipes only. No scaled placement enters a physical plan.
namespace clearing::shared {
class SampleStudio {
    using M=MaterialScene;
    using Room=RoomLayout;
    static constexpr const char *files[]{"crag","basalt","mossrock","redbed","flagstone","obsidian",
        "marble","quartz","mudrock","ironore","pail","pickaxe"};
    static constexpr const char *pages[]{"Library","Gravel","Boulders","Outcrop","Bank stones","Sizes"};
    unsigned page{},seed=12,index{};
    bool focused{},solo{};
    double orbit{},slope=.38;
    Vec centre{};
    double distance{};
    std::string message;
    std::optional<Walker> flight;
    double rate()const{return distance*.55;}

    void compose(){
        auto state=seed;
        auto roll=[&]{state=state*1664525u+1013904223u;return (state>>8)/16777216.;};
        M::View result;
        std::vector<float> sizes;
        auto add=[&](unsigned which,double x,double y,double z,double metres=0.,unsigned yaw=0){
            auto id=Room::find(std::string(files[which])+".mvx");
            auto box=Room::defs()[id].local;
            auto &item=result.items.emplace_back();
            item.supported=false;
            auto &p=item.pose;
            p.id=unsigned(result.items.size());p.definition=id;p.yaw=yaw;
            auto extent=box.hi-box.lo;
            float k=metres?float(metres/std::max({extent.x,extent.y,extent.z})):1.f;
            sizes.push_back(k);
            auto a=p.frame().point(box.lo)*k,b=p.frame().point(box.hi)*k;
            Vec low{std::min(a.x,b.x),a.y,std::min(a.z,b.z)};
            p.origin=Vec{x,y,z}-Vec{(a.x+b.x)*.5,a.y,(a.z+b.z)*.5};
            p.bounds={p.origin+low,p.origin+a+b-low};
        };
        auto scatter=[&](unsigned kind,double x,double z,double size,double base){
            auto turn=unsigned(4*roll());
            double f=.92+.16*roll();
            add(kind,x,base,z,size*f,turn);
        };
        if(home){
            result=*home;
            sizes.assign(result.items.size(),1.f);
        }else if(page==0){
            // Two rows across the workshop pad. Small objects nearest.
            constexpr unsigned order[]{0,2,6,9,8,7,1,3,11,10,5,4};
            for(int i=0;i<12;++i)add(order[i],i<6?4.:3.25,0,-4.21+.60*(i%6),0,order[i]>=10?1:0);
        }else if(page==1){
            struct Pebble {double x,z,r;};
            std::vector<Pebble> placed;
            for(unsigned i=0;i<16;++i){
                constexpr unsigned kinds[]{7,9,7,4,6,3,8,7};
                double r=.014+.044*roll();
                for(int attempt=0;attempt<128;++attempt){
                    double x=3.65+.48*(roll()-.5);
                    double z=-2.7+.70*(roll()-.5);
                    if(std::any_of(placed.begin(),placed.end(),[&](Pebble p){
                        return std::hypot(x-p.x,z-p.z)<1.1*(p.r+r);
                    }))continue;
                    placed.push_back({x,z,r});
                    add(kinds[i%8],x,0,z,2*r,unsigned(4*roll()));
                    break;
                }
            }
        }else if(page==2){
            scatter(0,10,-4,2.6,-.53);
            scatter(2,9.3,-2.24,1.53,-.48);
            scatter(6,10.1,-5.82,1.16,-.46);
            scatter(0,8.7,-4.56,.91,-.41);
            scatter(2,8.28,-3.64,.8,-.4);
            scatter(9,8.42,-2.74,.53,-.39);
        }else if(page==3){
            for(int i=0;i<7;++i){
                constexpr double heights[]{2.8,4.9,4.2,6.5,5.7,3.3,2.1};
                double x=10+.69*std::cos(i*1.26);
                scatter(1,x,-7.+i*1.27,heights[i],-.89);
            }
            scatter(0,8,-3.4,3.,-.83);
            scatter(8,7.4,-5.3,2.12,-.55);
            scatter(5,8,-1.58,1.78,-.42);
            scatter(9,7.18,-2.1,1.12,-.44);
            scatter(4,7.36,-4.32,1.28,-.4);
        }else if(page==4){
            for(int i=0;i<12;++i){
                constexpr unsigned kinds[]{4,2,6,8,3,7};
                double x=9.45+.59*std::sin(.64*i)+roll()*.68;
                scatter(kinds[i%6],x,-7.35+.62*i,.75+.67*roll(),-.38);
            }
        }else{
            constexpr double lengths[]{.001,.01,.035,.12,.4,1.3,3.,6.};
            constexpr unsigned forms[]{7,9,7,4,0,2,3,1};
            for(unsigned i=0;i<8;++i){
                if(i<5)add(forms[i],3.65,0,-4.+.63*i,lengths[i]);
                else add(forms[i],10,-.4,-4.+4.*(i-5),lengths[i],i%4);
            }
        }
        count=unsigned(result.items.size());
        Room::require(index<count && count<=Room::limit,"Bad stone selection");
        if(solo){
            result.items={result.items.at(index)};
            sizes={sizes.at(index)};
            if(home){
                // Isolate on an unobstructed part of the pad. Preserve
                // native orientation, height and size, and the source pose.
                auto &p=result.items.front().pose;
                auto mid=(p.bounds.lo+p.bounds.hi)*.5;
                Vec shift{3.65-mid.x,0,-3.4-mid.z};
                p.origin=p.origin+shift;
                p.bounds={p.bounds.lo+shift,p.bounds.hi+shift};
            }
        }
        scene=std::move(result);
        scales=std::move(sizes);
        frame();
    }
    unsigned count{};
    const auto &selected()const{return scene->items.at(solo?0:index).pose;}
    void frame(){
        flight.reset();orbit=0;slope=page==0 || page==1 || page==4?.81:.34;
        if(focused || solo){
            auto b=selected().bounds;
            centre=(b.lo+b.hi)*.5;
            auto e=b.hi-b.lo;
            distance=std::max({e.x,e.y,e.z})*(home && (index==0 || index==4)?1.40:1.85);
            slope=home?(index==0?.72:index==1?.24:.55):page==5 && index>=5?.65:.39;
            if(home){
                constexpr double angles[]{.31,.3,.29,.37,-.34,.75,.38,1.1};
                if(index<std::size(angles))orbit=angles[index];
            }
        }else if(home){
            centre={3.65,.31,-2.7};distance=3.42;slope=.91;orbit=-.29;
        }else{
            constexpr Vec centres[]{{3.65,.12,-2.7},{3.66,.02,-2.68},{9.47,.5,-4.},{9.5,2.,-3.},{9.7,.15,-4.}};
            constexpr double ranges[]{3.15,.75,5.3,9.,7.5};
            centre=centres[page];distance=ranges[page];
        }
    }
public:
    bool active{};
    std::optional<M::View> scene,home;
    void household(const Room &layout){
        home=layout.project();
        start();
    }
    std::vector<float> scales;
    void start(){
        if(!scene)compose();
        active=true;message.clear();
    }
    Walker view()const{
        if(flight)return *flight;
        Vec v{std::cos(orbit)*std::cos(slope),std::sin(slope),std::sin(orbit)*std::cos(slope)};
        if(page>=2 && (page!=5 || index>=5))v.x=-v.x;
        return {M::origin+centre+v*distance,std::atan2(-v.x,-v.z),-slope};
    }
    void move(double delta){if(!flight)orbit+=delta;}
    void travel(const bool *keys,double dt){if(flight)studioTravel(*flight,keys,dt,rate());}
    void pointer(double yaw,double pitch,double steps){
        if(!flight)flight=view();
        studioPointer(*flight,yaw,pitch,steps,rate());
    }
    void key(int k,const std::filesystem::path &folder){
        auto next=*this;
        next.message.clear();
        if(k==VK_SPACE){
            if(flight)flight.reset();else flight=view();
            return;
        }
        if(home && k!=VK_TAB && k!=VK_HOME && k!='C' && k!='U')return;
        if(k>=49 && k<=54){
            next.page=k-49;next.focused=next.page==5;next.solo=false;next.index=0;
        }else if(k==VK_TAB){next.index=(index+1)%count;next.focused=true;}
        else if(k==VK_HOME)next.focused=true;
        else if(k=='C'){next.solo=false;next.focused=page==5;}
        else if(k=='U'){next.solo=!solo;next.focused=true;}
        else if(k==VK_OEM_PLUS || k==VK_OEM_MINUS)next.seed=1+(seed+(k==VK_OEM_PLUS?0:65533))%65535;
        else if(k==VK_F7){
            auto record="STONES1 "+std::to_string(page)+" "+std::to_string(seed)+" "+std::to_string(index)+
                " "+std::to_string(focused)+" "+std::to_string(solo)+"\n";
            std::filesystem::create_directories(folder);
            save::publish(folder/"stones.plan",{reinterpret_cast<const uint8_t*>(record.data()),record.size()});
            message="Saved stones.plan";return;
        }else if(k==VK_F8){
            auto bytes=save::read(folder/"stones.plan");
            std::istringstream in(std::string(bytes.begin(),bytes.end()));
            in.imbue(std::locale::classic());
            std::string name;
            Room::require(in>>name>>next.page>>next.seed>>next.index>>next.focused>>next.solo &&
                name=="STONES1" && next.page<6 && next.seed>=1 && next.seed<=65535 &&
                (next.focused || (!next.solo && next.page!=5)),"Invalid stone arrangement");
            in>>std::ws;Room::require(in.eof(),"Trailing stone data");
            next.message="Reopened stones.plan";
        }else return;
        next.compose();
        *this=std::move(next);
    }
    void hud(auto line,const std::string &error)const{
        auto mint=RGB(149,240,210),sand=RGB(255,207,143);
        auto &p=selected();
        auto d=p.bounds.hi-p.bounds.lo;
        if(home){
            line(14,14,mint,"HOUSEHOLD   /   %s   %u of %u    %.0f x %.0f x %.0f mm",
                Room::defs()[p.definition].file.c_str(),index+1,count,1000*d.x,1000*d.y,1000*d.z);
            line(14,44,sand,"%s","F6 Return    Enter Replace room draft with sample    Tab Next    U Isolate    C Group    H Hide");
            line(14,484,mint,"%s",flight?"Space Orbit    WASD Move    Q E Height    Drag Look    Wheel Zoom":
                "Space Fly    A D Orbit    Home Frame    F2 Detail");
            if(!error.empty())line(14,454,sand,"%s",error.c_str());
            return;
        }
        line(14,14,mint,"STONES   /   %s   %u of %u    %s    %.1f x %.1f x %.1f mm    Seed %u",
            pages[page],index+1,count,Room::defs()[p.definition].file.c_str(),1000*d.x,1000*d.y,1000*d.z,seed);
        line(14,44,sand,"%s","1 Library   2 Gravel   3 Boulders   4 Outcrop   5 Bank   6 Size tour    F5 Return    H Hide");
        line(14,484,mint,"%s",flight?"Space Orbit    WASD Move    Q E Height    Drag Look    Wheel Zoom":
            "Space Fly    A D Orbit    Home Frame    Tab Next    C Group    U Isolate    +/- Seed    F7 F8 Save / Open");
        line(14,454,sand,"%s",error.empty()?message.c_str():error.c_str());
    }
};
}
