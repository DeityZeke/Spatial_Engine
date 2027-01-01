#include "river_mill.hpp"
#include "terrain.hpp"
#include <charconv>
#include <iostream>
#include <numbers>
#include <string_view>

using namespace clearing;
using namespace clearing::shared;

int main(int argc,char **argv) try {
    if(argc<2 || std::string_view(argv[1])=="--help") {
        std::cout<<"mill_author [--read plan] [operations...] [--save plan]\n"
                   "  --add ID X Z degrees     --clone ID newID X Z degrees\n"
                   "  --near ID newID          search for a supported duplicate nearby\n"
                   "  --move ID X Z degrees    --remove ID\n"
                   "  --tune ID radius inertia area upstreamKg downstreamKg loadNm brakeNm slots\n";
        return argc<2?2:0;
    }
    Terrain terrain;
    terrain.populate(true,true,3701,true,Uplands::Recipe::wild,Geology::Layout::riverlands);
    MillPlan plan;
    int pos=1;
    auto arg=[&]() {
        if(pos==argc) throw std::invalid_argument("missing argument");
        return argv[pos++];
    };
    auto number=[&]<class T>(T &value) {
        auto first=arg();
        auto last=first+std::string_view(first).size();
        auto parsed=std::from_chars(first,last,value);
        if(parsed.ec!=std::errc{} || parsed.ptr!=last) throw std::invalid_argument("expected a number");
    };
    auto find=[&] {
        unsigned id;
        number(id);
        for(size_t i=0;i<plan.sites.size();++i) if(plan.sites[i].id==id) return i;
        throw std::invalid_argument("unknown mill ID");
    };
    std::filesystem::path output;
    while(pos<argc) {
        std::string_view op=arg();
        if(op=="--read" && pos==2) {
            plan=MillPlan::load(arg());
            RiverMill::validate(terrain,plan.sites);
        } else if(op=="--save") {
            output=arg();
            if(pos!=argc || output.extension()!=".mills") throw std::invalid_argument("finish with --save name.mills");
        } else if(op=="--remove") plan.erase(find());
        else if(op=="--near") {
            size_t i=find();
            unsigned id;
            number(id);
            plan.duplicateNear(terrain,i,id);
        } else if(op=="--add" || op=="--clone" || op=="--move") {
            size_t i=op=="--add"?0:find();
            auto d=op=="--add"?MillPlan::D{}:plan.sites[i];
            if(op!="--move") number(d.id);
            number(d.origin.x);
            number(d.origin.z);
            unsigned degrees;
            number(degrees);
            if(degrees>270 || degrees%90) throw std::invalid_argument("expected 0/90/180/270 degrees");
            d.yaw=(degrees/90)*std::numbers::pi/2;
            d=MillPlan::place(terrain,d);
            if(op=="--move") plan.set(terrain,i,d);
            else plan.insert(terrain,d);
        } else if(op=="--tune") {
            size_t i=find();
            auto d=plan.sites[i];
            number(d.radius); number(d.inertia); number(d.area);
            number(d.upstreamKg); number(d.downstreamKg);
            number(d.loadNm); number(d.brakeNm); number(d.slots);
            plan.set(terrain,i,d);
        } else throw std::invalid_argument("unknown operation, see --help");
    }
    RiverMill::validate(terrain,plan.sites);
    if(!output.empty()) {
        plan.save(output,terrain);
        if(MillPlan::load(output).sites!=plan.sites) throw std::runtime_error("content readback failed");
    }
    for(auto &d:plan.sites) std::cout<<"mill "<<d.id<<" at "<<d.origin.x<<" "<<d.origin.y<<" "<<d.origin.z
        <<" yaw="<<d.yaw<<" radius="<<d.radius<<" area="<<d.area<<" upstream="<<d.upstreamKg
        <<" downstream="<<d.downstreamKg<<" load="<<d.loadNm<<" delay="<<d.slots/240.<<" s\n";
    return 0;
} catch(const std::exception &e) {
    std::cerr<<"Rejected: "<<e.what()<<'\n';
    return 1;
}
