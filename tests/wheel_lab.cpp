#include "wheel_lab.hpp"
#include <source_location>
#include <string>
using namespace clearing;
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok) throw std::runtime_error("wheel lab line "+std::to_string(loc.line()));
}
int main() {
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
