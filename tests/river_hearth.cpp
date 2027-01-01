#include "river_hearth.hpp"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <source_location>
#include <string_view>

namespace {
using namespace clearing;
using H=shared::RiverHearth;
using Op=H::Operation;
void check(bool ok,std::source_location l=std::source_location::current()) {
    if(!ok) throw std::runtime_error("river hearth check failed at line "+std::to_string(l.line()));
}
void close(double a,double b,double tolerance=1.e-8,std::source_location l=std::source_location::current()) {
    check(std::abs(a-b)<=tolerance,l);
}
void advance(H &h,int n) { while(n-->0) h.advance(); }
void refuse(H &h,Op action) {
    auto before=h.checkpoint();
    check(!h.apply(action) && h.checkpoint()==before);
}
void reject(auto attempt) {
    try { attempt(); } catch(const std::invalid_argument &) { return; }
    check(false);
}
double measureBox(Box b) {
    Vec d=b.hi-b.lo;
    check(d.x>0 && d.y>0 && d.z>0);
    return d.x*d.y*d.z;
}
void geometry(const H &h) {
    auto parts=h.parts();
    auto r=h.read();
    check(std::ranges::equal(parts,H::geometry(r)));
    check(parts.size()<=710);
    double beam=0,billet=0,bench=0,loaded=0;
    for(auto [b,color,id]:parts) {
        check(b.lo.x>=-3.5 && b.lo.y>=-.0625 && b.lo.z>=-3.7);
        check(b.hi.x<=4.5 && b.hi.y<=7.31 && b.hi.z<=5.61);
        if(id==sawbench && color>>24==16) beam+=measureBox(b);
        if(id==sawbench && color>>24==17) billet+=measureBox(b);
        if(id>=1200 && id<1212) bench+=measureBox(b);
        if(id==hearth && color>>24==15) loaded+=measureBox(b);
    }
    close(beam*384,r.received?4.5-r.made*.375-r.billet*1.5:0);
    close(billet*384,r.billet*1.5);
    close(bench*384,std::popcount(r.benchMask)*.375);
    close(loaded*384,std::popcount(r.fireMask)*.375);
    double tank=0,cup=0,pan=0;
    bool stream=false;
    for(auto p:H::waterGeometry(r)) {
        check(p.color>>24==5);
        double kg=measureBox(p.bounds)*1000;
        switch(p.id) {
        case 1000:tank+=kg;break;
        case 1001:stream=true;break;
        case 1002:cup+=kg;break;
        case 1003:pan+=kg;break;
        default:check(false);
        }
    }
    check(stream==(r.valve && r.flowKg>0));
    close(tank,r.reservoirKg);
    close(cup,r.cupKg);
    close(pan,r.panKg);
}
void roundTrip(const H &h,int steps=0) {
    auto original=h.checkpoint();
    auto a=H::restore(original);
    check(a.checkpoint()==original && h.read()==a.read());
    geometry(a);
    auto b=h;
    for(int i=0;i<steps;++i) {
        a.advance();
        b.advance();
        // Read only the restored branch, including after a plume batch boundary.
        if(i%17==0) check(a.read().ticks==h.read().ticks+i+1);
    }
    check(a.checkpoint()==b.checkpoint() && a.read()==b.read() && original==h.checkpoint());
}
H prepare(bool all) {
    H h;
    auto initial=h.read();
    check(!h.active() && !h.received() && !initial.burning && !initial.made && !initial.billet &&
          !initial.fuelJ && !initial.watts && !initial.ticks && initial.doses==4);
    geometry(h);
    auto cold=h.checkpoint();
    advance(h,36000);
    for(auto op:{Op::saw,Op::take,Op::load,Op::split,Op::fire,Op::decant,Op(200)}) refuse(h,op);
    check(h.checkpoint()==cold && h.deposit());
    geometry(h);
    auto received=h.checkpoint();
    check(!h.deposit() && received==h.checkpoint());
    for(int billet=0;billet<(all?3:1);++billet) {
        check(h.apply(Op::saw));
        roundTrip(h);
        refuse(h,Op::saw);
        check(h.apply(Op::split));
        refuse(h,Op::split);
        refuse(h,Op::saw);
        auto r=h.read();
        check(r.made==unsigned((billet+1)*4) && r.benchMask==(15u<<(4*billet)));
        geometry(h);
        for(int j=0;j<(all?4:1);++j) {
            int i=4*billet+j;
            check(h.apply(Op::take) && h.read().handMask==(1u<<i));
            roundTrip(h);
            refuse(h,Op::take);
            check(h.apply(Op::load));
            r=h.read();
            check(r.fireMask==((2u<<i)-1) && r.fuelJ==6300000.*(i+1) && !r.handMask);
            geometry(h);
        }
    }
    refuse(h,Op::saw);
    refuse(h,Op::load);
    check(!h.active() && !h.read().consumedKg);
    roundTrip(h);
    return h;
}

void coldAndFlow() {
    H h;
    for(auto op:{Op::cup,Op::door,Op::window,Op::flue}) {
        check(h.apply(op));
        roundTrip(h);
    }
    check(!h.active() && h.read().cup && h.read().door && h.read().window && !h.read().flue);
    check(h.apply(Op::valve) && h.active());
    h.advance();
    auto r=h.read();
    // Integrate dh/dt=-Cd A sqrt(2 g h)/S for the physical outlet and tank.
    constexpr double area=.078125*.125,outlet=.0078125*.0078125;
    auto expected=[&](double seconds) {
        double root=std::sqrt(.004/area-.0625)-.62*outlet*std::sqrt(2*9.81)*seconds/(2*area);
        return area*(.0625+std::pow(std::max(root,0.),2))*1000;
    };
    close(r.reservoirKg,expected(1./60));
    close(r.flowKg,60*(4-r.reservoirKg));
    close(r.cupKg,4-r.reservoirKg);
    roundTrip(h,99);
    advance(h,299);
    r=h.read();
    close(r.reservoirKg,expected(5));
    check(r.cupKg>.4 && r.cupKg<.5 && !r.missedKg);
    refuse(h,Op::decant);
    check(h.apply(Op::valve) && h.apply(Op::cup) && h.apply(Op::decant));
    auto poured=h.read();
    check(!poured.cup && !poured.valve && !poured.cupKg && poured.doses==4);
    close(poured.transferKg,r.cupKg);
    close(poured.panKg,r.cupKg);
    refuse(h,Op::decant);
    check(h.apply(Op::valve));
    advance(h,4800);
    r=h.read();
    check(!r.flowKg && r.missedKg>2);
    close(r.reservoirKg,expected(85));
    close(r.missedKg,poured.reservoirKg-r.reservoirKg);
    close(r.panKg+r.steamKg,r.transferKg);
    roundTrip(h,35);
    H spill;
    check(spill.apply(Op::cup) && spill.apply(Op::valve));
    advance(spill,1200);
    r=spill.read();
    close(r.cupKg,1000*.125*.15625*.046875);
    check(r.missedKg>.5 && r.flowKg>0);
    check(spill.apply(Op::valve) && spill.apply(Op::cup));
    for(int i=0;i<4;++i) check(spill.apply(Op::pour));
    refuse(spill,Op::pour);
    check(spill.apply(Op::decant));
    auto partial=spill.read();
    close(partial.panKg,Hearth::panCapacity);
    close(partial.cupKg+partial.transferKg,r.cupKg);
    check(partial.cupKg>.5 && !partial.doses);
    refuse(spill,Op::decant);
    roundTrip(spill,20);
}

void invalidRecords() {
    auto h=prepare(false);
    check(h.apply(Op::fire));
    advance(h,43);
    auto data=h.checkpoint();
    auto bad=data;
    bad.back()^=1;
    reject([&]{H::restore(bad);});
    reject([&]{H::restore(records::View(data).first(data.size()-7));});
    // Re-seal altered flags, clock and cabin to exercise semantic validation.
    for(size_t offset:{4u,8u,12u}) {
        records::Writer w;
        w.data.assign(data.begin(),data.end()-4);
        w.data[offset]^=1;
        records::seal(w);
        reject([&]{H::restore(w.data);});
    }
    auto native=World::loadCabin(records::View(data).subspan(20,data.size()-24),Walker{}.eye,Style::grid,Vec{});
    for(int change=0;change<4;++change) {
        auto which=native;
        if(change==0) which.starterJ=World::chargeJ;
        if(change==1) which.rack=1;
        if(change==2) which.airState.emitted+=.1;
        if(change==3) which.shutter=8;
        records::Writer w;
        w.data.assign(data.begin(),data.begin()+20);
        auto bytes=which.saveCabin();
        w.data.insert(w.data.end(),bytes.begin(),bytes.end());
        records::seal(w);
        reject([&]{H::restore(w.data);});
    }
    auto broken=h.read();
    broken.handMask=broken.fireMask;
    reject([&]{H::geometry(broken);});
    broken.made=32;
    reject([&]{H::geometry(broken);});
}

void nativeControl() {
    // Build the historical cabin independently. Keep the same aperture
    // setting but retain its village trees and demonstration lot.
    World control;
    control.stove.emplace(false,true);
    control.starterJ=0;
    control.rack=0;
    control.lit=false;
    control.shutter=1;
    check(control.wood.saw() && control.wood.split() && control.wood.take(0) && control.wood.load());
    check(control.stove->pour());
    control.apply(Action::fire);
    H h=prepare(false);
    check(h.apply(Op::pour) && h.apply(Op::fire));
    auto frame=build(Style::grid,control,Layout::village);
    for(int step=0;step<240;++step) {
        if(step==60 || step==180) {
            control.apply(Action::window);
            check(h.apply(Op::window));
            frame=build(Style::grid,control,Layout::village);
        }
        control.tick(frame.air);
        h.advance();
        auto r=h.read();
        close(r.fuelJ,control.fuelJ());
        close(r.plateC,control.stove->temperature(Hearth::plate));
        close(r.oxygen,control.airState.room.low.oxygenFraction);
        close(r.roomC,control.airState.room.mean());
        close(r.shaftFlow,control.draft(frame.air).shaft);
        close(r.panKg,control.stove->water().kg);
    }
}

void profile() {
    using Clock=std::chrono::steady_clock;
    std::uint64_t sink=0;
    auto time=[&](const char *name,int batch,auto work) {
        std::array<double,21> us{};
        for(auto &sample:us) {
            auto start=Clock::now();
            for(int n=0;n<batch;++n) sink+=work();
            sample=std::chrono::duration<double,std::micro>(Clock::now()-start).count()/batch;
        }
        std::ranges::sort(us);
        std::cout<<name<<" batch="<<batch<<" median_us="<<us[10]<<" p95_us="<<us[19]<<'\n';
    };
    H idle;
    time("held",10000,[&] { idle.advance();return idle.active(); });
    for(bool water:{false,true}) {
        auto base=prepare(true);
        check(base.apply(Op::fire));
        if(water) check(base.apply(Op::cup) && base.apply(Op::valve) && base.apply(Op::pour));
        advance(base,511);
        auto bytes=base.checkpoint();
        std::cout<<"wet="<<water<<" bytes="<<bytes.size()<<'\n';
        auto native=base,staged=base,saved=base;
        time("advance",128,[&] {native.advance();return native.parts().size();});
        time("copy+advance",128,[&] {
            auto next=staged;
            next.advance();
            staged=std::move(next);
            return staged.parts().size();
        });
        time("checkpoint+advance",128,[&] {
            auto before=saved.checkpoint();
            saved.advance();
            return before.size();
        });
        check(native.checkpoint()==staged.checkpoint() && native.checkpoint()==saved.checkpoint());
        time("read",256,[&] {return unsigned(base.read().watts);});
        auto reading=base.read();
        time("static geometry",8,[&] {return H::geometry(reading).size();});
        time("water level geometry",256,[&] {return H::waterGeometry(reading).size();});
        time("checkpoint",32,[&] {return base.checkpoint().size();});
        time("restore",4,[&] {return H::restore(bytes).parts().size();});
        check(base.checkpoint()==bytes);
    }
    check(sink>0);
}

void burn(bool all,bool wet) {
    auto h=prepare(all);
    if(wet) check(h.apply(Op::pour));
    check(h.apply(Op::fire));
    auto r=h.read();
    check(h.active() && r.burning && r.shaftFlow<0 && r.watts>5000 && r.watts<=21000);
    h.advance();
    close(r.fuelJ-h.read().fuelJ,r.watts/60,1.e-7);
    close(h.read().consumedKg,r.watts/(60*16800000.));
    check(h.read().oxygen<r.oxygen && h.read().smoke>0);
    roundTrip(h,339);
    auto closed=h;
    check(closed.apply(Op::flue) && !closed.read().shaftFlow && !closed.read().watts);
    advance(closed,199);
    close(closed.read().fuelJ,h.read().fuelJ);
    check(closed.apply(Op::flue) && closed.read().watts>0);
    check(closed.apply(Op::door) && closed.apply(Op::window));
    roundTrip(closed,53);
    auto start=std::chrono::steady_clock::now();
    double peak=0;
    auto remaining=r.fireMask;
    while(h.read().burning && h.read().ticks<620000) {
        advance(h,300);
        r=h.read();
        peak=std::max(peak,r.roomC);
        check(r.roomC<100 && r.ticks>0);
        close(r.fuelJ/16800000.+r.consumedKg,all?4.5:.375);
        close(r.panKg+r.steamKg,wet?.25:0);
        if(r.fireMask!=remaining) {
            check(r.fireMask==(remaining&(remaining-1)));
            remaining=r.fireMask;
            roundTrip(h,9);
        }
    }
    auto us=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count();
    check(!remaining && !r.burning && !r.watts && !r.fuelJ && r.active && r.ticks>18000);
    close(r.consumedKg,all?4.5:.375);
    check(r.plateC>12 && r.roomC>12 && r.oxygen<.209 && (!wet || r.steamKg>0));
    refuse(h,Op::fire);
    geometry(h);
    advance(h,1200);
    check(h.read().ticks==r.ticks+1200 && h.read().roomC<r.roomC && !h.read().smoke);
    roundTrip(h,57);
    if(all) {
        auto thermal=h.read();
        check(h.spent() && h.deposit() && h.retired()==1 && !h.spent());
        auto second=h.read();
        check(second.plateC==thermal.plateC && second.roomC==thermal.roomC && second.ticks==thermal.ticks);
        close(second.consumedKg,4.5);check(!second.made && !second.fireMask && !h.deposit());
        for(auto op:{Op::saw,Op::split,Op::take,Op::load,Op::fire})check(h.apply(op));
        advance(h,60);
        check(h.read().consumedKg>4.5 && h.read().burning);
        close(h.read().consumedKg+h.read().fuelJ/Timber::yield,4.875);
        roundTrip(h,19);
    }
    std::cout<<"burn kg="<<r.consumedKg<<" ticks="<<r.ticks<<" peak sampled room C="<<peak
             <<" evaporated kg="<<r.steamKg<<" us/tick incl checks="<<us/r.ticks<<'\n';
}
}
int main(int argc,char **argv) try {
    if(argc==2 && std::string_view(argv[1])=="--profile") {
        profile();
        return 0;
    }
    coldAndFlow();
    invalidRecords();
    nativeControl();
    burn(false,false);
    if(argc==2 && std::string_view(argv[1])=="--endurance") {
        burn(true,false);
        burn(true,true);
    }
    return 0;
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
