#include "spill_lab.hpp"
#include <source_location>
#include <string>
#include <random>

using namespace clearing;
namespace {
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok) throw std::runtime_error("spill lab line "+std::to_string(loc.line()));
}
void reject(auto fn) {
    try {fn();} catch(const std::invalid_argument &) {return;}
    check(false);
}
void settle(SpillLab &lab) {
    for(int i=0;i<3600 && !lab.resting();++i) lab.advance();
    check(lab.resting());
    check(lab.body().falling().empty());
    check(SpillLab::restore(lab.checkpoint()).checkpoint()==lab.checkpoint());
}
}
int main() {
    for(unsigned k=1;k<=6;++k) {
        SpillLab lab(k);
        double kg=lab.body().tank().water.kg;
        for(int i=0;i<11;++i) lab.advance();
        check(lab.measure().flight>0 && lab.measure().upper==0);
        auto bytes=lab.checkpoint();
        auto replay=SpillLab::restore(bytes);
        bytes.pop_back();
        reject([&]{SpillLab::restore(bytes);});
        for(int i=0;i<90;++i) {
            lab.advance();replay.advance();
            auto r=lab.measure();
            check(std::abs(r.left+r.right+r.upper+r.flight+lab.body().tank().water.kg+
                           lab.body().overflow().kg-kg)<1e-9);
        }
        check(lab.checkpoint()==replay.checkpoint());
        for(auto style:{Style::grid,Style::mesh}) {
            auto size=lab.scene(style,true).items.size();
            check(size<32768 && lab.scene(style,false).items.size()<size);
        }
        settle(lab);
        auto r=lab.measure();
        check(lab.body().tank().water.kg==0);
        check((lab.body().overflow().kg>0)==(k==6));
        if(k==1 || k==5) check(std::abs(r.left-kg/2)<.001 && std::abs(r.left-r.right)<1e-8);
        if(k==2 || k==3) {
            // One closed gate leaves a shallow pocket below its neighbour.
            check(r.upper>.45 && r.upper<.48);
            check((k==2?r.left:r.right)>kg-.48 && (k==2?r.right:r.left)==0);
            lab.key('B');
            check(lab.joined() && !lab.resting());
            settle(lab);
            check(lab.measure().left>22 && lab.measure().right>22);
        }
        if(k==4 || k==6) {
            check(!r.left && !r.right && r.upper>47.99);
            lab.key('A');
            check(!lab.closed(false) && lab.closed(true) && !lab.resting());
            settle(lab);
            check(lab.measure().left>47.5 && !lab.measure().right);
        }
    }
    SpillLab lab;
    lab.advance();
    lab.key(' ');
    check(!lab.key('F'));
    for(int i=0;i<18;++i) lab.advance();
    check(!lab.measure().flight && lab.measure().upper>0);
    settle(lab);
    check(!lab.body().tank().open && lab.body().tank().water.kg>47);
    lab.key(' ');
    check(!lab.resting());
    settle(lab);
    reject([]{SpillLab invalid(7);});
    // A valid outer checksum cannot authorize a different batch recipe.
    auto bytes=lab.checkpoint();
    bytes[4]=5;
    records::Writer w;
    bytes.resize(bytes.size()-4);w.data=std::move(bytes);
    w.put(records::checksum(w.data));
    reject([&]{SpillLab::restore(w.data);});

    // Edit during flight, while overflowing, and between transfers. Keep
    // each control independent of solver timing and the presence of a view.
    std::mt19937 rng(819);
    for(int n=0;n<24;++n) {
        SpillLab changed(n%6+1);
        for(unsigned i=0;i<500;++i) {
            if(rng()%8==0) changed.key(" ADBF"[rng()%5]);
            changed.advance();
            if(i%71==0) changed=SpillLab::restore(changed.checkpoint());
        }
        settle(changed);
    }
}
