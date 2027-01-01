#include "replay_station.hpp"
#include <cmath>
#include <iostream>
#include <source_location>

using namespace clearing::shared;

namespace {
void check(bool ok,std::source_location line=std::source_location::current()) {
    if(!ok)throw std::runtime_error("Replay station check at line "+std::to_string(line.line()));
}
void reject(auto op) {
    try {op();}catch(const std::invalid_argument &){return;}
    check(false);
}
void run(ReplayStation &s,unsigned ticks) {
    for(unsigned i=0;i<ticks;++i)s.advance();
}
void roundTrip(const Station &s) {
    std::cout<<"Checking "<<s.title<<std::endl;
    ReplayStation experiment(s.id);
    auto before=experiment.checkpoint();
    for(double value:experiment.sample())check(std::isfinite(value));
    check(!experiment.key('?') && experiment.checkpoint()==before);
    check(experiment.key(s.keys.front()));
    run(experiment,8);
    auto branch=experiment;
    auto cut=experiment.checkpoint();
    auto saved=experiment.sample();
    for(char k:s.keys) {
        auto old=experiment.checkpoint();
        if(!experiment.key(k))check(old==experiment.checkpoint());
        run(experiment,4);
    }
    run(experiment,120);
    auto observed=experiment.sample();
    for(auto x:observed)check(std::isfinite(x));
    for(auto &line:replayLines(s.id,observed))check(!line.empty() && line.size()<=75);
    check(branch.sample()==saved && branch.checkpoint()==cut);
    auto bytes=experiment.checkpoint();
    auto resumed=ReplayStation::restore(s.id,bytes);
    check(resumed.sample()==observed && resumed.checkpoint()==bytes);
    run(resumed,60);
    run(experiment,60);
    check(resumed.sample()==experiment.sample());
    reject([&]{ReplayStation::restore(Trial::wheel,bytes);});
    bytes.back()^=1;
    reject([&]{ReplayStation::restore(s.id,bytes);});

    // The same controls must remain valid until automatic hold, including a
    // long moving interval with no observer. A pause stores no unearned ticks.
    ReplayStation unattended(s.id);
    if(s.id==Trial::pitching)check(unattended.key('K'));
    if(s.id==Trial::grains || s.id==Trial::activity)check(unattended.key('X'));
    if(s.id==Trial::gears || s.id==Trial::settled || s.id==Trial::cloth)check(unattended.key('V'));
    while(!unattended.complete() && unattended.steps()<=36000)unattended.advance();
    check(unattended.complete());
    auto end=unattended.checkpoint();
    unattended.advance();
    check(!unattended.key(s.keys.front()) && unattended.checkpoint()==end);
    auto held=ReplayStation::restore(s.id,end);
    check(held.complete() && held.sample()==unattended.sample());
}

void air() {
    auto measured=[](Trial id,unsigned ticks=30){
        ReplayStation x(id);
        run(x,ticks);
        return x.sample();
    };
    auto patch=measured(Trial::partition),reused=measured(Trial::cache);
    check(patch[2]>0 && patch[2]<patch[3]);
    check(reused[4]>0 && reused[5]>0 && reused[4]+reused[5]==10 && reused[2]<reused[3]);
    ReplayStation pages(Trial::pages);
    run(pages,15);
    check(pages.key('C'));
    run(pages,15);
    auto pa=pages.sample(),pb=measured(Trial::pages);
    check(pa[0]==pb[0] && pa[1]==pb[1] && pa[6]==1 && std::abs(pa[5])<1e-6);
    ReplayStation wall(Trial::barrier);
    check(wall.sample()[1]==.75 && wall.key('X'));
    check(std::abs(wall.sample()[1])<1e-6 && wall.key('F') && wall.sample()[4]>0);
    auto plume=measured(Trial::buoyant);
    check(std::abs(plume[0]+plume[1]+plume[2]-37500)<1e-7 && plume[5]>0);
    ReplayStation outside(Trial::exterior);
    run(outside,6);
    auto q=outside.sample();
    check(q[0]==1 && q[2]==7 && q[3]==1 && q[5]>0 && outside.key('V'));
    run(outside,6);
    check(outside.sample()[4]>0);
    ReplayStation tracer(Trial::drift);
    run(tracer,30);
    q=tracer.sample();
    check(std::abs(q[2]-(2.25+.75*.5))<1e-9 && std::abs(q[3]-.5/std::sqrt(12.))<1e-9);
    check(tracer.key('R'));
    run(tracer,30);
    check(std::abs(tracer.sample()[2]-2.25)<1e-9 && std::abs(tracer.sample()[0]-1)<1e-9);
    q=measured(Trial::resolution);
    check(q[0]==8*q[1] && q[1]>0 && std::abs(q[2]-1)<1e-6 && std::abs(q[3]-1)<1e-6);
    q=measured(Trial::oxygen);
    check(q[0]+q[1]<q[2] && std::abs(q[3]-q[4])<1e-5 && std::abs(q[5])<1e-6);
    q=measured(Trial::selective,240);
    check(q[0]<q[1] && q[2]>0 && q[3]>0 && std::abs(q[4])<1e-6 && std::abs(q[5])<1e-9);
    q=measured(Trial::renewals);
    check(q[1]>0 && q[2]>0 && std::abs(q[5])<1e-6 && std::abs(q[6])<1e-9);
    ReplayStation held(Trial::deferred);
    run(held,9);
    check(held.sample()[0]>0 && held.key('V'));
    run(held,3);
    check(held.sample()[1]>0 && held.sample()[2]>0);
    check(held.key('F'));
    run(held,21);
    q=held.sample();
    check(q[3]>0 && q[7]>0 && held.key('R'));
    run(held,3);
    check(held.sample()[2]==q[2]+1 && held.sample()[4]==-q[4]);
    ReplayStation cadence(Trial::frequency);
    run(cadence,30);
    q=cadence.sample();
    check(q[3]==5 && q[4]==6 && q[5]==10);
    run(cadence,1);
    check(cadence.key('F'));
    q=cadence.sample();
    check(q[3]==6 && q[4]==7 && q[5]==11);
    q=measured(Trial::diffusion);
    check(q[0]>0 && q[1]>0 && std::abs(q[3]+6)<1e-8 && std::abs(q[4])<1e-8 && std::abs(q[5]-1e-4)<1e-12);
}

void space() {
    ReplayStation sweep(Trial::bounds);
    for(int i=0;i<4;++i)check(sweep.key('K'));
    for(int i=0;i<2;++i) {
        auto probe=sweep.sample();
        check(probe[0]==2 && !probe[1] && probe[6]+probe[7]==32 && probe[7]>0);
        check(sweep.key('V'));
    }
    ReplayStation ship(Trial::cargo);
    auto reference=ship.sample();
    check(reference[2]==2 && std::abs(reference[3]-1.25)<1e-10 && reference[7]==0);
    check(ship.key('X') && ship.key('J') && ship.key('V'));
    auto free=ship.sample();
    check(free[0]==reference[0] && free[1]==reference[1] && !free[2]);
    check(free[5]>reference[5] && free[7]==0 && ship.key('X'));
    check(std::abs(ship.sample()[0]-reference[0])<1e-12 && ship.key('J'));
    check(std::abs(ship.sample()[0]-reference[0])>.01);
    ReplayStation block(Trial::blockEdit);
    check(block.key('B') && block.sample()[6]==1 && block.key('X'));
    auto hole=block.sample();
    check(hole[0]==450 && hole[1]==150 && hole[2]>hole[3] && !hole[4] && hole[5]);
    check(block.key('B') && block.sample()[6]==2 && block.key('C') && block.key('R'));
    auto restored=block.sample();
    check(restored[0]==600 && !restored[1] && restored[4] && !restored[5]);
    ReplayStation rock(Trial::sculpted);
    auto initial=rock.sample();
    check(rock.key('X') && rock.sample()[0]<initial[0] && rock.key('X') && rock.sample()==initial);
}

void terrain() {
    auto total=[](auto x){return x[0]+x[1];};
    for(auto id:{Trial::notch,Trial::backwater}) {
        ReplayStation arch(id);
        auto initial=arch.sample();
        check(arch.key('X'));
        run(arch,60);
        auto q=arch.sample();
        check(q[2]==.5 && q[6]>0 && std::abs(total(initial)-total(q))<1e-8);
        check(id==Trial::notch?q[5]>0:q[5]<0);
    }
    ReplayStation reach(Trial::riverCut);
    run(reach,1);
    check(std::abs(reach.sample()[4]-.5*std::sqrt(9.81))<1e-10 && reach.sample()[2]==0);
    run(reach,239);
    check(reach.sample()[2]>0 && reach.sample()[1]>500 && reach.key('B') && reach.key('X'));
    run(reach,180);
    check(reach.sample()[3]>0);
    for(int k:{'X','V'}) {
        ReplayStation chamber(Trial::chamber);
        check(chamber.key(k));
        run(chamber,180);
        auto q=chamber.sample();
        check(q[1]>0 && q[6]>0 && q[4]==(k=='X'?.25:.125));
        check(std::abs(total(q)+q[2]-9000)<1e-8 && chamber.key(k) && chamber.sample()[6]==0);
    }
    ReplayStation tarn(Trial::tarn);
    auto isolated=tarn.sample()[5];
    check(tarn.key('X'));
    run(tarn,60);
    auto q=tarn.sample();
    check(std::abs(q[2]-95.5)<1e-10 && std::abs(q[4]-96)<1e-8);
    check(q[5]==isolated && std::abs(total(q)+q[5]+q[6]-64000)<1e-7);
    ReplayStation fork(Trial::forkGate);
    check(fork.key('F') && fork.key('V') && fork.key('X'));
    run(fork,60);
    q=fork.sample();
    check(std::abs(q[0]-24)<1e-8 && std::abs(q[3]-1176)<1e-8 && q[6]==8);
    ReplayStation hollow(Trial::hollow);
    check(hollow.key('F'));
    run(hollow,240);
    auto uncut=hollow.sample();
    check(uncut[1]>0 && uncut[3]>1 && hollow.key('X'));
    q=hollow.sample();
    check(q[4]!=uncut[4] && q[5]<uncut[5] && q[0]==uncut[0]);
    ReplayStation crown(Trial::summit);
    double pass=crown.sample()[2];
    check(crown.key('B') && crown.sample()[2]>pass && crown.sample()[3]==0);
    check(!crown.key('X') && crown.key('B') && crown.key('X') && crown.sample()[2]<pass);
    check(crown.key('F'));
    run(crown,60);
    q=crown.sample();
    check(q[1]>0 && q[3]==128 && q[6]==60 && std::abs(q[0]-2376)<1e-8);
    ReplayStation roof(Trial::shaftWind);
    run(roof,300);
    check(!roof.sample()[0] && roof.key('X') && roof.sample()[0]<0 && roof.key('R'));
    run(roof,300);
    check(roof.sample()[0]>0 && roof.key('X') && !roof.sample()[0]);
    ReplayStation cave(Trial::gallery);
    check(cave.key('B') && cave.key('T') && cave.key('F') && !cave.key('F'));
    run(cave,300);
    check(cave.sample()[0]==1000 && cave.sample()[1]==0 && cave.key('B'));
    run(cave,1800);
    check(cave.sample()[1]>0 && std::abs(total(cave.sample())-1000)<1e-7);
}

void records() {
    ReplayStation a(Trial::address);
    for(unsigned i=0;i<512;++i)check(a.key('K'));
    auto full=a.checkpoint();
    check(full.size()==4116 && !a.key('K') && full==a.checkpoint());
    auto before=a.sample();
    check(before[0]==511 && before[0]==before[6] && before[0]==before[7]);
    check(ReplayStation::restore(Trial::address,full).sample()==before);
    // Repair the checksum to exercise structural and command checks independently.
    auto malformed=[](std::initializer_list<unsigned> payload) {
        spatial::records::Writer w;
        w.put(0x314c5052);
        w.put(unsigned(Trial::address));
        for(unsigned x:payload)w.put(x);
        spatial::records::seal(w);
        reject([&]{ReplayStation::restore(Trial::address,w.data);});
    };
    malformed({3601,0});
    malformed({0,513});
    malformed({0,0,1});
    malformed({0,1,1,'J'});
    malformed({3,2,2,'K',1,'V'});
    malformed({0,1,0,'Q'});
}

void measurement() {
    ReplayStation basin(Trial::basin);
    for(int i=0;i<16;++i) {
        auto s=basin.sample();
        check(s[0]+s[4]==6000);
        check(std::abs(s[3]-9810*(s[1]-.125))<1e-8);
        check(basin.key('K'));
    }
    check(!basin.key('K') && basin.sample()[1]==3);
    ReplayStation net(Trial::cloth);
    run(net,180);
    double sag=net.sample()[0];
    check(net.key('V'));
    run(net,180);
    check(net.sample()[0]>sag && std::abs(net.sample()[1]-2.4*9.81)<1e-5);
    ReplayStation evidence(Trial::evidence);
    for(int i=0;i<32;++i)check(evidence.key('F') && evidence.sample()[4]);
    check(evidence.key('F') && !evidence.sample()[4]);
    check(evidence.key('C') && evidence.sample()[4]);
    check(evidence.key('X') && !evidence.sample()[4]);
    ReplayStation heap(Trial::grains);
    run(heap,5);
    check(std::abs(heap.sample()[1]-9.81)<1e-5);
    check(heap.key('X'));
    run(heap,35);
    check(heap.complete() && heap.sample()[0]>0);
    ReplayStation weather(Trial::weather);
    auto mass=[](auto v){return v[0]+v[1]+v[2]+v[3]+v[4];};
    auto initial=mass(weather.sample());
    run(weather,18*60);
    check(weather.sample()[0]>0);
    run(weather,24*60);
    check(weather.complete() && std::abs(initial-mass(weather.sample()))<1e-9);
    ReplayStation clock(Trial::clock);
    check(clock.key('V'));
    run(clock,180);
    auto v=clock.sample();
    check(v[0]>0 && v[1]>v[0] && v[2]==3 && v[3]==72);
    check(clock.key('F'));
    run(clock,60);
    check(clock.sample()[2]==v[2]);
}
}

int main() {
    unsigned checked=0;
    for(auto &s:stations) {
        unsigned id=unsigned(s.id);
        if((id>=60 && id<=87) || (id>=100 && id<=116) || (id>=140 && id<=149)){roundTrip(s);++checked;}
    }
    check(checked==49);
    measurement();
    space();
    records();
    air();
    terrain();
}
