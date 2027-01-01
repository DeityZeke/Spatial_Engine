// Physical intervals at fixed 60 Hz, with a 20 Hz embedded publication barrier.
// Times are inclusive wall times. Command ticks include the normal physical step.
#include "shared_world.hpp"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <map>
#include <stdexcept>

namespace {
using namespace clearing;
using namespace clearing::shared;
using clearing::shared::Action;
using Clock=std::chrono::steady_clock;
std::map<std::string,std::vector<double>> times;
double us(Clock::time_point t){return std::chrono::duration<double,std::micro>(Clock::now()-t).count();}
void check(bool result){if(!result)throw std::runtime_error("workload precondition");}
struct Viewer {
    Client c{std::make_shared<clearing::shared::Channel>()};
    Walker w;
    Terrain t;
    Viewer(Authority &host,bool admin) {
        populate(t,3701);
        check(host.join(c.channel(),admin));
    }
};
void study(Options options) {
    auto zero=Clock::now();
    Authority host(options);
    times["startup/authority"].push_back(us(zero));
    std::vector<std::unique_ptr<Viewer>> all;
    auto sample=[&](std::string label,int count,bool force=false) {
        auto &tick=times[label+"/tick"], &publish=times[label+"/publish"],
             &apply=times[label+"/apply_all"], &total=times[label+"/complete"];
        for(auto *v:{&tick,&publish,&apply,&total})v->reserve(v->size()+count);
        for(int i=0;i<count;++i) {
            auto start=Clock::now();
            host.tick();
            tick.push_back(us(start));
            if(force || i%3==0) {
                auto p=Clock::now();
                host.publish();
                publish.push_back(us(p));
                if(!all.empty()) {
                    p=Clock::now();
                    for(auto &v:all)check(v->c.apply(v->t,v->w));
                    apply.push_back(us(p));
                }
            }
            total.push_back(us(start));
        }
    };
    auto join=[&] {
        auto start=Clock::now();
        all.emplace_back(std::make_unique<Viewer>(host,all.empty()));
        times["startup/client"].push_back(us(start));
        sample("admit",1,true);
    };
    auto action=[&](Action op,unsigned i=0) {
        auto &v=*all.at(i);
        auto start=Clock::now();
        check(op==Action::visit?v.c.visit(unsigned(stationIndex(unsigned(Trial::wheel))),v.t,v.w):
              op==Action::operate?v.c.operate(' ',v.t,v.w):v.c.act(op,v.t,v.w));
        auto submitted=us(start);
        std::string task=std::string("command_")+name(op);
        sample(task,1,true);
        times[task+"/submit"].push_back(submitted);
        if(!v.c.result || v.c.result->action!=op || v.c.result->result!=Verdict::accepted)
            throw std::runtime_error(task+" rejected");
    };
    using enum Action;
    sample("idle0",1200);
    join();
    sample("idle1",1200);
    join();join();join();
    sample("idle4",1200);
    for(int i=0;i<4;i++)action(workshop,i);
    sample("cold4",1200);
    action(plot);
    for(auto side:{leftPier,rightPier}) {
        action(cut);action(stone);action(side);action(stone);action(plot);
    }
    action(oak);action(shake);
    for(int i=0;i<4;i++)action(chop);
    sample("fall",180);
    sample("settle",60);
    action(oak);action(gather);action(workshop);
    for(int i=0;i<8;i++){action(timber);action(timber);}
    for(int i=0;i<5;i++)action(process);
    action(bench);action(ignite);
    sample("burn4",1200);
    action(cistern);action(cup);action(valve);
    sample("burn_tap4",180);
    action(valve);action(cup);action(bench);action(decant);action(dose);
    for(int i=0;i<4;i++)action(plot,i);
    sample("away4",600);
    action(bench);
    check(all[0]->c.frame->workshop.hearth.plateC>12);
    // The wheel owns a separate controlled water supply. Its timing overlaps
    // the installed owners but does not imply a hydraulic connection.
    action(visit);action(operate);action(bench);
    action(water,1);action(pour,1);action(oak,2);
    action(cistern);action(valve);
    for(int i=0;i<8;i++) {
        action(cut,3);
        sample("combined4",75);
        action(restore,3);
    }
    action(valve);action(bench);
    for(auto &v:all)check(v->c.frame->population==4);
    auto hot=all[0]->c.frame->workshop.hearth;
    check(hot.burning && hot.transferKg>0 && host.world().liquid());
    action(pause);action(save);action(load);
    action(bench);check(all[0]->c.frame->workshop.hearth==hot);
    action(visit);check(all[0]->c.frame->sample.steps>0);
    std::cerr<<"wheel steps "<<all[0]->c.frame->sample.steps<<" checkpoint bytes "
             <<std::filesystem::file_size(options.file)<<" hot ticks "<<hot.ticks
             <<" plate C "<<hot.plateC<<" tank kg "<<hot.reservoirKg<<" pan kg "<<hot.panKg<<"\n";
    action(pause);
    for(auto &v:all)v->c.channel()->close();
    all.clear();
    sample("retire",1,true);
    sample("combined0",600);
    check(!host.metrics().population && host.installation().view(RiverWorkshop::origin,0).hearth.ticks>hot.ticks);
}
}
int main() try {
    Options o;
    o.file=std::filesystem::temp_directory_path()/("timed-site-"+std::to_string(Clock::now().time_since_epoch().count())+".srv");
    study(o);
    std::filesystem::remove(o.file);
    std::cout<<"scope,n,p50_us,p95_us,p99_us,max_us,over_16667us\n";
    for(auto &[key,v]:times)if(!v.empty()) {
        std::sort(v.begin(),v.end());
        auto q=[&](size_t p){return v[(p*v.size()+99)/100-1];};
        std::cout<<key<<','<<v.size()<<','<<q(50)<<','<<q(95)<<','<<q(99)<<','<<v.back()<<','
                 <<(v.end()-std::upper_bound(v.begin(),v.end(),16666.667))<<'\n';
    }
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
