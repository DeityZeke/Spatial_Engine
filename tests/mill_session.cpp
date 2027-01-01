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
    if(!ok)throw std::logic_error("mill session line "+std::to_string(loc.line()));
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
void run(Options config,const char *plan) {
    using enum Action;
    auto start=Clock::now();
    Authority world(config);
    std::cout<<"new world us "<<us(start)<<"\n";
    PlayerDriver a(world,true);
    world.publish();a.read();
    auto defs=plan?MillPlan::load(plan).sites:RiverMill::authored();
    check(!defs.empty() && a.frame().authoring);
    auto old=world.epoch();
    auto bad=defs;bad.front().radius=99;
    check(a.client.previewMills(bad,0,a.w));world.tick();world.publish();a.read();
    a.expect(previewMills,invalid);check(world.epoch()==old);
    check(a.client.previewMills(defs,0,a.w));world.tick();world.publish();a.read();
    a.expect(previewMills);check(world.epoch()==old+1 && a.frame().mill.definition==defs.front());
    PlayerDriver b(world);
    auto read=[&]{world.publish();a.read();b.read();};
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
                stamp=Clock::now();a.read();b.read();apply.push_back(us(stamp));
            }
            all.push_back(us(begin));
        }
        read();
        std::cout<<label<<"\n";report("tick",ticks);report("publish",pub);report("apply",apply);report("complete",all);
    };
    read();
    check(!b.client.previewMills(defs,0,b.w));
    send(b,advanceMill,denied);
    send(b,gate,unavailable);
    send(b,mill);
    benchTicks("idle",360);
    auto initial=a.frame().mill;
    check(!initial.gate && !initial.transitKg);
    a.issue(gate);b.issue(gate);pump();
    a.expect(gate);b.expect(gate,conflict);
    check(a.frame().mill.gate && a.frame().mill==b.frame().mill);
    go(pause);
    go(Action::step); // a real paused step, preserving packets
    auto flight=a.frame().mill;
    check(flight.transitKg>0 && flight.upstreamKg<initial.upstreamKg);
    if(!plan) {
        // Traverse the shared region while paused. The nearest display
        // changes at the bisector. Both installations must stay published.
        check(defs.size()==3 && a.frame().otherMills.size()==1);
        auto third=a.frame().otherMills.front();
        check(third.definition==defs[2] && third.ticks==0 && !third.gate);
        auto ray=third.definition.origin-b.w.eye;
        int changes=0;
        auto previous=b.frame().mill.definition.id;
        for(int n=0;n<100;++n) {
            b.w.yaw=std::atan2(ray.x,ray.z);
            b.w.pitch=0;
            b.client.move(b.w,n>=20,0,n<20,true);
            pump();
            check(b.frame().otherMills.size()==1);
            auto &main=b.frame().mill;
            auto &other=b.frame().otherMills.front();
            check((main==flight && other==third) || (main==third && other==flight));
            changes+=previous!=main.definition.id;
            previous=main.definition.id;
        }
        check(changes==1 && previous==third.definition.id && a.frame().mill==flight);
        send(b,mill);
        send(b,millNext);
        check(b.frame().otherMills.empty() && b.frame().mill.definition==defs[1]);
        send(b,millNext);
        check(b.frame().mill==third && b.frame().otherMills.at(0)==flight);
        send(b,brake);
        check(!a.frame().mill.brake && a.frame().otherMills.at(0)==b.frame().mill && b.frame().mill.brake);
        send(b,brake);
        send(b,mill);
        std::cout<<"100 crossing frames, both mills retained, "<<changes<<" primary change\n";
    }
    go(collect,limited);
    go(save);
    auto bytes=save::read(config.file,save::Budget::largeField);
    auto r=records::openChecked(bytes,save::Budget::largeField);
    check(r.get()==0x31565253 && r.get()==materialSaveVersion);
    r.take(24);
    auto damaged=bytes;damaged.at(56+r.get())^=1;damaged.resize(damaged.size()-4);
    records::Writer forged{std::move(damaged)};records::seal(forged,save::Budget::largeField);
    save::publish(config.file,forged.data,nullptr,save::Budget::largeField);
    auto gen=world.epoch();
    go(load,failed);
    check(world.epoch()==gen && a.frame().mill==flight);
    save::publish(config.file,bytes,nullptr,save::Budget::largeField);
    go(load);go(mill);
    check(a.frame().mill==flight);
    go(advanceMill);
    check(a.frame().mill.ticks==flight.ticks+60 && a.frame().mill.angle!=flight.angle);
    go(pause);
    benchTicks("one active",360);
    check(a.frame().mill.loadJ>0);
    send(b,mill);send(b,millNext);
    if(defs.size()>1) {
        check(b.frame().mill.definition==defs[1] && !b.frame().mill.gate && !b.frame().mill.ticks);
        send(b,gate);
        benchTicks("two open gates",360);
        check(b.frame().mill.angle!=a.frame().mill.angle && b.frame().mill.loadJ>0);
    }
    go(brake);go(brake);go(loadMill);go(loadMill);go(clutch);go(clutch);
    if(a.frame().mill.gate)go(gate);
    for(int n=0;n<600 && a.frame().mill.transitKg;++n)pump();
    check(!a.frame().mill.transitKg);
    go(pause);
    auto before=a.frame().mill;
    send(b,mill);
    a.issue(collect);b.issue(collect);pump();
    a.expect(collect);b.expect(collect,conflict);
    check(a.frame().carryingWater && !b.frame().carryingWater &&
          std::abs(before.downstreamKg-a.frame().mill.downstreamKg-.25)<1e-8);
    go(save);
    // Remove just the full flask flag while retaining a valid outer checksum.
    // Both wheel checkpoints remain intact. Cross-owner validation must fail.
    auto carried=save::read(config.file,save::Budget::largeField);
    auto record=records::openChecked(carried,save::Budget::largeField);
    check(record.get()==0x31565253 && record.get()==materialSaveVersion);
    record.get();record.get();record.wide();
    check(record.wide()==AuthoredScene::installed().revision);
    auto size=record.get();record.take(size);
    check(record.get()==0 && record.get()==0 && record.get()==defs.size());
    record.get();check(record.get()==1);
    auto missing=carried;
    missing.at(52+size)=0;
    missing.resize(missing.size()-4);
    records::Writer unbalanced{std::move(missing)};records::seal(unbalanced,save::Budget::largeField);
    save::publish(config.file,unbalanced.data,nullptr,save::Budget::largeField);
    gen=world.epoch();go(load,failed);
    check(world.epoch()==gen && a.frame().carryingWater && a.frame().mill.exportKg==.25);
    save::publish(config.file,carried,nullptr,save::Budget::largeField);
    go(load);go(mill);
    check(a.frame().waterWaiting && !a.frame().carryingWater);
    send(b,mill);send(b,collect);
    b.link->close();pump();
    check(a.frame().waterWaiting);
    go(collect);go(collect,limited);
    check(a.frame().mill.exportKg==.25);
    go(deliver,limited);
    go(cistern);go(deliver);go(deliver,limited);
    check(!a.frame().carryingWater && a.frame().workshop.hearth.reservoirKg==4.25);
    go(save);go(load);go(cistern);
    check(a.frame().workshop.hearth.reservoirKg==4.25);
    for(int n=0;n<8;++n) {
        go(mill);go(collect);go(cistern);go(deliver,n==7?limited:accepted);
    }
    check(a.frame().carryingWater && a.frame().workshop.hearth.reservoirKg==6.);
    go(cup);go(valve);go(pause);benchTicks("tap and mill",240);
    go(valve);go(cup);go(deliver);go(bench);go(decant);
    check(a.frame().workshop.hearth.transferKg>0 && a.frame().workshop.hearth.panKg>0);
    go(pause);go(mill);
    auto current=a.frame().mill;
    check(current.exportKg==2.25 && world.installation().waterReceipts()==9);
    start=Clock::now();go(save);std::cout<<"save command us "<<us(start)<<"\n";
    a.issue(load);start=Clock::now();world.tick();auto reload=us(start);
    world.publish();start=Clock::now();a.read();auto copy=us(start);a.expect(load);
    auto m=world.metrics();
    std::cout<<"load tick us "<<reload<<" read "<<m.readUs<<" envelope and mills "<<m.recordsUs
             <<" terrain "<<m.terrainUs<<" stand "<<m.standUs<<" installed owners "<<m.ownersUs
             <<" prepare "<<m.prepareUs<<" client apply "<<copy<<"\n";
    go(mill);check(a.frame().mill==current);
    go(gate);go(pause);go(save);
    auto cold=config;cold.resume=true;cold.studio=false;
    Authority empty(cold);
    // Save commits before the remainder of its unpaused owner interval.
    empty.tick();
    check(empty.metrics().physical==world.metrics().physical);
    for(int i=0;i<240;++i) {
        empty.tick();world.tick();if(i%3==0)read();
    }
    read();
    auto link=std::make_shared<Channel>();check(empty.join(link));empty.publish();
    auto first=link->take().frame;check(!first->authoring);
    check(link->send({first->stamp.generation,first->self.visit,1,mill}));
    empty.tick();empty.publish();pump();
    check(link->take().frame->mill==a.frame().mill);
    check(empty.installation().checkpoint()==world.installation().checkpoint());
    std::cout<<"observer equality, 9 transfers, "<<defs.size()<<" authored mills\n";
    // Simultaneous installations under head alongside the burning range.
    check(a.client.previewMills(defs,0,a.w));pump();a.expect(previewMills);
    go(oak);go(shake);
    for(int i=0;i<4;++i)go(chop);
    check(!a.t.timber.logs().empty());
    for(int i=0;i<1200 && !a.t.timber.logs().begin()->second.settled;++i)pump();
    go(oak);go(gather);go(workshop);
    for(int i=0;i<5;++i)go(process);
    go(bench);go(ignite);
    go(mill);go(collect);go(cistern);go(deliver);go(cup);go(valve);
    b.link=std::make_shared<Channel>();b.client=Client(b.link);
    check(world.join(b.link));read();
    go(mill);send(b,mill);send(b,millNext);
    go(gate);if(defs.size()>1)send(b,gate);
    if(!plan) {
        send(b,millNext);
        send(b,gate);
        send(b,mill);send(b,millNext);
    }
    benchTicks("open gate(s), active range and tap",120);
    check(a.frame().mill.loadJ>0 && b.frame().mill.loadJ>0);
    auto firstMill=a.frame().mill,secondMill=b.frame().mill;
    auto neighbours=a.frame().otherMills;
    if(!plan) {
        check(neighbours.size()==1 && neighbours[0].definition==defs[2] &&
              neighbours[0].loadJ>0 && neighbours[0].transitKg>0 && b.frame().otherMills.empty());
        std::cout<<"third load J "<<neighbours[0].loadJ<<" third race kg "<<neighbours[0].transitKg<<"\n";
    }
    go(cistern);go(valve);go(cup);go(bench);go(decant);
    auto hot=a.frame().workshop.hearth;
    check(hot.burning && hot.consumedKg>0 && hot.transferKg>0 && hot.panKg>0);
    go(pause);go(save);go(load);go(bench);
    check(a.frame().workshop.hearth==hot);
    go(mill);send(b,mill);send(b,millNext);
    check(a.frame().mill.loadJ>=firstMill.loadJ && b.frame().mill.loadJ>=secondMill.loadJ);
    if(!plan)check(a.frame().otherMills.at(0).loadJ>=neighbours[0].loadJ);
    std::cout<<"hot reload plate C "<<hot.plateC<<" pan kg "<<hot.panKg<<" load J "
             <<firstMill.loadJ<<" / "<<secondMill.loadJ<<"\n";
}
}
int main(int argc,char **argv) try {
    Options options;options.studio=true;
    options.file=std::filesystem::temp_directory_path()/("c3h-"+std::to_string(Clock::now().time_since_epoch().count())+".srv");
    run(options,argc==2?argv[1]:nullptr);
    std::filesystem::remove(options.file);
} catch(const std::exception &e){std::cerr<<e.what()<<"\n";return 1;}
