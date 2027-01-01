#include "session_net.hpp"
#include <chrono>
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
using namespace clearing::shared;
using clearing::shared::Action;
using clearing::shared::Channel;
using enum Verdict;
using Clock=std::chrono::steady_clock;
using namespace std::chrono_literals;
double us(Clock::time_point start) {return std::chrono::duration<double,std::micro>(Clock::now()-start).count();}
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok)throw std::logic_error("material session line "+std::to_string(loc.line()));
}
struct PlayerDriver {
    Link link=std::make_shared<Channel>();
    Client client{link};
    Terrain t;
    Walker w;
    PlayerDriver(Authority &a,bool admin=false) {
        populate(t,3701);
        check(a.join(link,admin));
    }
    void read(){if(!link->closed)check(client.apply(t,w));}
    auto &frame() const{return *client.frame;}
    void issue(Action op){check(client.act(op,t,w));}
    void expect(Action op,Verdict expected=accepted,std::source_location loc=std::source_location::current()) {
        auto &r=client.result;
        if(!r || r->action!=op || r->result!=expected) {
            std::cerr<<"Expected "<<name(op)<<" "<<name(expected)<<" got "<<(r?name(r->result):"no receipt")<<"\n";
            check(false,loc);
        }
    }
};
void report(const char *label,std::vector<double> times) {
    std::sort(times.begin(),times.end());
    std::cout<<label<<" n="<<times.size()<<" us p50/p95/p99/max";
    for(auto p:{50,95,99,100})std::cout<<" "<<times[(p*times.size()-1)/100];
    std::cout<<"\n";
}
void run(Options config) {
    using enum Action;
    Authority world(config);
    PlayerDriver a(world,true);
    world.publish();a.read();
    auto plan=MaterialScene::defaults();
    auto old=world.epoch();
    auto bad=plan;bad.back().id=plan.front().id;
    check(a.client.previewObjects(bad,0,a.w));world.tick();world.publish();a.read();
    a.expect(previewObjects,invalid);check(world.epoch()==old);
    check(a.client.previewObjects(plan,0,a.w));world.tick();world.publish();a.read();
    a.expect(previewObjects);check(world.epoch()==old+1);
    PlayerDriver b(world);
    PlayerDriver *guest=&b;
    auto read=[&]{world.publish();a.read();guest->read();};
    auto pump=[&]{world.tick();read();};
    auto send=[&](PlayerDriver &p,Action op,Verdict v=accepted,std::source_location loc=std::source_location::current()) {
        p.issue(op);pump();p.expect(op,v,loc);
    };
    auto go=[&](Action op,Verdict v=accepted,std::source_location loc=std::source_location::current()) {
        send(a,op,v,loc);
    };
    auto benchTicks=[&](const char *label,int n) {
        std::vector<double> ticks,pub,apply,all;
        for(int i=0;i<n;++i) {
            auto begin=Clock::now();world.tick();ticks.push_back(us(begin));
            if(i%3==0) {
                auto stamp=Clock::now();world.publish();pub.push_back(us(stamp));
                stamp=Clock::now();a.read();guest->read();apply.push_back(us(stamp));
            }
            all.push_back(us(begin));
        }
        read();
        std::cout<<label<<"\n";report("tick",ticks);report("publish",pub);report("apply",apply);report("complete",all);
    };
    read();
    auto visitObject=[&](PlayerDriver &p,unsigned index=0) {
        check(p.client.objects(index,p.w));pump();p.expect(objects);
    };
    check(!b.client.previewObjects(plan,0,b.w));
    visitObject(b);
    go(pause);
    auto clean=*a.frame().objects;
    check(clean==*b.frame().objects && clean.items.size()==4);
    a.issue(cutObject);b.issue(cutObject);pump();
    a.expect(cutObject);b.expect(cutObject,conflict);
    auto edited=*a.frame().objects;
    check(edited.carrying && !b.frame().objects->carrying && edited.items==b.frame().objects->items);
    check(edited.items[0].cuts.size()==1 && edited.items[1]==clean.items[1]);
    check(edited.parcelKg>0 && std::abs(edited.items[0].kg+edited.parcelKg-clean.items[0].kg)<1e-10);
    go(save);go(load);visitObject(a);visitObject(b);
    check(a.frame().objects->waiting && a.frame().objects->items==edited.items);
    send(b,reclaimObject);
    check(b.frame().objects->carrying);
    b.link->close();pump();
    check(a.frame().objects->waiting);
    go(reclaimObject);go(workshop);go(depositObject);
    check(a.frame().objects->storedKg==edited.parcelKg);
    go(depositObject,unavailable);
    visitObject(a);
    go(dropObject);go(Action::step);
    auto falling=*a.frame().objects;
    check(falling.items[0].ticks==1 && falling.items[1]==clean.items[1]);
    go(save);
    // Valid envelope checksums cannot authorize a body older than its
    // world's physical clock, or a substituted material catalogue.
    auto good=save::read(config.file,save::Budget::largeField);
    auto epoch=world.epoch();
    for(bool clock:{false,true}) {
        auto bytes=good;
        if(clock)std::fill_n(bytes.begin()+16,8,0);
        else bytes.at(40)^=1;
        bytes.resize(bytes.size()-4);
        records::Writer forged{std::move(bytes)};
        records::seal(forged,save::Budget::largeField);
        save::publish(config.file,forged.data,nullptr,save::Budget::largeField);
        go(load,failed);
        check(falling==*a.frame().objects && world.epoch()==epoch);
    }
    save::publish(config.file,good,nullptr,save::Budget::largeField);
    auto settle=[&](bool visible){
        if(!visible)go(plot);
        go(pause);
        for(int i=0;i<40;++i)world.tick();
        go(pause);visitObject(a);
        return *a.frame().objects;
    };
    auto observed=settle(true);
    go(load);visitObject(a);
    check(falling==*a.frame().objects);
    auto remote=settle(false);
    check(observed==remote && remote.items[0].ticks>1 && !remote.items[0].speed);
    check(remote.items[1]==clean.items[1]);
    std::cout<<"same tick conflict, reclaim, rack kg "<<remote.storedKg
             <<", observed and remote fall ticks "<<remote.items[0].ticks<<"\n";
    PlayerDriver c(world);
    guest=&c;read();visitObject(c);
    check(remote==*c.frame().objects);
    go(pause);benchTicks("two players, one edited, settled",360);
    send(c,mill);send(c,gate);
    visitObject(a,2);
    auto mug=a.frame().objects->items[2];
    go(cutObject);
    auto parcel=a.frame().objects->parcelKg;
    check(parcel>0 && std::abs(mug.kg-parcel-a.frame().objects->items[2].kg)<1e-10);
    go(workshop);go(depositObject);
    visitObject(a,1);go(dropObject);
    benchTicks("open gate, second release then rest, two edits, two players",360);
    check(c.frame().mill.loadJ>0 && a.frame().objects->items[1].ticks>1);
    check(std::abs(a.frame().objects->storedKg-edited.parcelKg-parcel)<1e-10);
    std::cout<<"ceramic kg "<<parcel<<" combined rack kg "<<a.frame().objects->storedKg
             <<" load J "<<c.frame().mill.loadJ<<"\n";
    go(pause);go(save);
    config.resume=true;config.studio=false;
    Authority restarted(config);
    PlayerDriver returning(restarted);
    restarted.publish();returning.read();
    check(returning.client.objects(2,returning.w));
    restarted.tick();restarted.publish();returning.read();returning.expect(objects);
    check(*returning.frame().objects==*a.frame().objects);
    returning.issue(mill);restarted.tick();restarted.publish();returning.read();
    returning.expect(mill);
    check(returning.frame().mill==c.frame().mill);
    std::cout<<"cold non-Studio resume retained both deliveries, falls and loaded mill\n";
}
}
int main() try {
    Options options;options.studio=true;
    options.file=std::filesystem::temp_directory_path()/("c3i-"+std::to_string(Clock::now().time_since_epoch().count())+".srv");
    run(options);
    std::filesystem::remove(options.file);
} catch(const std::exception &e){std::cerr<<e.what()<<"\n";return 1;}
