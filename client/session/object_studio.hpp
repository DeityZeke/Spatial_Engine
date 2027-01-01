#pragma once
#include "shared_world.hpp"

namespace clearing::shared {
// Detached editing keeps unvalidated intermediate positions out of live play.
// Enter replaces only the private test world through the checked host path.
class ObjectStudio {
    using Scene=MaterialScene;
    Scene::Plan plan;
    std::filesystem::path path;
    unsigned index{},field{},highWater{};
    unsigned preset{},gallery{};
    bool editing{},enabled{},submitted{},changed{};
    Id generation{},receipt{};
    std::string status;
    void remember() {
        for(auto &p:plan)highWater=std::max(highWater,p.id);
    }
    void check() {
        changed=true;
        try {Scene::validate(plan);status="Supported on workshop pad. Enter to view this draft.";}
        catch(const std::exception &e){status=std::string("Invalid  /  ")+e.what();}
    }
    void preview(Client &client,const Walker &w) {
        Scene::validate(plan);
        if(!client.previewObjects(plan,index,w))throw std::runtime_error("Preview queue full");
        submitted=true;generation=client.frame->stamp.generation;
        receipt=client.result?client.result->sequence:0;
        status="Checking and starting a fresh test world...";
    }
    void duplicate() {
        if(plan.size()>=Scene::capacity)throw std::invalid_argument("Six placements already in use");
        auto candidate=plan;
        auto p=plan[index];p.id=highWater+1;
        for(int j=0;j<2;++j)for(int i=0;i<36;++i) {
            p.x=j?4.1:3.55;
            p.z=-4.45+i*.1;
            candidate.resize(plan.size());candidate.push_back(p);
            try {Scene::validate(candidate);}
            catch(const std::invalid_argument &){continue;}
            plan.swap(candidate);index=unsigned(plan.size()-1);remember();check();return;
        }
        throw std::invalid_argument("No free duplicate slot. Move another part or clear space.");
    }
public:
    explicit ObjectStudio(const Options &options) {
        if(options.studio) {
            plan=Scene::defaults();remember();
            path=options.file.parent_path()/"workshop.plan";
        }
    }
    bool selected() const {return enabled;}
    bool active() const {return editing;}
    void leave(){editing=enabled=false;}
    void finish(const Client &client) {
        if(!submitted)return;
        if(client.frame->stamp.generation!=generation) {
            submitted=changed=false;
            status="Preview ready. F6 for cutting and release.";
        } else if(client.result && client.result->sequence>receipt &&
                  client.result->action==Action::previewObjects) {
            status=std::string("Preview rejected  /  ")+name(client.result->result);
            submitted=false;
        }
    }
    int click(int x,int y) {
        if(!editing || x<14 || x>310 || y<112 || y>=240)return 0;
        field=unsigned(y-112)/32;
        return x<55?VK_LEFT:x>266?VK_RIGHT:VK_NONAME;
    }
    void open(Client &client,const Walker &w) {
        enabled=editing=true;
        try {preview(client,w);}catch(const std::exception &e){status=e.what();}
    }
    bool handle(Client &client,const Walker &w,int key) {
        if(!enabled)return false;
        if(submitted)return true;
        if(key==VK_F6) {
            if(editing && changed){status="Press Enter to apply the draft before playing.";return true;}
            editing=!editing;
            return true;
        }
        if(!editing)return false;
        try {
            auto &p=plan.at(index);
            auto count=unsigned(Scene::library().definitions.size());
            switch(key) {
            case 'B':
            case 'G': {
                if(changed)throw std::invalid_argument("Preview your changes with Enter first.");
                constexpr const char *files[]{"workshop.plan","compare.plan","forms.plan","c3i.plan"};
                constexpr const char *craft[]{"workshop.plan","finishes.plan","shaping.plan","furniture.plan","patio.plan"};
                auto &current=key=='B'?gallery:preset;
                auto next=(current+1)%(key=='B'?std::size(craft):std::size(files));
                auto sites=Scene::readPlan(AuthoredScene::folder()/(key=='B'?craft[next]:files[next]));
                plan.swap(sites);current=unsigned(next);index=field=0;remember();
                changed=true;
                preview(client,w);break;
            }
            case VK_UP:field=(field+3)%4;break;
            case VK_DOWN:field=(field+1)%4;break;
            case VK_LEFT:case VK_RIGHT:{
                int step=key==VK_LEFT?-1:1;
                if(!field)p.definition=(p.definition+count+step)%count;
                else if(field==1)p.x=std::round(p.x*20+step)/20;
                else if(field==2)p.z=std::round(p.z*20+step)/20;
                else p.yaw=(p.yaw+4+step)%4;
                check();break;
            }
            case VK_TAB:index=(index+1)%plan.size();check();break;
            case VK_DELETE:
                if(plan.size()==1)throw std::invalid_argument("Keep one placement");
                plan.erase(plan.begin()+index);index=0;check();break;
            case VK_INSERT:duplicate();break;
            case VK_F7:
                std::filesystem::create_directories(path.parent_path());
                Scene::savePlan(path,plan);status="Saved Studio / workshop.plan";break;
            case VK_F8:{
                auto next=Scene::readPlan(path);Scene::validate(next);
                plan=std::move(next);index=0;remember();check();status="Loaded workshop.plan. Enter to preview.";break;
            }
            case VK_RETURN:preview(client,w);break;
            }
        }catch(const std::exception &e){status=std::string("Rejected  /  ")+e.what();}
        return true;
    }
    void hud(auto line) const {
        constexpr auto mint=RGB(140,238,216),cream=RGB(250,247,229),sand=RGB(255,204,130);
        auto &p=plan.at(index);
        auto &d=Scene::library().definitions.at(p.definition);
        line(14,14,mint,"OBJECT STUDIO    /    #%u    /    %u of %u     /    PgUp   Mills",p.id,index+1,unsigned(plan.size()));
        line(14,44,cream,"Riverlands workshop     Pad + %.2f m     %u occupied cells     %u cells/m",Scene::height,d.object.cells,d.object.scale);
        line(14,74,sand,"%.84s",status.c_str());
        const char *labels[]={"Asset","X","Z","Yaw"};
        for(int i=0;i<4;++i) {
            auto c=i==int(field)?sand:cream;
            int y=112+32*i;
            line(14,y,c,"%s"," - ");
            line(54,y,c,"%s%s",i==int(field)?"> ":"",labels[i]);
            if(i==0)line(143,y,c,"%.16s",d.file.c_str());
            else if(i==3)line(143,y,c,"%u deg",p.yaw*90);
            else line(143,y,c,"%.2f m",i==1?p.x:p.z);
            line(270,y,c,"%s"," + ");
        }
        line(14,414,mint,"%s","V Furnish room    B Shaping gallery    Finish / Cuts / Furniture / Patio / Workshop");
        line(14,444,cream,"%s","G Next layout    Tab Select    Arrows Adjust    Insert Duplicate    Delete Remove    5 cm steps");
        line(14,474,cream,"%s","Enter Preview draft    F7 Save draft    F8 Open draft    F6 Play    PgUp Mills");
        line(14,504,mint,"%s",changed?"Preview shows previous accepted plan. Enter replaces the test world.":"Private test world    /    No edits to player saves");
    }
};
} // namespace clearing::shared
