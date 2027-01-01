#include "shared_world.hpp"
#include "world_image.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <set>
#include <source_location>

namespace {
using namespace clearing;
using namespace clearing::shared;
using clearing::shared::Action;
using Clock=std::chrono::steady_clock;
constexpr unsigned rounds=120,stride=3;
constexpr Walker bookmark{{-205.5,62,-17},0,-1.2};
struct Oracle {
    std::vector<save::Bytes> images;
    save::Bytes end;
};

void check(bool valid,std::source_location where=std::source_location::current()) {
    if(!valid)throw std::runtime_error("observer comparison failed at "+std::to_string(where.line()));
}
double us(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
struct Times {
    std::vector<double> samples;
    double total{};
    void add(double value){samples.push_back(value);total+=value;}
    void print(){
        if(samples.empty()){std::cout<<",0,0,0,0,0";return;}
        std::sort(samples.begin(),samples.end());
        std::cout<<','<<total/samples.size();
        for(auto p:{50u,95u,99u,100u})std::cout<<','<<samples[(p*samples.size()-1)/100];
    }
};
bool same(const Player &a,const Player &b) {
    return a.id==b.id && a.visit==b.visit && a.pose.yaw==b.pose.yaw &&
           a.pose.pitch==b.pose.pitch && length(a.pose.eye-b.pose.eye)==0.;
}
struct View {
    Client client{std::make_shared<shared::Channel>()};
    Walker pose;
    Terrain &copy;
    Player self{};
    std::vector<Player> expected;
    explicit View(Terrain &t):copy(t){}
    void take(){check(client.apply(copy,pose));}
    void send(Action action){check(client.act(action,copy,pose));}
    void accepted(Action action){
        take();
        check(client.result && client.result->action==action && client.result->result==Verdict::accepted);
    }
};

// Each authority starts with the same setup ticks. The zero-reader control
// withdraws the input seat before measurement and never calls publish().
void run(std::vector<std::unique_ptr<Terrain>> &copies,Oracle &oracle,unsigned count,
         bool wet,bool split,bool stall,bool sharedPlans) {
    Options options;
    options.regional=false; // Compare complete images with the original global oracle.
    options.sharedPlans=sharedPlans;
    Authority world(options);
    std::vector<View> views;
    for(unsigned i=0;i<std::max(count,1u);++i){
        if(i==copies.size()){
            auto copy=std::make_unique<Terrain>();
            populate(*copy,options.seed);
            copies.push_back(std::move(copy));
        }
        auto &view=views.emplace_back(*copies[i]);
        check(world.join(view.client.channel(),i==0));
    }
    world.publish();
    auto site=[&](unsigned i){
        if(!i)return Action::oak;
        if(!split || i%3==0)return Action::water;
        return i%3==1?Action::plot:Action::oak;
    };
    for(unsigned i=0;i<views.size();++i){
        views[i].take();
        views[i].send(site(i));
    }
    world.tick();
    world.publish();
    for(unsigned i=0;i<views.size();++i)views[i].accepted(site(i));
    if(wet)views.front().send(Action::shake);
    views.front().send(Action::water);
    world.tick();
    world.publish();
    views.front().accepted(Action::water);
    for(unsigned i=1;i<views.size();++i)views[i].take();
    if(wet){
        views.front().send(Action::pour);
        views.front().send(Action::cut);
    }
    world.tick();
    world.publish();
    for(unsigned i=0;i<views.size();++i){
        auto &v=views[i];
        if(i==0 && wet)v.accepted(Action::cut);
        else v.take();
        v.self=v.client.frame->self;
    }
    if(!count){
        views.front().client.channel()->close();
        views.clear();
    }
    world.tick(); // consume setup proofs and retire the temporary operator
    auto before=world.metrics();
    check(before.population==count && before.rejected==0);
    // Independent spatial oracle for stationary actors. No planner pointers,
    // plan contents or later frame state participate in selecting this list.
    std::set<const std::vector<Player> *> lists;
    size_t listBytes=0,records=0;
    for(auto &v:views){
        auto eye=v.self.pose.eye;
        double x=std::floor(eye.x/32)*32,z=std::floor(eye.z/32)*32;
        for(auto &other:views){
            auto p=other.self.pose.eye;
            if(p.x>=x-32 && p.x<x+64 && p.z>=z-32 && p.z<z+64)v.expected.push_back(other.self);
        }
        auto list=v.client.frame->nearby.get();
        if(lists.insert(list).second){
            listBytes+=sizeof(*list)+list->capacity()*sizeof(Player);
            records+=v.expected.size();
        }
    }
    auto tiles=split?std::min(3u,count):std::min(1u,count);
    check(lists.size()==(sharedPlans?tiles:count));
    Times ticks,publish,apply,delivery;
    Id consumed=0,maxAge=0;
    unsigned activeSteps=0,leafSteps=0;
    double resumed=0;
    for(unsigned r=0;r<rounds;++r){
        for(unsigned j=0;j<stride;++j){
            if(auto w=world.world().liquid();w && w->active())++activeSteps;
            if(world.world().timber.foliage.flying())++leafSteps;
            auto start=Clock::now();
            world.tick();
            ticks.add(us(start));
        }
        if(!count){
            oracle.images.push_back(WorldImage::capture(world.world())->encode());
            continue;
        }
        const bool skip=stall && r>=rounds/3 && r<2*rounds/3;
        const bool recover=stall && r==2*rounds/3;
        const auto tick=before.ticks+stride*(r+1);
        const auto start=Clock::now();
        world.publish();
        publish.add(us(start));
        const auto applying=Clock::now();
        for(unsigned i=0;i<count-unsigned(skip);++i){
            if(recover && i==count-1){
                auto begin=Clock::now();
                views[i].take();
                resumed=us(begin);
            } else views[i].take();
        }
        apply.add(us(applying));
        delivery.add(us(start));
        // Keep all encoding, independent roster walks and checks outside
        // latency measurements. Check even the frames during the stall.
        auto &latest=*views.front().client.frame;
        check(latest.image->encode()==oracle.images.at(r));
        for(unsigned i=0;i<count;++i){
            auto &v=views[i];
            auto &f=*v.client.frame;
            maxAge=std::max(maxAge,tick-f.tick);
            if(skip && i==count-1)continue;
            ++consumed;
            check(f.tick==tick && f.physical==tick && f.population==count && f.admin==(i==0));
            check(f.image==latest.image && f.stamp==latest.stamp && f.stamp.serial==before.frames+r+1);
            check(same(v.self,f.self) && std::ranges::equal(v.expected,*f.nearby,same));
            if(recover && i==count-1)check(WorldImage::capture(v.copy)->encode()==oracle.images.at(r));
        }
    }
    auto after=world.metrics();
    auto plans=after.plans-before.plans,frames=after.frames-before.frames;
    auto projections=after.projections-before.projections,captures=after.captures-before.captures;
    auto proofs=after.confirmed-before.confirmed;
    auto end=world.world().checkpoint(bookmark);
    if(!count)oracle.end=end;
    check(oracle.end==end && after.physical-before.physical==stride*rounds);
    check(frames==(count?rounds:0u) && plans==frames*lists.size() && projections==frames*count);
    Id replaced=0;
    for(auto &v:views){
        replaced+=v.client.channel()->replaced.load();
        check(WorldImage::capture(v.copy)->encode()==oracle.images.back());
    }
    check(replaced==(stall?rounds/3:0u) && consumed+replaced==projections && proofs+count==consumed);
    check(maxAge==(stall?stride*rounds/3:0u) && bool(activeSteps)==wet && bool(leafSteps)==wet);
    std::cout<<(wet?"river_leaves":"idle")<<','<<count<<','<<(split?"split":"together")<<','<<stall<<','
             <<(!count?"control":sharedPlans?"shared":"direct")<<','<<after.ticks-before.ticks<<','
             <<activeSteps<<','<<leafSteps<<','<<frames<<','<<captures<<','<<plans<<','<<records*frames<<','<<listBytes
             <<','<<projections<<','<<consumed<<','<<proofs<<','<<replaced<<','<<maxAge<<','<<resumed
             <<','<<oracle.images.back().size()<<','<<records::checksum(end);
    ticks.print();publish.print();apply.print();delivery.print();
    std::cout<<std::endl;
}
}

int main(){
    try {
        std::cout<<"world,readers,layout,stall,policy,ticks,water_steps,leaf_steps,publications,captures,plans,"
                    "players_built,list_bytes,projections,applied,confirmed,replaced,max_age_ticks,"
                    "resume_us,last_image_bytes,checkpoint_checksum";
        for(auto stage:{"tick","publish","apply_all","delivery_all"})
            for(auto stat:{"mean","p50","p95","p99","max"})std::cout<<','<<stage<<'_'<<stat<<"_us";
        std::cout<<std::fixed<<std::setprecision(3)<<std::endl;
        std::vector<std::unique_ptr<Terrain>> copies;
        for(bool active:{true,false}){
            Oracle oracle;
            run(copies,oracle,0,active,false,false,false);
            for(unsigned n:{1u,2u,8u,16u})for(bool split:{false,true})for(bool stall:{false,true}){
                if((split && n==1) || (stall && n!=16))continue;
                for(bool sharedPlans:{false,true})run(copies,oracle,n,active,split,stall,sharedPlans);
            }
        }
    } catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
}
