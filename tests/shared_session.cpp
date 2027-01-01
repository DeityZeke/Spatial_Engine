#include "session_net.hpp"
#include "world_image.hpp"
#include <chrono>
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
using namespace clearing::shared;
using clearing::shared::Action;
using clearing::shared::Channel;
using Clock=std::chrono::steady_clock;

void check(bool ok,std::source_location where=std::source_location::current()) {
    if(!ok)throw std::runtime_error("shared world check "+std::to_string(where.line()));
}
struct Viewer {
    Client client;
    Terrain &t;
    Walker w;
    bool read(){return client.apply(t,w);}
    void act(Action a){check(client.act(a,t,w));}
    void expect(Action a,Verdict v=Verdict::accepted,std::source_location here=std::source_location::current()) {
        check(client.result && client.result->action==a && client.result->result==v,here);
    }
};
// Transport can report a departure and a pending admission before the
// next physical deadline. A seat is reusable, a player identity is not.
void turnover() {
    Authority world(Options{});
    std::array<Link,capacity> seats;
    for(auto &link:seats)check(world.join(link=std::make_shared<Channel>()));
    world.publish();
    auto old=seats[3]->take().frame;
    auto start=Clock::now();
    unsigned refused=0,outOfReach=0,duplicate=0;
    for(unsigned n=0;n<128;++n) {
        seats[3]->close();
        auto replacement=std::make_shared<Channel>();
        if(!world.join(replacement)) {
            ++refused;
            world.tick();
            replacement=std::make_shared<Channel>();
            check(world.join(replacement));
        }
        seats[3]=replacement;
        world.publish();
        auto now=replacement->take().frame;
        check(now && !now->admin && now->population==capacity && now->self.id>old->self.id);
        auto target=world.world().target(now->self.pose);
        if(!target || target->metres>14.)++outOfReach;
        for(auto &p:*now->nearby) {
            check(p.id!=old->self.id);
            if(p.id!=now->self.id && p.pose.eye==now->self.pose.eye)++duplicate;
        }
        old=now;
    }
    std::cout<<"128 replacements, refused "<<refused<<" unreachable "<<outOfReach<<" coincident "<<duplicate
             <<" total_us "<<std::chrono::duration<double,std::micro>(Clock::now()-start).count()<<'\n';
    check(!refused && !outOfReach && !duplicate);
    auto extra=std::make_shared<Channel>();
    check(!world.join(extra) && extra->closed && world.metrics().population==capacity);
}
void direct(Options config,Terrain &one,Terrain &two) {
    Authority world(config);
    auto p=std::make_shared<Channel>(),q=std::make_shared<Channel>();
    check(world.join(p,true) && world.join(q));
    Viewer a{Client(p),one,{}},b{Client(q),two,{}};
    world.publish();
    check(a.read() && b.read());
    check(a.client.frame->nearby==b.client.frame->nearby && a.client.frame->image==b.client.frame->image);
    auto step=[&]{
        world.tick();world.publish();
        check(a.read() && b.read());
        check(a.client.frame->image==b.client.frame->image);
    };
    // Measured edges, local GPU precision, real walk limits and per-seat return.
    using S=SizeComparison;
    constexpr double millimetres[]{1,8,16,62.5,100,250,500,1000};
    check(S::platform.hi.x-S::platform.lo.x==16 && S::platform.hi.z-S::platform.lo.z==16);
    auto departure=b.w;
    b.act(Action::comparison);step();b.expect(Action::comparison);
    check(S::contains(b.w.eye) && !S::contains(a.w.eye) && a.client.frame->nearby->size()==1);
    check(b.w.eye.y==S::standing); // no height jump on the first walking input
    b.act(Action::restore);step();b.expect(Action::restore,Verdict::unavailable);
    for(unsigned i=0;i<8;++i) {
        auto box=S::blocks[i].box();
        check(box.lo.y==S::counter.hi.y && box.lo.z==0);
        if(i)check(box.lo.x>S::blocks[i-1].box().hi.x);
        for(int k=0;k<3;++k) {
            check(std::abs(1000*(box.hi[k]-box.lo[k])-millimetres[i])<1.e-9);
            check(std::abs(1000.*(float(box.hi[k])-float(box.lo[k]))-millimetres[i])<.00025);
        }
        check(b.client.inspectSize(i+1,b.w));step();b.expect(Action::inspectSize);
        check(S::contains(b.w.eye) && b.w.eye.z<0);
    }
    check(b.client.inspectSize(9,b.w));step();
    b.client.move(b.w,1,0,0,true);step();
    check(b.w.eye.y==S::standing && b.w.eye.z<=-.5);
    // Traverse the front aisle clear of the authored bay.
    for(int i=0;i<72;++i) {
        if(i%10==0)b.client.move(b.w,-1,0,0,true);
        step();
    }
    for(int i=0;i<110;++i) {
        if(i%10==0)b.client.move(b.w,0,1,0,true);
        step();
    }
    check(b.w.eye.x>S::origin.x+7 && S::contains(b.w.eye));
    auto &bay=AuthoredScene::installed();
    for(unsigned i=0;i<bay.instances.size();++i) {
        check(b.client.inspectSize(i+10,b.w));step();b.expect(Action::inspectSize);
        check(b.w.eye==bay.view(i).eye+S::origin && S::contains(b.w.eye));
        auto target=bay.target(b.w.eye-S::origin,b.w.forward());
        check(target && target->id==bay.instances[i].id);
        // Walk toward each piece. Even at fast speed the authoritative
        // standing pose must never overlap the counter or occupied cells.
        for(int j=0;j<48;++j) {
            if(j%10==0)b.client.move(b.w,1,0,0,true);
            step();
            check(b.w.eye.y==S::standing && !bay.blocks(b.w.eye-S::origin));
        }
    }
    check(!b.client.inspectSize(10+unsigned(bay.instances.size()),b.w));
    b.act(Action::comparison);step();
    check(b.w.eye==departure.eye && b.w.yaw==departure.yaw && b.w.pitch==departure.pitch);
    check(!b.client.inspectSize(1,b.w));
    // Simultaneous strokes against a parcel have one winner.
    a.act(Action::cut);b.act(Action::cut);step();
    a.expect(Action::cut);b.expect(Action::cut,Verdict::conflict);
    check(one.removed().size()==1 && two.removed().size()==1);
    auto original=a.client.frame;
    b.act(Action::pause);a.act(Action::pause);step();
    b.expect(Action::pause,Verdict::denied);
    check(original->image!=a.client.frame->image && original->image->sharesTerrain(*a.client.frame->image));
    check(one.paused && two.paused);
    auto paused=world.metrics().physical;
    a.act(Action::step);step();
    check(world.metrics().physical==paused+1);
    a.act(Action::save);step();a.expect(Action::save);
    b.act(Action::restore);step();b.expect(Action::restore);
    check(!original->image->sharesTerrain(*a.client.frame->image));
    check(one.removed().empty());
    auto epoch=world.epoch();
    a.act(Action::load);b.act(Action::cut);step();
    check(world.epoch()>epoch && two.removed().size()==1);
    check(!original->image->sharesTerrain(*a.client.frame->image));
    b.expect(Action::cut,Verdict::stale);
    check(world.metrics().physical==paused+1 && one.paused);
    epoch=world.epoch();
    auto bytes=save::read(config.file,save::Budget::largeField);
    auto header=records::openChecked(bytes,save::Budget::largeField);
    check(header.get()==0x31565253 && header.get()==materialSaveVersion);
    header.get();header.get();header.wide();
    check(header.wide()==bay.revision);
    records::Writer mismatch;
    mismatch.data.assign(bytes.begin(),bytes.end()-4);
    mismatch.data.at(24)^=1;
    records::seal(mismatch,save::Budget::largeField);
    save::publish(config.file,mismatch.data,nullptr,save::Budget::largeField);
    a.act(Action::load);step();a.expect(Action::load,Verdict::failed);
    check(world.epoch()==epoch && one.removed().size()==1);
    auto bad=bytes;bad.back()^=1;
    save::publish(config.file,bad,nullptr,save::Budget::largeField);
    a.act(Action::load);step();a.expect(Action::load,Verdict::failed);
    check(world.epoch()==epoch && one.removed().size()==1);
    // Remove the new installation, restoring genuine v5 and v4 layouts.
    auto payload=header.get();
    records::Writer v5;
    v5.data.assign(bytes.begin(),bytes.end()-4);
    v5.data.erase(v5.data.begin()+32,v5.data.begin()+36+payload);
    v5.data[4]=objectSaveVersion;
    records::seal(v5,save::Budget::largeField);
    save::publish(config.file,v5.data,nullptr,save::Budget::largeField);
    a.act(Action::load);step();a.expect(Action::load);
    check(world.epoch()>epoch && one.removed().size()==1 && one.paused);
    epoch=world.epoch();
    records::Writer previous;
    previous.data.assign(v5.data.begin(),v5.data.end()-4);
    previous.data.erase(previous.data.begin()+24,previous.data.begin()+32);
    previous.data[4]=millSaveVersion;
    records::seal(previous,save::Budget::largeField);
    save::publish(config.file,previous.data,nullptr,save::Budget::largeField);
    a.act(Action::load);step();a.expect(Action::load);
    check(world.epoch()>epoch && one.removed().size()==1 && one.paused);
    save::publish(config.file,bytes,nullptr,save::Budget::largeField);
    a.act(Action::oak);step();
    check(a.client.frame->nearby->size()==1 && b.client.frame->nearby->size()==1);
    a.act(Action::shake);step();a.expect(Action::shake);
    auto released=one.timber.foliage.released();
    check(released && two.timber.foliage.released()==0);
    check(!two.timber.foliage.sources().empty());
    auto frozen=a.client.frame;
    b.act(Action::oak);step();
    check(b.client.frame->stamp.revision==frozen->stamp.revision &&
          b.client.frame->fields.pages==frozen->fields.pages && two.timber.foliage.released()==released);
    b.act(Action::plot);step();
    check(two.timber.foliage.clouds().empty());
    for(int i=0;i<4;++i){a.act(Action::chop);step();a.expect(Action::chop);}
    check(frozen->image->sharesTerrain(*a.client.frame->image));
    check(a.client.frame->image->encode()==WorldImage::capture(world.world(),true)->encode());
    check(two.timber.logs().size()==1 && two.timber.stock()>0.);
    a.act(Action::water);step();a.act(Action::pour);step();
    check(one.liquid() && !two.liquid() && b.client.frame->fields.litres==12000.);
    auto wet=a.client.frame;
    b.act(Action::water);step();
    check(b.client.frame->stamp.revision==wet->stamp.revision &&
          b.client.frame->fields.water==wet->fields.water && two.liquid());
    a.act(Action::plot);step();check(!one.liquid() && two.liquid());
    a.act(Action::water);step();
    check(one.liquid() && one.liquid()->checkpoint(one.world())==world.world().liquid()->checkpoint(world.world().world()));
    a.act(Action::save);step();a.expect(Action::save);
    a.act(Action::recover);step();check(!two.liquid());
    // Immutable observation survives mutation and participant retirement.
    original->image->apply(one);
    check(one.removed().size()==1 && !one.paused && one.timber.entries().empty());
    p->close();q->close();world.tick();
    auto raw=std::make_shared<Channel>();
    check(world.join(raw));
    world.publish();
    auto fresh=raw->take().frame;
    Command req{world.epoch(),fresh->self.visit,1,Action::restore};
    req.cell={99999,-10000,0};req.phase=1;
    check(raw->send(req) && raw->send(req));
    req.sequence=2;req.yaw=NAN;check(raw->send(req));
    req.sequence=4;req.yaw=0;check(raw->send(req));
    world.tick();world.publish();
    auto responses=raw->take();
    check(responses.receipts.size()==4 && responses.receipts[0].result==Verdict::conflict &&
          responses.receipts[1].result==Verdict::duplicate && responses.receipts[2].result==Verdict::invalid &&
          responses.receipts[3].result==Verdict::invalid && world.world().removed().size()==1);
    check(raw->send({world.epoch(),fresh->self.visit,3,Action::comparison}));
    world.tick();world.publish();
    auto calibration=raw->take().frame;
    check(raw->send({world.epoch(),calibration->self.visit,4,Action::inspectSize,0,0,{},UINT64_MAX}));
    world.tick();world.publish();
    auto rejected=raw->take();
    check(rejected.receipts.at(0).result==Verdict::invalid &&
          rejected.frame->self.pose.eye==calibration->self.pose.eye && rejected.frame->self.visit==calibration->self.visit);
    for(unsigned i=0;i<backlog;++i)check(raw->send(req));
    check(!raw->send(req));
    world.tick();
    check(world.metrics().peakCommands==4);
    auto output=std::make_shared<Channel>();
    output->deliver(fresh,std::vector<Receipt>(backlog));
    output->deliver(fresh,{responses.receipts.data(),1});
    check(output->closed && output->take().receipts.size()==backlog);
}
void retention() {
    WaterBaseline cache;
    auto page=std::make_shared<const save::Bytes>(WaterBaseline::limit);
    cache.advance({1,5,1},page);
    cache.advance({1,6,1},nullptr);
    check(cache.lookup({1,5+WaterBaseline::horizon,2}).size()==page->size());
    check(cache.lookup({1,4,1}).empty() && cache.lookup({2,6,1}).empty());
    cache.advance({1,6+WaterBaseline::horizon,2},nullptr);
    check(page.use_count()==1);
    cache.advance({1,200,3},page);
    cache.advance({2,201,4},nullptr);
    check(page.use_count()==1);
    cache.advance({2,202,5},std::make_shared<const save::Bytes>(WaterBaseline::limit+1));
    check(cache.lookup({2,203,6}).empty());
}
void network(Options config,Terrain &one,Terrain &two) {
    config.resume=true;
    Host host(config);
    Listener server(host,0,true);
    auto wait=[&](auto done,std::source_location where=std::source_location::current()){
        auto until=Clock::now()+std::chrono::seconds(30);
        while(!done()) {
            if(!host.error().empty())throw std::runtime_error(host.error());
            check(Clock::now()<until,where);
            server.service();
        }
    };
    Remote first(server.port(),one);
    Viewer a{Client(first.channel()),one,{}};
    wait([&]{return a.read();});
    check(a.client.frame->admin && !one.liquid() && a.client.frame->fields.litres==12000. && one.timber.logs().size()==1 && one.paused);
    Id retired{};
    {
        Remote other(server.port(),two);
        Viewer b{Client(other.channel()),two,{}};
        wait([&]{a.read();b.read();return b.client.frame && a.client.frame->population==2;});
        retired=b.client.frame->self.id;
        check(!b.client.frame->admin && !two.liquid() && b.client.frame->fields.litres==12000. && two.timber.logs().size()==1);
        check(server.encodes()==1 && a.client.frame->nearby->size()==2);
        auto together=a.client.frame->nearby;
        auto turn=b.w.yaw+.2;
        b.w.yaw=turn;
        b.client.move(b.w,0,0,0,false);
        wait([&]{
            a.read();b.read();
            for(auto &p:*a.client.frame->nearby)
                if(p.id==retired && p.pose.yaw==turn)return true;
            return false;
        });
        check(a.client.frame->nearby!=together);
        b.act(Action::comparison);
        wait([&]{a.read();return b.read() && SizeComparison::contains(b.w.eye);});
        check(b.client.inspectSize(10,b.w));
        auto view=AuthoredScene::installed().view(0);
        wait([&]{a.read();return b.read() && b.w.eye==view.eye+SizeComparison::origin;});
        b.expect(Action::inspectSize);
        b.act(Action::comparison);
        wait([&]{a.read();return b.read() && !SizeComparison::contains(b.w.eye);});
        // Hold the reader with no application acknowledgement through a burst.
        auto before=host.metrics().physical;
        a.act(Action::water);
        wait([&]{return a.read() && a.client.result && a.client.result->action==Action::water;});
        check(one.liquid() && one.timber.foliage.clouds().empty());
        a.act(Action::recover);a.act(Action::pause);
        wait([&]{a.read();return !one.paused && !one.liquid() && host.metrics().physical>=before+18;});
        check(server.baselines()>0 && !b.client.channel()->closed);
        wait([&]{return b.read() && !two.paused && !two.liquid() && b.client.frame->physical>=before+18;});
        check(a.client.frame->nearby->size()==1);
        b.act(Action::save);
        wait([&]{return b.read() && b.client.result && b.client.result->action==Action::save;});
        b.expect(Action::save,Verdict::denied);
        auto pos=b.w.eye;
        b.client.move(b.w,0,0,1,false);
        wait([&]{b.read();return b.w.eye.y>pos.y+.2;});
        wait([&]{b.read();return b.client.frame->physical>=before+48;});
        check(b.w.eye.y<=pos.y+1.01);
    }
    wait([&]{a.read();return a.client.frame->population==1;});
    Remote again(server.port(),two);
    Viewer c{Client(again.channel()),two,{}};
    wait([&]{a.read();return c.read();});
    check(c.client.frame->self.id>retired && !c.client.frame->admin && !two.liquid());
    // A new generation must not inherit water or clouds from the previous visit.
    auto generation=a.client.frame->stamp.generation;
    a.act(Action::load);
    wait([&]{a.read();c.read();return a.client.frame->stamp.generation>generation &&
        a.client.frame->stamp.generation==c.client.frame->stamp.generation;});
    check(!one.liquid() && !two.liquid() && one.paused && c.client.frame->fields.litres==12000.);
    a.act(Action::water);c.act(Action::oak);
    wait([&]{a.read();c.read();return one.liquid() && !two.timber.foliage.clouds().empty();});
    check(!two.liquid() && one.timber.foliage.clouds().empty());
    auto roster=a.client.frame->nearby;
    auto published=a.client.frame->stamp;
    wait([&]{a.read();c.read();return a.client.frame->stamp.serial>published.serial;});
    check(a.client.frame->nearby==roster);
    auto oldWater=one.liquid()->checkpoint(one.world());
    auto priorReturns=server.waterReturns();
    a.act(Action::plot);
    wait([&]{a.read();c.read();return !one.liquid();});
    check(!a.client.frame->fields.water && a.client.frame->nearby!=roster);
    a.act(Action::water);
    wait([&]{a.read();c.read();return one.liquid()!=nullptr;});
    check(a.client.frame->stamp.revision==published.revision && server.waterReturns()==priorReturns+1);
    check(oldWater==one.liquid()->checkpoint(one.world()));
    // Unsupported wire versions, recipe mismatches and fabricated proofs
    // must close only the sender.
    enum Fault { versionMismatch,recipeMismatch,objectsMismatch,materialsMismatch,fakeProof };
    for(auto fault:{versionMismatch,recipeMismatch,objectsMismatch,materialsMismatch,fakeProof}) {
        net::Transport bogus;
        auto peer=bogus.connect("localhost",server.port());
        records::Writer w;w.put(1);w.put(protocol-(fault==versionMismatch));
        w.put(recipe+(fault==recipeMismatch));w.put(config.seed);
        w.wide(AuthoredScene::installed().revision^(fault==objectsMismatch));
        w.wide(MaterialScene::fingerprint()^(fault==materialsMismatch));
        check(bogus.send(peer,w.data));
        if(fault==fakeProof) {
            records::Writer ack;ack.put(4);ack.wide(99);ack.wide(1);ack.wide(1);
            check(bogus.send(peer,ack.data));
        }
        wait([&]{
            a.read();c.read();
            for(auto &e:bogus.poll())if(e.kind==net::Event::disconnected)return true;
            return false;
        });
    }
    check(server.rejected()==5 && !first.channel()->closed && !again.channel()->closed);
    // Stop applying, but keep sending valid requests. Once the result
    // allowance is exhausted, the peer must not pin a slot for the 20 s
    // acknowledgement timeout. The operator must continue receiving frames.
    wait([&]{a.read();c.read();return host.metrics().population==2 && a.client.frame->population==2;});
    // Receive exactly one proof without applying it. No further request
    // after overflow should be needed to release the transport slot.
    wait([&]{a.read();return bool(c.client.channel()->take().frame);});
    auto begin=Clock::now();
    auto issued=host.metrics().commands;
    auto prior=a.client.frame->stamp.serial;
    for(unsigned i=0;i<=backlog;++i) {
        c.act(Action::pause);
        if(i%4==3)wait([&]{a.read();return host.metrics().commands>=issued+i+1;});
    }
    while((!c.client.channel()->closed || host.metrics().population!=1) && Clock::now()-begin<std::chrono::seconds(3)){
        a.read();server.service(5);
    }
    std::cout<<"held commands "<<host.metrics().commands-issued<<" remaining "<<host.metrics().population<<" held overflow closed "<<c.client.channel()->closed.load()<<" elapsed_ms "
             <<std::chrono::duration<double,std::milli>(Clock::now()-begin).count()<<'\n';
    check(c.client.channel()->closed && !a.client.channel()->closed && a.client.frame->stamp.serial>prior && host.metrics().population==1);
    check(server.rejected()==5 && host.metrics().commands==issued+backlog+1);
    auto m=host.metrics();
    std::cout<<"ticks "<<m.ticks<<" physics "<<m.physical<<" peer acknowledgements "<<m.confirmed
             <<" encodes "<<server.encodes()<<" baseline hits "<<server.baselines()<<" peak debt "<<m.peakDebt<<'\n';
}
}
int main() try {
    Options options;
    options.file=std::filesystem::temp_directory_path()/("p1-session-"+std::to_string(Clock::now().time_since_epoch().count())+".srv");
    Terrain a,b;
    populate(a,options.seed);populate(b,options.seed);
    retention();
    direct(options,a,b);
    network(options,a,b);
    turnover();
    std::filesystem::remove(options.file);
} catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
