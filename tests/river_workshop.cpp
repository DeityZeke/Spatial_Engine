#include "session_net.hpp"
#include <iostream>
#include <source_location>
#include <chrono>
#include <iomanip>

namespace {
using namespace clearing;
using namespace clearing::shared;
using clearing::shared::Action;
using clearing::shared::Channel;
using enum Verdict;
void check(bool valid,std::source_location line=std::source_location::current()) {
    if(!valid)throw std::runtime_error("Workshop check at "+std::to_string(line.line()));
}
struct Seat {
    Link pipe=std::make_shared<Channel>();
    Client c{pipe};
    Terrain t;
    Walker w;
    explicit Seat(Authority &world,bool host) {
        populate(t,3701);
        check(world.join(pipe,host));
    }
    void issue(Action op){check(c.act(op,t,w));}
    void expect(Action op,Verdict expected=accepted,std::source_location line=std::source_location::current()){
        if(!c.result || c.result->action!=op || c.result->result!=expected) {
            std::cerr<<"Expected "<<name(op)<<" "<<name(expected)<<" at "<<line.line()<<" got ";
            if(c.result)std::cerr<<name(c.result->action)<<" "<<name(c.result->result);
            std::cerr<<"\n";
            throw std::runtime_error("unexpected receipt");
        }
    }
    void read(){check(c.apply(t,w));}
    const WorkshopView &view(){return c.frame->workshop;}
};

void reconnect(Options options) {
    options.resume=true;
    Terrain t;
    populate(t,options.seed);
    Walker w;
    Host server(options);
    Listener loop(server,0,false);
    for(int i=0;i<2;++i) {
        Remote receiver(loop.port(),t);
        Client guest(receiver.channel());
        auto wait=[&](bool command) {
            auto end=std::chrono::steady_clock::now()+std::chrono::seconds(20);
            do {
                loop.service(1);
                if(receiver.channel()->closed)throw std::runtime_error(receiver.channel()->error());
                if(!server.error().empty())throw std::runtime_error(server.error());
                if(guest.apply(t,w) && (!command || guest.result))return;
            } while(std::chrono::steady_clock::now()<end);
            throw std::runtime_error("TCP guest timeout");
        };
        wait(false);
        check(!guest.frame->admin && !guest.frame->workshop.visible);
        check(guest.act(Action::bench,t,w));
        wait(true);
        check(guest.frame->workshop.hearth.received && guest.frame->workshop.hearth.fuelJ>0.);
    }
}
void exercise(Options options,bool endurance) {
    options.initialMills=false; // preserve the historical v3 writer and corruption control
    using enum Action;
    Authority host(options);
    Seat a(host,true),b(host,false);
    auto publish=[&] {
        host.publish();a.read();
        if(!b.pipe->closed)b.read();
    };
    auto pump=[&]{host.tick();publish();};
    auto run=[&](Action op,Verdict result=accepted,std::source_location loc=std::source_location::current()){
        a.issue(op);pump();a.expect(op,result,loc);
    };
    publish();
    check(!a.view().visible && !a.view().revision && !a.view().usedParcels);
    b.issue(pause);pump();b.expect(pause,denied);
    run(workshop);run(process,limited);
    run(bench);run(ignite,limited);
    check(a.view().visible && !a.view().hearth.active && !a.view().hearth.received);
    auto origin=a.view().origin;
    auto span=origin+Vec{0,1.,-.5};
    check(host.installation().blocks(span,span+Vec{0,0,1}));
    run(door);
    check(!host.installation().blocks(span,span+Vec{0,0,1}));
    run(door);
    run(plot);run(cut);
    auto first=a.t.removed().back();
    auto [x,y,z]=first;
    auto key=a.t.world().parcel(x,y,z)->highWater();
    auto material=a.t.world().parcelKind(x,y,z);
    auto stock=Geology::inventory(material,1);
    check(stock.volume==1 && stock.mass==a.t.world().inventory().mass);
    a.issue(stone);b.issue(stone);pump();
    a.expect(stone);b.expect(stone,conflict);
    check(a.view().carryingRock && b.view().busy && !b.view().carryingRock);
    b.issue(restore);pump();b.expect(restore,conflict);
    run(save);
    // Saving a checkout must release the lease on restoration.
    {
        auto parked=options;parked.resume=true;
        Authority restored(parked);
        check(!restored.installation().reserved(first) && restored.world().world().inventory().mass==stock.mass);
    }
    run(leftPier);
    {
        auto blocked=host.installation();
        auto id=a.c.frame->self.id;
        std::array bystander{origin+Vec{.8,.5,-3.75}};
        check(!blocked.stone(host.world(),id,a.w,first,key,bystander));
        check(blocked.view(a.w.eye,id).carryingRock && blocked.revision()==host.installation().revision());
        check(blocked.protects({-210,75,-275}) && !blocked.protects(first));
    }
    run(stone);
    check(a.view().blocks[0]==material && !a.view().carryingRock && a.view().usedParcels==1);
    check(host.installation().blocks(origin+Vec{.8,.1,-4.6},origin+Vec{.8,.1,-3.75}));
    auto before=host.installation().checkpoint();
    run(timber,limited);
    check(host.installation().checkpoint()==before);
    run(plot);run(restore,conflict);
    run(cut);run(stone);run(rightPier);run(stone);
    check(a.view().usedParcels==2 && a.t.removed().size()==2 && a.t.world().inventory().volume==2);
    run(oak);run(shake);
    for(int i=0;i<4;++i)run(chop);
    auto tree=a.t.timber.logs().begin()->first;
    auto total=a.t.timber.stock()+a.t.timber.logs().at(tree).volume;
    run(gather,limited);
    unsigned wait=0;
    while(!host.world().timber.logs().at(tree).settled && ++wait<1200)host.tick();
    check(wait<1200);
    publish();
    run(oak);run(gather);
    check(a.view().carryingWood && a.view().usedTimber==.75*.125*.125);
    check(a.t.timber.milledVolume(tree)>=a.view().usedTimber);
    auto credited=a.t.timber.stock();
    check(std::abs(credited+a.t.timber.logs().at(tree).volume-total)<1e-9);
    std::cout<<std::setprecision(15)<<"source "<<tree<<" parcel "<<key<<" "<<Geology::name(material)
             <<" kg "<<stock.mass<<" fall ticks "<<wait<<" gross m3 "<<total<<" stock m3 "<<credited
             <<" log m3 "<<a.t.timber.logs().at(tree).volume<<" carried m3 "<<a.view().usedTimber<<"\n";
    run(workshop);run(timber);
    check(a.view().bridge && !a.view().carryingWood);
    run(leftPier);run(stone,limited); // load prevents loss of the support
    run(save);
    run(workshop);run(timber);run(process);check(a.view().beam);
    run(load);run(workshop);
    check(a.view().bridge && !a.view().beam && a.view().usedParcels==2);
    run(timber);
    // Transfer the recovered beam to the saw.
    run(process);
    check(a.view().beam && !a.view().bridge && !a.view().carryingWood);
    run(leftPier);run(stone);run(plot);run(stone);
    check(a.view().usedParcels==1);
    wait=0;
    while(!host.world().timber.logs().at(tree).settled && ++wait<1200)host.tick();
    check(wait<1200);
    publish();
    run(oak);run(gather);
    run(workshop);
    before=host.installation().checkpoint();
    run(timber,limited);
    check(a.view().carryingWood && host.installation().checkpoint()==before);
    run(gather);
    check(!a.view().carryingWood);
    for(unsigned i=1;i<=4;i++) {
        run(process);
        auto s=a.view().hearth;
        if(i==1)check(s.billet && !s.made);
        if(i==2)check(!s.billet && s.made==4 && s.benchMask==15);
        if(i==3)check(s.handMask==1 && s.benchMask==14);
        if(i==4)check(s.fireMask==1 && s.fuelJ==6300000.);
    }
    run(bench);run(ignite);
    auto lit=a.view().hearth;
    check(lit.active && lit.burning && lit.fuelJ<6300000. && lit.watts>0.);
    run(damper);check(a.view().hearth.flue!=lit.flue);
    run(damper);run(sash);run(door);run(dose);
    run(valve,limited);run(cistern);run(cup);run(valve);
    for(int i=0;i<180;++i)host.tick();
    publish();
    check(a.view().hearth.cupKg>0 && a.view().hearth.reservoirKg<4);
    run(valve);run(cup);run(bench);run(decant);
    check(a.view().hearth.transferKg>0);
    run(pause);
    run(save);
    auto hot=a.view().hearth;
    reconnect(options);
    auto bytes=save::read(options.file,save::Budget::largeField);
    auto reader=records::openChecked(bytes,save::Budget::largeField);
    check(reader.get()==0x31565253 && reader.get()==3);
    auto changed=bytes;
    // Keep the outer world digest valid while corrupting the nested workshop.
    changed.at(36)^=1;
    changed.resize(changed.size()-4);
    records::Writer bad{std::move(changed)};records::seal(bad,save::Budget::largeField);
    save::publish(options.file,bad.data,nullptr,save::Budget::largeField);
    auto gen=host.epoch();
    run(load,failed);
    check(host.epoch()==gen && a.view().hearth==hot);
    save::publish(options.file,bytes,nullptr,save::Budget::largeField);
    a.issue(load);b.issue(cut);pump();a.expect(load);b.expect(cut,stale);
    run(bench);check(a.view().hearth==hot);
    // Re-seal each change to check semantic validation past the checksum.
    for(auto offset:{8,16,32,52}) {
        auto invalid=host.installation().checkpoint();
        // Unsupported rail, wrong tree, wrong east receipt ID, wrong rock.
        invalid[offset]^=1;
        invalid.resize(invalid.size()-4);
        records::Writer forged{std::move(invalid)};records::seal(forged);
        bool refused=false;
        try{(void)RiverWorkshop::restore(host.world(),forged.data,host.metrics().physical);}
        catch(const std::invalid_argument &){refused=true;}
        check(refused);
    }
    std::cout<<"paused checkpoint "<<bytes.size()<<" bytes, water kg tank "<<hot.reservoirKg
             <<" cup "<<hot.cupKg<<" miss "<<hot.missedKg<<" accepted transfer "<<hot.transferKg
             <<" pan "<<hot.panKg<<" evaporated "<<hot.steamKg<<"\n";
    check(std::abs(hot.panKg+hot.steamKg-.25-hot.transferKg)<1e-8);
    // Compare one physical history without seats, with one and two readers,
    // with departure, and after independent checkpoints at different rates.
    options.resume=true;
    Authority unobserved(options),watched(options);
    auto passive=std::make_shared<Channel>();
    check(watched.join(passive,true));
    watched.publish();
    auto seat=passive->take().frame;
    check(passive->send({seat->stamp.generation,seat->self.visit,1,bench}));
    watched.tick();watched.publish();
    seat=passive->take().frame;
    check(seat->workshop.visible && seat->workshop.hearth==hot);
    // Resume a matching paused image through its authorized channel, then
    // retire it before the next 600 steps.
    auto trigger=std::make_shared<Channel>();
    check(unobserved.join(trigger,true));
    unobserved.publish();
    auto start=trigger->take().frame;
    check(trigger->send({start->stamp.generation,start->self.visit,1,pause}));
    check(passive->send({seat->stamp.generation,seat->self.visit,2,pause}));
    watched.tick();unobserved.tick();trigger->close();
    run(pause);
    b.issue(bench);a.issue(plot);
    for(int i=0;i<600;i++) {
        host.tick();watched.tick();unobserved.tick();
        if(i%3==0)host.publish();
        if(i%7==0)watched.publish();
    }
    publish();
    check(!a.view().visible && b.view().visible);
    auto now=b.view().hearth;
    check(unobserved.metrics().population==0 && now.ticks==hot.ticks+601);
    check(now.plateC>hot.plateC && now.fuelJ<hot.fuelJ);
    check(host.installation().checkpoint()==unobserved.installation().checkpoint() &&
          watched.installation().checkpoint()==unobserved.installation().checkpoint());
    check(std::abs(now.consumedKg*16800000+now.fuelJ-6300000)<1.e-5);
    std::cout<<"after "<<now.ticks<<" ticks, burn kg "<<now.consumedKg<<" chemical J "<<now.fuelJ
             <<" room C "<<now.roomC<<" plate C "<<now.plateC<<" flow "<<now.shaftFlow<<" smoke "<<now.smoke<<"\n";
    run(bench);check(a.view().hearth==b.view().hearth);
    b.issue(operate);pump();b.expect(operate,denied);
    // Existing world station administration cannot erase a live workshop.
    check(a.c.operate(0,a.t,a.w)==false);
    run(rightPier);run(stone);run(plot);run(stone);
    run(restore);run(restore);
    check(!a.t.world().count() && a.t.world().inventory().mass==0.);
    b.issue(plot);pump();b.issue(cut);pump();b.issue(stone);pump();
    check(b.view().carryingRock);
    b.pipe->close();pump();
    check(!a.view().usedParcels && !a.view().busy);
    run(restore);
    // A further credit from the same oak can wait while a live quarter burns.
    run(oak);run(gather);run(workshop);run(pause);
    auto burning=a.view().hearth;
    check(burning.burning && burning.fuelJ>0 && burning.benchMask);
    run(process);
    check(a.view().queued && !a.view().carryingWood && a.view().hearth==burning &&
          a.view().usedTimber==2*RiverWorkshop::beamVolume);
    run(save);run(load);run(workshop);
    check(a.view().queued && a.view().hearth==burning);
    run(process);
    check(a.view().queued && a.view().hearth.handMask && a.view().hearth.fuelJ==burning.fuelJ);
    if(endurance) {
        for(int i=0;i<30 && a.view().hearth.fireMask!=4095;++i)run(process);
        check(a.view().hearth.fireMask==4095);
        run(pause);
        for(int i=0;i<550000 && host.installation().view(a.w.eye,1).hearth.burning;++i)host.tick();
        publish();run(pause);
        auto spent=a.view().hearth;
        check(!spent.burning && spent.consumedKg==RiverHearth::beamKg && !spent.fireMask);
        run(process);
        check(!a.view().queued && a.view().spentBeams==1 && !a.view().hearth.made &&
              a.view().hearth.plateC==spent.plateC && a.view().hearth.consumedKg==spent.consumedKg);
        for(int i=0;i<4;++i)run(process);
        run(bench);run(ignite);run(Action::step);
        auto again=a.view().hearth;
        check(again.consumedKg>RiverHearth::beamKg && again.burning);
        run(save);run(load);run(bench);
        check(a.view().hearth==again && a.view().spentBeams==1 &&
              a.view().usedTimber==2*RiverWorkshop::beamVolume);
        std::cout<<"second beam burning, consumed kg "<<again.consumedKg<<" ticks "<<again.ticks<<"\n";
    }
}
}
int main(int argc,char **argv) try {
    Options options;
    if(argc==2 && std::string_view(argv[1])!="--endurance"){options.file=argv[1];reconnect(options);return 0;}
    options.file=std::filesystem::temp_directory_path()/("c3g-world-"+std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count())+".srv");
    exercise(options,argc==2);
    std::filesystem::remove(options.file);
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
