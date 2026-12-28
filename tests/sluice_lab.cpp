#include "sluice_lab.hpp"
#include <random>
#include <source_location>
#include <string>

using namespace clearing;
namespace {
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok) throw std::runtime_error("sluice lab line "+std::to_string(loc.line()));
}
void reject(auto fn) {
    try {fn();} catch(const std::invalid_argument &) {return;}
    check(false);
}
void run(SluiceLab &lab,unsigned ticks) {
    for(unsigned i=0;i<ticks;++i) lab.advance();
}
}
int main() {
    reject([]{SluiceLab invalid(0);});
    reject([]{SluiceLab invalid(10);});
    for(unsigned k=1;k<=9;++k) {
        SluiceLab lab;
        lab.key('0'+int(k));
        check(lab.checkpoint()==SluiceLab(k).checkpoint());
        run(lab,18);
        for(auto style:{Style::grid,Style::mesh}) {
            auto n=lab.scene(style,true).items.size();
            check(n>100 && n<32768 && n>lab.scene(style,false).items.size());
        }
        auto record=lab.checkpoint();
        auto copy=SluiceLab::restore(record);
        check(copy.checkpoint()==record);
        run(lab,360);
        run(copy,360);
        check(lab.checkpoint()==copy.checkpoint());
        auto &s=lab.body();
        check(std::abs(s.residual())<1e-7);
        if(k==1 || k==3 || k==5)
            check(s.lift()==.30 && lab.resting() && std::abs(s.water(0).kg-500)<1e-7);
        if(k==6) check(!s.ledger().grossKg && !s.normal() && s.lift()==.30);
        record.back()^=1;
        reject([&]{SluiceLab::restore(record);});
    }
    SluiceLab equal(7),triple(8),leaky(9);
    run(equal,60);run(triple,60);run(leaky,60);
    check(equal.resting() && !equal.body().lift() && triple.body().lift()>.02);
    check(leaky.body().lift()>.02 && leaky.shaft()->liftThreshold()<5.7);
    triple.key('F');
    run(triple,30);
    check(!triple.body().speed() && triple.shaft()->ledger().brakeJ>0);
    triple.key('F');
    run(triple,180);
    check(triple.body().lift()==.3);
    triple.key('B');
    triple.key('X');
    run(triple,120);
    check(triple.body().lift()==.1 && !triple.shaft()->speed());
    triple.key('B');
    triple.key('Q');
    triple.key('Z');
    check(triple.shaft()->inputTorque()==.1);
    run(triple,120);
    check(triple.resting() && !triple.body().lift());
    // A single kilogram or a small initial leak can both change the result.
    SluiceLab held(2),seep(3);
    auto &s=held.body();
    check(held.resting() && std::abs(s.normal()-735.75)<1e-9);
    run(held,36);
    run(seep,36);
    check(s.lift()==0 && !s.ledger().grossKg);
    check(seep.body().lift()==.02 && seep.body().ledger().grossKg>0);
    check(seep.body().normal()<s.normal());
    held.key('D');
    check(s.drive().counterKg==28 && !held.resting());
    run(held,90);
    run(seep,90);
    check(s.lift()==.30 && seep.body().lift()==.30);
    auto flow=s.rate(),pressure=s.normal(),gross=s.ledger().grossKg;
    held.key('R');
    check(flow>0 && s.rate()==-flow && pressure>0 && s.normal()==-pressure && s.ledger().grossKg==gross);
    held.key(' ');
    run(held,45);
    check(s.lift()==0 && !s.rate() && s.ledger().grossKg>gross);
    auto shut=held.checkpoint();
    check(held.key('B') && held.checkpoint()==shut);
    held.key(' ');
    run(held,90);
    check(s.lift()==.30);
    held.key('B');
    check(s.drive().stop==.10);

    SluiceLab jam(4);
    auto &g=jam.body();
    run(jam,45);
    check(g.lift()==.10 && !g.speed() && g.rate()>0 && !jam.resting());
    jam.key('B');
    run(jam,45);
    check(!g.lift() && !g.drive().stop && jam.resting() && g.water(0).kg>g.water(1).kg);
    jam.key('G');
    check(jam.showEnergy() && !SluiceLab::restore(jam.checkpoint()).showEnergy());
    for(int i=0;i<11;++i) jam.key('E');
    check(g.drive().force==200 && !jam.resting());
    jam.key('Q');check(g.drive().force==180);
    jam.key('X');check(g.drive().force==0 && jam.resting());
    auto before=jam.checkpoint();
    reject([&]{jam.advance(-1);});
    check(before==jam.checkpoint());

    // Rechecking the wrapper checksum cannot make a wet trial a dry one.
    records::Writer w;
    w.data.assign(before.begin(),before.end()-4);
    w.data[4]=6;
    w.put(records::checksum(w.data));
    reject([&]{SluiceLab::restore(w.data);});
    std::mt19937 random(714);
    for(int i=0;i<3000;++i) {
        if(random()%5==0) jam.key(" ADQEXRB"[random()%8]);
        jam.advance();
        check(g.lift()>=g.drive().stop && g.lift()<=.30 && std::abs(g.residual())<1e-7);
        if(i%47==0) {
            auto copy=SluiceLab::restore(jam.checkpoint());
            jam.advance();copy.advance();
            check(jam.checkpoint()==copy.checkpoint());
        }
    }
}
