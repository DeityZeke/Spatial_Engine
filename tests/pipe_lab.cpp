#include "pipe_lab.hpp"
#include <source_location>
#include <string>
#include <random>

using namespace clearing;
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok) throw std::runtime_error("pipe lab line "+std::to_string(loc.line()));
}
int main() {
    for(unsigned i=1;i<=5;++i) {
        PipeLab lab(i);
        for(int j=0;j<125;++j) lab.advance();
        auto &line=lab.body();
        for(auto style:{Style::grid,Style::mesh}) {
            auto state=lab.checkpoint();
            auto size=lab.scene(style,true).items.size();
            check(size>500 && size<32768 && state==lab.checkpoint());
        }
        if(i==5) {
            check(lab.resting() && !lab.moved());
            lab.key('B');
            check(std::abs(lab.spill().kg-78.53981634)<1e-6 && line.broken());
        } else {
            check(lab.net()>0);
            lab.key('A');lab.key('F');
            check(line.rate()<0 && line.opening()==.25);
            lab.key('B');
            check(!line.broken());
        }
        auto other=PipeLab::restore(lab.checkpoint());
        for(int j=0;j<420;++j) {lab.advance();other.advance();}
        check(lab.checkpoint()==other.checkpoint());
        if(i!=5) check(lab.moved()>std::abs(lab.net()));
    }
    PipeLab test;
    for(int j=0;j<1000;++j) test.advance();
    check(test.resting() && std::abs(test.net()-60)<1e-8);
    test.key('2');
    check(test.body().contents().size()==3);
    test.key(' ');
    check(test.resting());
    std::mt19937 rng(1824);
    for(int i=0;i<20000;++i) {
        if(!(rng()%15)) test.key("AD XF"[rng()%5]);
        test.advance();
        if(!(i%213)) test=PipeLab::restore(test.checkpoint());
    }
    auto bad=test.checkpoint();
    bad[7]^=1;
    try {PipeLab::restore(bad);} catch(const std::invalid_argument &) {return 0;}
    return 1;
}
