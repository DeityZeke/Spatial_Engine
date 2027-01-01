#include "authored_scene.hpp"
#include "save_file.hpp"
#include <chrono>
#include <iostream>
#include <random>
#include <source_location>

namespace {
using namespace clearing;
using Bay=shared::AuthoredScene;
namespace fs=std::filesystem;
void check(bool condition,std::source_location here=std::source_location::current()) {
    if(!condition)throw std::runtime_error("authored scene check failed on line "+std::to_string(here.line()));
}
void reject(auto call) {
    try{call();}catch(const std::exception &){return;}
    check(false);
}
void close(double a,double b) {check(std::abs(a-b)<1e-11);}
struct Trial {
    fs::path folder=fs::temp_directory_path()/("bay-test-"+std::to_string(std::random_device{}()));
    Trial() {check(fs::create_directory(folder));}
    ~Trial() {
        std::error_code ec;
        for(auto name:{"scene.txt","rail.mvx","chip.mvx"})fs::remove(folder/name,ec);
        fs::remove(folder,ec);
    }
};
void admission() {
    Trial t;
    auto path=t.folder/"scene.txt";
    authored::Object rail,chip;
    unsigned wedge=(2<<12)|17;
    rail.put({-17,0,-16},wedge);
    rail.put({81,0,-16},18);
    chip.scale=256;
    chip.put({0,0,0},inspection::oriented(2,1,3)|19);
    save::publish(t.folder/"rail.mvx",authored::serialize(rail));
    save::publish(t.folder/"chip.mvx",authored::serialize(chip));
    std::vector<Bay::Placement> items{{1,"rail.mvx",4,-1,0},{2,"rail.mvx",5,-1,1},
                                      {3,"chip.mvx",6,-1,0},{4,"chip.mvx",4,1.25,0}};
    auto scene=Bay::savePlan(path,items);
    check(scene.definitions.size()==2 && scene.instances.size()==4);
    auto bytes=save::read(path);
    check(scene.revision==Bay::load(path).revision && items==Bay::read(path));
    auto changed=items;
    changed[1].yaw=2;
    auto replaced=Bay::admit(t.folder,changed);
    check(replaced.revision!=scene.revision && scene.instances.at(1).yaw==1);
    check(scene.instances[0].origin==replaced.instances[0].origin);
    check(scene.instances[0].definition==scene.instances[1].definition);
    constexpr double pitch=1./128;
    auto &m=scene.definitions[0].cubicMetres;
    close(m[17],.5*pitch*pitch*pitch);close(m[18],pitch*pitch*pitch);
    close(scene.definitions[1].cubicMetres[19],.5/256/256/256);
    // The .5 m walker can stand in the .758 m empty span, but clips
    // either end. Quarter-turning the second instance exchanges X and Z.
    check(!scene.blocks({4,.75,-1}) && !scene.blocks({5,.75,-1}));
    check(scene.blocks({3.64,.75,-1}) && scene.blocks({5,.75,-.64}));
    check(!scene.blocks({3,.75,-1}) && scene.blocks({4,.75,1.25}));
    // A rotated wedge occupies z<=x. Touch its bounds near the cut,
    // then move the walker far enough to occupy some of the wedge.
    auto corner=scene.instances.at(2).origin;
    check(!scene.blocks({corner.x+.2/256-.25,.75,corner.z+.8/256+.25}));
    check(scene.blocks({corner.x+.8/256-.25,.75,corner.z+.2/256+.25}));
    for(unsigned i:{0,1}) {
        auto &item=scene.instances[i];
        auto frame=item.frame();
        // A vertical probe sees the ruled surface y=x. Side probes miss
        // the top part cut away by the native inclined plane.
        for(double fraction:{.125,.25,.5,.75,.875}) {
            auto from=frame.point(Vec{-17+fraction,2,-15.5}*pitch);
            auto hit=scene.target(from,{0,-2,0});
            check(hit && hit->word==wedge && hit->id==i+1 && hit->cell==mvx::Key{-17,0,-16});
            close(hit->distance,(2-fraction)*pitch);
            check(!scene.target(from,{0,-1,0},hit->distance-.001));
            for(double height:{.0625,.9375}) {
                auto side=frame.point(Vec{-17+fraction,height,-17}*pitch);
                auto h=scene.target(side,frame.z,.1);
                check(bool(h)==(height<fraction));
            }
        }
    }
    auto view=scene.view(3);
    auto apron=Bay::walkingPosition(view.eye);
    check(view.eye.z>1 && !scene.blocks(apron) && apron.z<1);
    auto from=corner+Vec{.8/256,1,.2/256};
    auto h=scene.target(from,{0,-1,0});
    check(h && h->id==3 && (h->word&4095)==19);
    close(h->distance,1-1./256);
    reject([&]{scene.target({},{});});
    reject([&]{scene.view(4);});
    for(auto bad:std::vector<Bay::Placement>{
        {1,"rail.mvx",6,-2,0},{5,"rail.mvx",4,-1,0},{5,"rail.mvx",5,2.24,1},
        {0,"chip.mvx",6,-2,0},{5,"missing.mvx",6,-2,0},{5,"../rail.mvx",6,-2,0},
        {5,"chip.mvx",8,-2,0},{5,"rail.mvx",6,-2,4},
        {5,"chip.mvx",std::numeric_limits<double>::infinity(),0,0}}) {
        auto plan=items;
        plan.push_back(bad);
        reject([&]{Bay::savePlan(path,plan);});
        check(bytes==save::read(path));
    }
    rail.put({81,0,-16},3);
    save::publish(t.folder/"rail.mvx",authored::serialize(rail));
    check(Bay::load(path).revision!=scene.revision && scene.definitions[0].object.at({81,0,-16})==18);
    save::publish(t.folder/"rail.mvx",mvx::Bytes{1,2,3});
    reject([&]{Bay::load(path);});
    bytes.push_back('x');
    save::publish(path,bytes);
    reject([&]{Bay::read(path);});
}

void reference() {
    auto path=fs::path(__FILE__).parent_path().parent_path()/"examples";
    std::array<Bay::Placement,2> placements{{{31,"Cast_iron_stove.mvx",4,-1,0},
                                             {32,"Cast_iron_stove.mvx",6,-1,3}}};
    using Clock=std::chrono::steady_clock;
    auto begin=Clock::now();
    auto scene=Bay::admit(path,placements);
    auto prepared=Clock::now();
    auto &d=scene.definitions.at(0);
    check(scene.definitions.size()==1 && d.object.cells==843241 && d.object.chunks.size()==497);
    double volume=0;
    for(auto v:d.cubicMetres)volume+=v;
    double cubic=1./128/128/128;
    check(volume>(843241-9332)*cubic && volume<843241*cubic);
    unsigned hits=0;
    std::array<Walker,2> eyes{scene.view(0),scene.view(1)};
    for(auto &eye:eyes)check(!scene.blocks(eye.eye));
    auto query=Clock::now();
    constexpr unsigned n=4096;
    for(unsigned i=0;i<n;++i) {
        auto eye=eyes[i%2];
        eye.yaw+=(int(i%91)-45)*.005;
        if(auto h=scene.target(eye.eye,eye.forward())) {
            check(h->id==31+i%2 && h->definition==0 && d.object.at(h->cell)==h->word);
            ++hits;
        }
    }
    auto end=Clock::now();
    check(hits>n/4 && hits<n);
    std::cout<<"stove pair definitions "<<scene.definitions.size()<<" chunks "<<d.object.chunks.size()
             <<" volume_m3 "<<volume<<" admission_ms "<<std::chrono::duration<double,std::milli>(prepared-begin).count()
             <<" ray_hits "<<hits<<" / "<<n<<" mean_ray_us "
             <<std::chrono::duration<double,std::micro>(end-query).count()/n<<'\n';
}

void profile() {
    using Clock=std::chrono::steady_clock;
    auto root=fs::path(__FILE__).parent_path().parent_path();
    auto folder=root/"examples";
    std::array<Bay::Placement,2> pair{{{31,"Cast_iron_stove.mvx",4,-1,0},
                                      {32,"Cast_iron_stove.mvx",6,-1,3}}};
    std::cout<<"scene,definitions,instances,cell_bytes,instance_and_view_bytes,operation,samples,p50_us,p95_us,p99_us,max_us,hits\n";
    auto row=[&](const char *label,auto factory) {
        Bay scene;
        auto bench=[&](const char *op,int n,auto invoke) {
            std::vector<double> times;
            times.reserve(n);
            unsigned hits=0;
            for(int k=0;k<n;++k) {
                auto start=Clock::now();
                hits+=invoke(k);
                times.push_back(std::chrono::duration<double,std::micro>(Clock::now()-start).count());
            }
            std::sort(times.begin(),times.end());
            size_t bytes=0;
            for(auto &d:scene.definitions)bytes+=sizeof(mvx::Block)*d.object.chunks.size();
            std::cout<<label<<','<<scene.definitions.size()<<','<<scene.instances.size()<<','<<bytes<<','
                     <<scene.instances.size()*(sizeof(Bay::Instance)+sizeof(Walker))<<','<<op<<','<<n<<','
                     <<times[n/2]<<','<<times[n*95/100]<<','<<times[n*99/100]<<','<<times.back()<<','<<hits<<'\n';
        };
        bench("admit",32,[&](int){scene=factory();return true;});
        bench("aim",8192,[&](int k) {
            auto eye=scene.view(k%scene.instances.size());
            eye.yaw+=(k%91-45)*.005;
            return bool(scene.target(eye.eye,eye.forward()));
        });
        bench("stand",8192,[&](int k) {
            auto [lo,hi]=scene.instances[k%scene.instances.size()].bounds;
            return scene.blocks({(lo.x+hi.x)*.5,.75,lo.z-.25+(k%91-45)*.005});
        });
    };
    row("single",[&] {return Bay::admit(folder,std::span(pair).first(1));});
    row("pair",[&] {return Bay::admit(folder,pair);});
    row("shipped",[&] {return Bay::load(root/"game/content/objects/scene.txt");});
}
}
int main(int argc,char **argv) try {
    if(argc==2 && std::string_view(argv[1])=="--profile"){profile();return 0;}
    admission();
    reference();
    return 0;
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
