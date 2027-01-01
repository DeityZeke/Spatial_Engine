#pragma once
#include "shared_world.hpp"
#include <numbers>

namespace clearing::shared {
// Only the embedded Studio owns a plan. It edits detached definitions,
// never live mill state. The command channel carries typed values only.
class MillStudio {
    MillPlan plan;
    std::filesystem::path file;
    size_t selected{};
    unsigned highWater{};
    int field{};
    bool editing{};
    std::string feedback;
    struct Submission {
        MillPlan plan;
        size_t selected;
        Id generation,receipt;
        std::string message;
    };
    std::optional<Submission> pending;
    static constexpr int fields=11;
    static constexpr double quarter=std::numbers::pi*.5;
    void preview(Client &client,const Walker &w,MillPlan candidate,size_t i,std::string message) {
        if(candidate.sites.empty())throw std::invalid_argument("Keep at least one mill in Studio.");
        if(!client.previewMills(candidate.sites,unsigned(i),w))
            throw std::runtime_error("Command queue full. Try again.");
        pending=Submission{std::move(candidate),i,client.frame->stamp.generation,
                           client.result?client.result->sequence:0,std::move(message)};
        feedback="Checking placement and connections...";
    }
    static MillPlan::D adjusted(MillPlan::D d,int row,int step) {
        switch(row) {
        case 0:d.radius+=step*.01;break;
        case 1:d.loadNm+=step;break;
        case 2:d.inertia+=step*.5;break;
        case 3:d.area+=step*.05;break;
        case 4:d.upstreamKg+=step*20;break;
        case 5:d.downstreamKg+=step*20;break;
        case 6:d.slots=unsigned(int(d.slots)+step*10);break;
        case 7:d.brakeNm+=step*10;break;
        case 8:d.yaw=quarter*((int(std::round(d.yaw/quarter))+step+4)%4);break;
        case 9:d.origin.x+=step;break;
        case 10:d.origin.z+=step;break;
        }
        return d;
    }
public:
    explicit MillStudio(const Options &options) {
        if(!options.studio)return;
        file=options.file.parent_path()/"river-mills.aslw";
        plan=MillPlan::load(RiverMill::path());
        if(plan.sites.empty())throw std::invalid_argument("Studio needs at least one mill");
        for(auto &d:plan.sites)highWater=std::max(highWater,d.id);
        feedback="Editing a copy. Changes restart only this test world.";
        editing=true;
    }
    bool active() const {return editing;}
    void play() {editing=false;}
    void finish(const Client &client) {
        if(!pending)return;
        if(client.frame->stamp.generation!=pending->generation) {
            plan=std::move(pending->plan);
            for(auto &d:plan.sites)highWater=std::max(highWater,d.id);
            selected=pending->selected;
            feedback=std::move(pending->message);
            pending.reset();
        } else if(client.result && client.result->sequence>pending->receipt &&
                  client.result->action==Action::previewMills && client.result->result!=Verdict::accepted) {
            feedback=std::string("Preview rejected. ")+name(client.result->result);
            pending.reset();
        }
    }
    bool handle(Client &c,Terrain &land,const Walker &w,int key) {
        if(file.empty() || !c.frame || !c.frame->authoring)return false;
        if(pending)return true;
        if(key==VK_F6) {
            editing=!editing;
            if(!editing)return true;
            if(c.frame->millVisible && c.frame->millIndex<plan.sites.size()) {
                selected=c.frame->millIndex;
                if(plan.sites[selected]==c.frame->mill.definition)return true;
            }
            // A checkpoint or a laboratory visit can put the player
            // outside the current draft. Bring back the selected object.
            key=VK_RETURN;
        }
        if(!editing)return false;
        if(key>='0' && key<='9') {
            play();
            return false;
        }
        try {
            auto candidate=plan;
            size_t index=selected;
            std::string info="Placement and drive checked. Fresh instance ready.";
            switch(key) {
            case VK_UP:field=(field+fields-1)%fields;return true;
            case VK_DOWN:field=(field+1)%fields;return true;
            case VK_LEFT:case VK_RIGHT:{
                auto d=adjusted(plan.sites.at(index),field,key==VK_LEFT?-1:1);
                candidate.set(land,index,MillPlan::place(land,d));
                break;
            }
            case VK_TAB:case VK_F2:case VK_OEM_6:index=(index+1)%plan.sites.size();break;
            case VK_F1:case VK_OEM_4:index=0;break;
            case VK_RETURN:break;
            case VK_DELETE:candidate.erase(index);index=0;break;
            case VK_INSERT:{
                if(candidate.sites.size()>=RiverMill::capacity)
                    throw std::invalid_argument("Both sites occupied. Remove a site before duplicating.");
                auto d=plan.sites.at(index);
                d.id=highWater+1;
                // Offer a surveyed, free landing. The normal placement
                // checks still apply, including support and tree clearance.
                bool first=std::hypot(d.origin.x+480,d.origin.z+106)>160.;
                d.origin=first?Vec{-480,0,-106}:Vec{-480,0,-298};
                candidate.insert(land,MillPlan::place(land,d));
                index=candidate.sites.size()-1;
                break;
            }
            case VK_F7:
                std::filesystem::create_directories(file.parent_path());
                plan.save(file,land);
                feedback="Saved Studio / river-mills.aslw";
                return true;
            case VK_F8:
                candidate=MillPlan::load(file);
                RiverMill::validate(land,candidate.sites);
                index=0;
                info="Loaded Studio / river-mills.aslw";
                break;
            default:return true;
            }
            preview(c,w,std::move(candidate),index,std::move(info));
        } catch(const std::exception &e) {feedback=std::string("Rejected    /    ")+e.what();}
        return true;
    }
    int click(int x,int y) {
        if(!editing || x<14 || x>260 || y<100 || y>=100+fields*29)return 0;
        field=(y-100)/29;
        return x<49?VK_LEFT:x>215?VK_RIGHT:VK_NONAME;
    }
    void hud(auto line) const {
        constexpr auto cream=RGB(250,247,229),mint=RGB(141,237,212),sand=RGB(255,204,130);
        const auto &d=plan.sites.at(selected);
        line(14,14,mint,"MILL STUDIO     /     #%u     /     %u of %u     /     F6 Test world",
             d.id,unsigned(selected+1),unsigned(plan.sites.size()));
        line(14,43,cream,"Origin  %.2f   %.3f   %.2f m      Stone footings    Oak rotor    Iron shaft    Stone load",
             d.origin.x,d.origin.y,d.origin.z);
        line(14,72,sand,"%.80s",feedback.c_str());
        auto row=[&](int i,const char *label,const char *format,double value) {
            auto color=i==field?sand:cream;
            auto y=100+i*29;
            line(14,y,color,"%s"," - ");
            line(49,y,color,"%s%s",i==field?"> ":"",label);
            line(143,y,color,format,value);
            line(222,y,color,"%s"," + ");
        };
        row(0,"Radius","%.2f m",d.radius);
        row(1,"Load","%.0f Nm",d.loadNm);
        row(2,"Inertia","%.1f",d.inertia);
        row(3,"Area","%.2f m2",d.area);
        row(4,"Source","%.0f L",d.upstreamKg);
        row(5,"Basin","%.0f L",d.downstreamKg);
        row(6,"Transit","%.0f ms",d.slots*1000./240.);
        row(7,"Brake","%.0f Nm",d.brakeNm);
        row(8,"Yaw","%.0f deg",d.yaw/quarter*90);
        row(9,"World X","%.0f m",d.origin.x);
        row(10,"World Z","%.0f m",d.origin.z);
        line(14,447,cream,"%s","WASD Fly    E / Q Height    Drag Look    Tab Select site    Enter Restart test");
        line(14,477,cream,"%s","Up / Down Select field    Left / Right Adjust    Ins Duplicate    Del Remove");
        line(14,507,mint,"%s","F7 Save draft    F8 Load draft    F6 Edit or play     /     Each edit restarts the test world");
    }
};
} // namespace clearing::shared
