#include "authored_scene.hpp"
#include <charconv>
#include <iostream>

using Scene=clearing::shared::AuthoredScene;

int main(int argc,char **argv) try {
    if(argc<2 || std::string_view(argv[1])=="--help") {
        std::cout<<"place_object [--read PLAN.txt] [operations...] [--save PLAN.txt]\n"
                   "  --add ID FILE.mvx X Z degrees    --move ID X Z degrees\n"
                   "  --clone ID newID X Z degrees      --remove ID\n"
                   "Keep definitions beside the plan. X and Z are metres in the comparison bay.\n"
                   "Use 0/90/180/270 degrees. Worktop x=3.5..6.5 z=1..2.25, floor x=3.1..7.5 z=-5.5..5.5\n";
        return argc<2?2:0;
    }
    int pos=1;
    auto next=[&] {
        if(pos==argc)throw std::invalid_argument("missing argument");
        return argv[pos++];
    };
    auto number=[&]<class T>(T &value) {
        std::string_view arg=next();
        auto end=arg.data()+arg.size();
        auto parsed=std::from_chars(arg.data(),end,value);
        if(parsed.ec!=std::errc{} || parsed.ptr!=end)throw std::invalid_argument("expected a number");
    };
    std::vector<Scene::Placement> items;
    auto find=[&] {
        unsigned id;
        number(id);
        auto i=std::find_if(items.begin(),items.end(),[&](auto &p){return p.id==id;});
        if(i==items.end())throw std::invalid_argument("unknown object ID");
        return i;
    };
    Scene::Path input,output;
    while(pos<argc) {
        std::string_view op=next();
        if(op=="--read" && pos==2) {
            input=next();
            items=Scene::read(input);
        } else if(op=="--save") {
            output=next();
            if(pos!=argc)throw std::invalid_argument("finish with --save PLAN.txt");
        } else if(op=="--remove")items.erase(find());
        else if(op=="--add" || op=="--clone" || op=="--move") {
            Scene::Placement p{};
            auto selected=items.end();
            if(op!="--add") {
                selected=find();
                p=*selected;
            }
            if(op!="--move")number(p.id);
            if(op=="--add")p.file=next();
            number(p.x);number(p.z);
            unsigned degrees;
            number(degrees);
            if(degrees>270 || degrees%90)throw std::invalid_argument("expected 0/90/180/270 degrees");
            p.yaw=degrees/90;
            if(op=="--move")*selected=p;
            else items.push_back(p);
        } else throw std::invalid_argument("unknown operation, see --help");
    }
    auto scene=output.empty()?Scene::admit(input.parent_path(),items):Scene::savePlan(output,items);
    std::cout<<"revision "<<scene.revision<<" definitions "<<scene.definitions.size()
             <<" instances "<<scene.instances.size()<<'\n';
    for(auto &item:scene.instances) {
        auto &d=scene.definitions[item.definition];
        auto size=item.bounds.hi-item.bounds.lo;
        auto centre=(item.bounds.lo+item.bounds.hi)*.5;
        double volume=0;
        for(auto v:d.cubicMetres)volume+=v;
        std::cout<<"object "<<item.id<<" "<<d.file<<" at "<<centre.x<<" "<<item.bounds.lo.y<<" "<<centre.z
                 <<" yaw "<<item.yaw*90<<" size_m "<<size.x<<" "<<size.y<<" "<<size.z<<" cells "
                 <<d.object.cells<<" volume_m3 "<<volume<<'\n';
    }
    return 0;
} catch(const std::exception &e) {
    std::cerr<<"Rejected: "<<e.what()<<'\n';
    return 1;
}
