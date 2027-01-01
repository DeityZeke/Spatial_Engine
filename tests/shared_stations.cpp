#include "session_net.hpp"
#include "wheel_lab.hpp"
#include "suspensions.hpp"
#include <chrono>
#include <iostream>
#include <set>
#include <source_location>

namespace {
using namespace clearing;
using namespace clearing::shared;
using clearing::shared::Action;
using clearing::shared::Channel;
using Clock=std::chrono::steady_clock;
void check(bool ok,std::source_location where=std::source_location::current()) {
    if(!ok)throw std::runtime_error("station check at line "+std::to_string(where.line()));
}
unsigned indexOf(Trial id) {
    for(unsigned i=0;i<stations.size();++i)if(stations[i].id==id)return i;
    throw std::runtime_error("missing station");
}

// Establish the physical precondition for each key that refuses a fresh trial.
void prepare(Laboratory &a,unsigned i,char key) {
    using enum Trial;
    auto op=[&](int k){check(a.operate(i,k));};
    auto play=[&](unsigned ticks) {
        op(' ');
        while(ticks--)a.advance();
        op(' ');
    };
    switch(stations[i].id) {
    case oakStock:op('X');break;
    case gate:play(60);break;
    case leverWater:case shelf:case traction:op('K');break;
    case pipe:op(key=='B'?'V':'J');break;
    case tank:op('B');break;
    case shaft:op('K');break;
    case heat:op(key=='B'?'X':'C');break;
    case core:op(key=='C'?'V':'X');break;
    case stock:op('R');break;
    case exterior:case diffusion:play(3);break;
    case blockEdit:op('X');break;
    case workshop:op('V');break;
    case firewood:op('V');op('V');op('V');op('V');break;
    default:throw std::runtime_error("unexpected cold refusal");
    }
}

void catalogue() {
    unsigned requests=0,prepared=0;
    std::set<Trial> seen;
    std::set<std::pair<int,int>> sites;
    for(unsigned i=0;i<stations.size();++i)try {
        auto &s=stations[i];
        check(seen.insert(s.id).second && sites.emplace(s.x,s.z).second);
        for(unsigned j=0;j<i;++j)check(std::hypot(s.x-stations[j].x,s.z-stations[j].z)>24.);
        check(*s.title && *s.category && *s.ids && *s.controls);
        Laboratory a,b;
        auto cold=a.inspect(i);
        check(a.empty() && !cold.running && !cold.failed && !cold.steps);
        check(!a.operate(i,256) && !a.operate(i,'1'));
        check(a.operate(i,' '));
        for(unsigned t=0;t<8;++t)a.advance();
        auto sample=a.inspect(i);
        check(!sample.failed && sample.steps==8);
        auto lines=readingsFor(i,sample);
        for(auto &line:lines)check(!line.empty() && line.size()<=75);
        records::Writer data;
        a.write(data);
        records::Reader r{data.data};
        b.restore(r);
        check(r.rest.empty() && !b.empty());
        auto after=b.inspect(i);
        if(after.values!=sample.values)for(unsigned n=0;n<after.values.size();++n)
            if(after.values[n]!=sample.values[n])
                std::cerr<<"field "<<n<<" before "<<sample.values[n]<<" restored "<<after.values[n]<<'\n';
        check(after.values==sample.values && after.steps==sample.steps && after.running==sample.running);
        for(unsigned t=0;t<4;++t) {
            a.advance();b.advance();
            for(unsigned n=0;n<10;++n)(void)a.inspect(i);
        }
        check(a.inspect(i).values==b.inspect(i).values && !b.inspect(i).failed);
        check(a.operate(i,0) && a.empty() && a.inspect(i).values==cold.values);
        // Exercise each exposed operation independently from a clean site.
        // Refusals are legal for controls with physical preconditions.
        for(char key:s.keys) {
            check(key>='A' && key<='Z');
            ++requests;
            if(!a.operate(i,key)) {
                check(a.empty());
                prepare(a,i,key);
                check(a.operate(i,key));
                ++prepared;
            }
            check(a.operate(i,' '));
            for(unsigned t=0;t<5;++t)a.advance();
            check(!a.inspect(i).failed);
            records::Writer changed;
            a.write(changed);
            records::Reader input{changed.data};
            b.restore(input);
            check(input.rest.empty() && b.inspect(i).values==a.inspect(i).values);
            check(a.operate(i,0));
        }
    } catch(const std::exception &e) {
        throw std::runtime_error(std::string(stations[i].title)+" / "+e.what());
    }
    std::cout<<"Station blueprints "<<seen.size()<<" verified. Controls exercised "
             <<requests<<" including "<<prepared<<" after preparation\n";
}

void materialKits() {
    using namespace clearing::content;
    auto wood=assemble(shortWood),iron=assemble(longIron);
    auto close=[](double x,double y){return std::abs(x-y)<1.e-12;};
    check(close(wood.bobKg,.6) && close(wood.rodKg,.168));
    check(close(iron.bobKg,1.9675) && close(iron.rodKg,.42));
    auto invalid=shortWood;
    invalid.bobVolume=0;
    bool refused=false;
    try {(void)hang(invalid);}catch(const std::invalid_argument &){refused=true;}
    check(refused);
    Laboratory pair;
    auto a=indexOf(Trial::lightBob),b=indexOf(Trial::heavyBob);
    check(pair.operate(a,'K') && pair.operate(b,'K'));
    auto speedA=pair.inspect(a).values[1],speedB=pair.inspect(b).values[1];
    check(close(speedA,.2/((.6+.168/3.)*.7*.7)));
    check(close(speedB,.2/((1.9675+.42/3.)*1.4*1.4)));
    check(speedA>speedB && pair.operate(a,' ') && pair.operate(b,' '));
    for(int k=0;k<30;++k)pair.advance();
    check(pair.inspect(a).values[0]!=pair.inspect(b).values[0]);
    check(pair.operate(b,0));
    records::Writer data;
    pair.write(data);
    // A replacement using the opposite physical kit is rejected, even
    // though the solver checkpoint by itself remains perfectly valid.
    data.data.at(8)=unsigned(Trial::heavyBob);
    records::Reader r{data.data};
    Laboratory next;
    refused=false;
    try {next.restore(r);}catch(const std::invalid_argument &){refused=true;}
    check(refused && next.empty());
}

void controls() {
    Laboratory trials;
    auto operate=[&](Trial id,int key) {check(trials.operate(indexOf(id),key));};
    auto measure=[&](Trial id) {return trials.inspect(indexOf(id)).values;};
    auto stores=measure(Trial::twins);
    check(stores[2]>200.);
    operate(Trial::twins,'J');operate(Trial::twins,'K');
    auto reloaded=measure(Trial::twins);
    check(reloaded[5]==2 && reloaded[6]==1);
    for(int i=0;i<5;++i)check(stores[i]==reloaded[i]);
    check(std::abs(stores[0]+stores[1]+stores[2]+stores[3]+stores[7]-14000)<1.e-6);
    operate(Trial::population,'R');operate(Trial::population,'X');
    operate(Trial::workshop,'V');
    for(auto id:{Trial::observer,Trial::workshop,Trial::plumes,Trial::plane,Trial::population})
        operate(id,' ');
    for(unsigned i=0;i<56;++i)trials.advance();
    auto machines=measure(Trial::workshop);
    check(machines[0]==8 && machines[3]==8*56 && machines[4]>0.);
    auto air=measure(Trial::plumes);
    check(air[0]>0 && air[1]>0 && air[2]>0 && air[3]<air[4]);
    auto contact=measure(Trial::plane);
    check(contact[2]!=0 && contact[3]>0 && contact[4]>0 && contact[7]>0);
    auto pages=measure(Trial::population);
    check(pages[0]==1024 && pages[2]>pages[6] && pages[6]>0 && pages[4]>0);
    auto catchup=measure(Trial::observer);
    check(catchup[0]==36 && catchup[3]>0);
    operate(Trial::observer,'V');operate(Trial::workshop,'B');
    for(unsigned i=0;i<24;++i)trials.advance();
    check(measure(Trial::observer)[3]==0);
    auto idle=measure(Trial::workshop);
    check(idle[0]==0 && idle[3]<80*8 && idle[5]!=machines[5]);
}

void livingSites() {
    // The ordinary game operators run inside each local frame. Check several
    // conserved quantities or paired outcomes independently of the text.
    using enum Trial;
    Laboratory lab;
    auto op=[&](Trial id,int k){check(lab.operate(indexOf(id),k));};
    auto read=[&](Trial id) {
        auto q=lab.inspect(indexOf(id));check(!q.failed);return q.values;
    };
    auto run=[&](Trial id,int ticks){
        op(id,' ');while(ticks--)lab.advance();op(id,' ');
    };
    auto near=[](double a,double b){return std::abs(a-b)<1.e-7;};
    auto mass=[&](){
        auto q=read(seam);
        check(near(q[0]+q[1],4096) && near(q[2]+q[3],15000) && near(q[6],15000));
        return q[5];
    };
    check(mass()==1);
    op(seam,'B');check(mass()==2);
    op(seam,'X');check(mass()==1);
    op(seam,'X');check(mass()==0);
    auto before=read(boards);
    op(boards,'X');
    auto after=read(boards);
    check(before[0]>0 && before[0]==after[1] && !after[0] && !before[2] && after[2] && after[3]);
    for(int i=0;i<4;++i)op(firewood,'V');
    check(near(read(firewood)[4],.375));
    op(firewood,'F');run(firewood,60);
    auto log=read(firewood);
    check(near(log[4]+log[5],.375) && near(log[5],21000./16800000.) && near(log[6],log[5]*.01));
    run(panel,10);auto warm=read(panel);
    op(panel,'X');
    auto rack=read(panel);
    check(warm[2] && !rack[2] && warm[0]==rack[0] && warm[7]==rack[7]);
    run(plates,60);
    auto sparse=read(plates);
    op(plates,0);op(plates,'B');run(plates,60);
    auto eager=read(plates);
    check(sparse[0]<eager[0] && near(sparse[4],eager[4]));
    run(copper,120);auto loose=read(copper);
    op(copper,'V');auto touching=read(copper);
    op(copper,'X');auto capped=read(copper);
    check(near(loose[5],1260000-42000) && !loose[3] && touching[3]>0.);
    check(capped[1]<touching[1] && capped[4]<touching[4] && capped[0]==touching[0]);
    run(pane,600);auto wet=read(pane);
    check(wet[1]>0 && wet[2]>0 && wet[3]>0);
    run(tap,60);auto flow=read(tap);
    check(flow[2]>0 && flow[3]>0 && !flow[4]);
    op(tap,'B');run(tap,60);auto stopped=read(tap);
    check(stopped[0]<flow[0] && stopped[4]>0);
    run(awning,60);auto rainy=read(awning);
    check(near(rainy[0],.125) && rainy[3]>0);
    op(awning,'X');run(awning,60);
    check(!read(awning)[3] && read(awning)[4]==rainy[4]);
    op(breach,'X');run(breach,360);
    auto basinFlow=read(breach);
    check(basinFlow[4]>.15 && basinFlow[1]>0 && near(basinFlow[5],0));
    op(openings,'T');run(openings,360);auto wind=read(openings);
    op(openings,'R');run(openings,90);auto back=read(openings);
    check(wind[0]*back[0]<0 && back[5]>.001);
    auto standing=read(breath);op(breath,'V');auto low=read(breath);
    check(standing[4]>low[4] && standing[5]<low[5] && standing[7]==low[7]);
    op(hillside,'V');run(hillside,480);auto ridge=read(hillside);
    check(ridge[1]>0 && ridge[2]>0 && ridge[6]>0 && ridge[4]>0);
    run(settlement,60);auto shared=read(settlement);
    op(settlement,0);op(settlement,'V');run(settlement,60);
    auto sweep=read(settlement);
    check(shared[0]==4 && shared[4]>0 && shared[4]==sweep[4] && shared[6]==sweep[6]);
    run(charges,90);auto lit=read(charges);
    check(lit[0]>0 && lit[0]<lit[1]);
    run(charges,240);auto spent=read(charges);
    check(near(spent[0],.005) && near(spent[1],.005) &&
          near(spent[2],168000.) && near(spent[5],.000021));
}

void direct(Options config,Terrain &view) {
    config.initialMills=false; // v1/v2 compatibility control
    Authority world(config);
    auto link=std::make_shared<Channel>(),guest=std::make_shared<Channel>();
    check(world.join(link,true) && world.join(guest));
    Client client(link);
    Walker w;
    auto read=[&]{world.publish();check(client.apply(view,w));};
    auto tick=[&]{world.tick();read();};
    auto act=[&](Action a){check(client.act(a,view,w));tick();check(client.result->result==Verdict::accepted);};
    auto visit=[&](unsigned i){check(client.visit(i,view,w));tick();check(client.frame->station==int(i));};
    auto op=[&](int key){check(client.operate(key,view,w));tick();check(client.result->result==Verdict::accepted);};
    read();
    act(Action::suspend);act(Action::suspend);
    check(view.paused);
    act(Action::save);
    auto bytes=save::read(config.file,save::Budget::largeField);
    auto header=records::openChecked(bytes,save::Budget::largeField);
    check(header.get()==0x31565253 && header.get()==saveVersion);
    auto wheel=indexOf(Trial::wheel);
    for(unsigned i=0;i<stations.size();++i) {
        visit(i);
        check(w.eye.x==stations[i].x+.5 && w.eye.z==stations[i].z+.5);
        check(client.frame->sample.steps==0);
    }
    visit(wheel);
    // Fly through the boundary both ways without a second visit request.
    auto arrival=client.frame->self.visit;
    for(int j=0;j<34;++j){client.move(w,0,0,1,true);tick();}
    check(client.frame->station<0 && client.frame->self.visit>arrival);
    for(int j=0;j<10;++j){client.move(w,0,0,-1,true);tick();}
    check(client.frame->station==int(wheel) && client.frame->sample.steps==0);
    client.move(w,0,0,0,false);tick();
    auto visitor=guest->take().frame;
    check(guest->send({world.epoch(),visitor->self.visit,1,Action::visit,0,0,{},unsigned(Trial::wheel)}));
    tick();visitor=guest->take().frame;
    check(visitor->station==int(wheel));
    check(guest->send({world.epoch(),visitor->self.visit,2,Action::operate,0,0,{},unsigned(Trial::wheel),' '}));
    tick();check(guest->take().receipts.at(0).result==Verdict::denied);
    op(' ');
    act(Action::step);
    auto retained=client.frame;
    check(retained->sample.steps==1);
    act(Action::resume);
    act(Action::plot);
    guest->close();
    for(int t=0;t<55;++t)world.tick();
    act(Action::suspend);
    visit(wheel);
    auto observed=client.frame->sample;
    check(observed.steps==58 && retained->sample.steps==1);
    // Compare against the actual standalone fixture at the same physical time
    // and independently check the two stores and material still in flight.
    WheelLab control(2,{180,240});
    for(unsigned i=0;i<observed.steps;++i)control.advance();
    auto &v=observed.values;
    check(control.body().angle()==v[0] && control.body().speed()==v[1] &&
          control.body().transit().water.kg==v[4] && v[4]>0 &&
          std::abs(v[2]+v[3]+v[4]-1500.)<1.e-7);
    auto pendulum=indexOf(Trial::pendulum);
    visit(pendulum);op(' ');act(Action::step);act(Action::save);
    auto saved=client.frame->sample;
    bytes=save::read(config.file,save::Budget::largeField);
    header=records::openChecked(bytes,save::Budget::largeField);
    check(header.get()==0x31565253 && header.get()==stationSaveVersion);
    visit(wheel);
    auto before=world.metrics().physical;
    check(client.operate(0,view,w) && client.operate(' ',view,w));
    tick();
    check(client.result->result==Verdict::stale && !client.frame->sample.running &&
          !client.frame->sample.steps && before==world.metrics().physical);
    visit(pendulum);check(client.frame->sample.values==saved.values);
    auto epoch=world.epoch();
    act(Action::load);check(world.epoch()>epoch && client.frame->station==-1);
    visit(pendulum);check(client.frame->sample.values==saved.values);
    visit(wheel);check(client.frame->sample.steps==observed.steps+1);
    // Even with a good outer checksum a bad station blueprint must not retire
    // the world, the operator's visit, the pending wheel packets or the clock.
    epoch=world.epoch();
    auto last=client.frame;
    records::Writer corrupt;
    corrupt.data.assign(bytes.begin(),bytes.end()-4);
    corrupt.data.at(24)=255;
    records::seal(corrupt,save::Budget::largeField);
    save::publish(config.file,corrupt.data,nullptr,save::Budget::largeField);
    check(client.act(Action::load,view,w));tick();
    check(world.epoch()==epoch && client.result->result==Verdict::failed &&
          client.frame->sample.values==last->sample.values && client.frame->physical==last->physical);
    save::publish(config.file,bytes,nullptr,save::Budget::largeField);

    act(Action::water);act(Action::pour);
    auto counts=world.metrics();
    check(counts.waterCopies>0 && client.frame->fields.water);
    act(Action::plot);
    for(unsigned i=0;i<12;++i)act(Action::step);
    check(!client.frame->fields.water && client.frame->fields.litres==12000. &&
          world.metrics().waterCopies==counts.waterCopies && world.metrics().waterDeferred>counts.waterDeferred);
    act(Action::water);
    check(world.metrics().waterCopies==counts.waterCopies+1 && view.liquid() &&
          view.liquid()->checkpoint(view.world())==world.world().liquid()->checkpoint(world.world().world()));
    act(Action::plot);
    act(Action::save);
}

void denied(Options config) {
    config.laboratories=false;
    config.resume=true;
    Authority host(config);
    auto link=std::make_shared<Channel>();
    check(host.join(link,true));
    host.publish();
    auto frame=link->take().frame;
    auto visit=frame->self.visit;
    check(frame->fields.litres==12000. && !frame->fields.water && !host.metrics().waterCopies);
    check(link->send({host.epoch(),visit,1,Action::visit,0,0,{},unsigned(Trial::wheel)}));
    check(link->send({host.epoch(),visit,2,Action::operate,0,0,{},unsigned(Trial::wheel),0}));
    check(link->send({host.epoch(),visit,3,Action::step}));
    host.tick();host.publish();
    auto next=link->take();
    check(next.frame->station==-1 && next.frame->self.visit==visit);
    check(next.receipts.size()==3 && next.receipts[0].result==Verdict::denied &&
          next.receipts[1].result==Verdict::denied && next.receipts[2].result==Verdict::accepted);
    check(next.frame->physical==frame->physical+1 && !host.metrics().waterCopies);
    // Neither the access policy nor observer absence may erase or suspend
    // the wheel and water owners. The loopback host will check their clocks.
    host.save();
}

void loopback(Options config,Terrain &view) {
    config.resume=true;
    Host host(config);
    Listener server(host,0,true);
    Remote remote(server.port(),view);
    Client client(remote.channel());
    Walker w;
    auto wait=[&](auto done) {
        auto until=Clock::now()+std::chrono::seconds(20);
        while(!done()) {
            server.service(10);
            if(!host.error().empty())throw std::runtime_error(host.error());
            check(!client.channel()->closed && Clock::now()<until);
            client.apply(view,w);
        }
    };
    wait([&]{return bool(client.frame);});
    auto wheel=indexOf(Trial::wheel);
    check(client.visit(wheel,view,w));
    wait([&]{return client.frame->station==int(wheel);});
    check(client.frame->sample.steps==59+12+1 && client.frame->sample.values[4]>0);
    check(client.operate(0,view,w));
    wait([&]{return !client.frame->sample.steps;});
    check(!client.frame->sample.running && client.frame->sample.values[4]==0.);
    double last=0;
    for(auto id:{Trial::lightBob,Trial::heavyBob}) {
        auto index=indexOf(id);
        check(client.visit(index,view,w));
        wait([&]{return client.frame->station==int(index);});
        check(client.operate('K',view,w));
        wait([&]{return client.frame->sample.values[1]!=0.;});
        auto speed=client.frame->sample.values[1];
        check(id==Trial::lightBob?speed>0:speed>0 && speed<last);
        last=speed;
    }
    check(!client.frame->fields.water && client.frame->fields.litres==12000.);
    check(client.act(Action::water,view,w));
    wait([&]{return bool(client.frame->fields.water);});
    check(view.liquid() && view.liquid()->capacityKg()-view.liquid()->balance().supply==12000.);
}
}
int main() try {
    materialKits();
    controls();
    livingSites();
    catalogue();
    Options config;
    config.file=std::filesystem::temp_directory_path()/("c3-station-"+std::to_string(Clock::now().time_since_epoch().count())+".srv");
    Terrain view;
    populate(view,config.seed);
    direct(config,view);
    denied(config);
    loopback(config,view);
    std::filesystem::remove(config.file);
} catch(const std::exception &e) {std::cerr<<e.what()<<'\n';return 1;}
