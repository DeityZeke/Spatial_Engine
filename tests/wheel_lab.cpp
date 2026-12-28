#include "wheel_lab.hpp"
#include <source_location>
#include <string>
using namespace clearing;
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok) throw std::runtime_error("wheel lab line "+std::to_string(loc.line()));
}
int main() {
    for(unsigned k=10;k<=18;++k) {
        WheelLab lab(k,{180});
        lab.key('1'+int(k-10));
        for(int i=0;i<110;++i) lab.advance();
        for(auto style:{Style::grid,Style::mesh})
            check(lab.scene(style,true).items.size()<32768);
        for(char key:std::string("FJALD JF G")) {
            lab.key(key);
            auto resumed=WheelLab::restore(lab.checkpoint());
            for(int i=0;i<30;++i) {lab.advance();resumed.advance();}
            check(lab.checkpoint()==resumed.checkpoint());
        }
        lab.key('C');
        check(lab.governorLab() && lab.body().channel().slots==360);
    }
    // Delay alone changes a stable partial opening into repeated closures.
    for(unsigned slots:{0,180}) {
        WheelLab regulator(6,{slots});
        unsigned closures=0;
        double low=.14,high=0;
        for(int i=0;i<360;++i) {
            auto &gate=regulator.body().gate();
            auto before=gate.lift();
            regulator.advance();
            if(before && !gate.lift()) ++closures;
            if(i>=120) {
                low=std::min(low,gate.lift());
                high=std::max(high,gate.lift());
            }
        }
        if(slots) check(closures>=2 && !low && high==.14);
        else check(!closures && low>.055 && high<.057);
    }
    WheelLab race;
    for(unsigned slots:{60,180,360,0}) {
        race.key('C');
        check(race.body().channel().slots==slots);
        for(char trial:std::string("24678")) {
            race.key(trial);
            for(int i=0;i<25;++i) race.advance();
            auto before=race.checkpoint();
            if(race.body().transit().water.kg) {
                check(race.key('R') && race.checkpoint()==before);
                for(auto style:{Style::grid,Style::mesh})
                    check(race.scene(style,true).items.size()<32768);
            }
            auto resumed=WheelLab::restore(before);
            for(int i=0;i<300;++i) {
                race.advance();
                resumed.advance();
                auto &a=race.body();
                check(std::abs(a.tank(0).kg+a.tank(1).kg+a.transit().water.kg-1500)<1e-7);
            }
            check(race.checkpoint()==resumed.checkpoint());
        }
    }
    for(unsigned k=1;k<=9;++k) {
        WheelLab w;
        w.key('0'+int(k));
        double initial=w.body().gate().energy();
        auto audit=[&] {
            auto &wheel=w.body();
            auto &g=wheel.gate();
            auto &q=g.ledger();
            // Cancel the internal port. A rack transfer is never an
            // outside source or delivery to a second consumer.
            double external=q.externalJ-wheel.train().ledger().rackJ;
            double stored=g.energy()+wheel.train().kinetic()+
                          (wheel.linked()?0:wheel.kinetic());
            double out=wheel.flowLoss()+wheel.mechanicalLoss()+q.frictionJ+q.stopJ+
                       (wheel.linked()?0:wheel.delivery());
            check(std::abs(initial+external-stored-out)<1e-7);
        };
        for(int i=0;i<60;++i) w.advance();
        audit();
        auto &a=w.body();
        if(k==3) check(!a.speed() && !a.delivery() && w.step().torque>0);
        if(k==4) check(a.speed()<0);
        if(k==5) check(a.resting() && !a.gate().ledger().grossKg);
        if(k==2) check(a.delivery()>0);
        if(k==6) check(a.gate().lift()>.05 && a.gate().lift()<.06 && !a.speed() && a.gate().rate()>0);
        if(k==8) check(a.resting() && !a.gate().lift() && a.delivery()>0);
        for(auto style:{Style::grid,Style::mesh}) {
            auto n=w.scene(style,true).items.size();
            check(n>100 && n<32768 && n>=w.scene(style,false).items.size());
        }
        auto copy=WheelLab::restore(w.checkpoint());
        for(char key:std::string("FD ARFG")) {
            w.key(key);
            copy.key(key);
            for(int i=0;i<60;++i) {w.advance();copy.advance();}
            check(w.checkpoint()==copy.checkpoint());
            audit();
            check(a.residual()<1e-7);
        }
        auto record=w.checkpoint();
        record.back()^=1;
        try {WheelLab::restore(record);check(false);}catch(const std::invalid_argument &){}
    }
}
