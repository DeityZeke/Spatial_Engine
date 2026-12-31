// The same driver can be compiled against ff0d109. Report incorrect
// outcomes alongside timings so the broken baseline remains measurable.
#include "terrain.hpp"
#include <chrono>
#include <iostream>
#include <string_view>

namespace {
using namespace clearing;
using Clock=std::chrono::steady_clock;
double us(Clock::time_point begin) {
    return std::chrono::duration<double,std::micro>(Clock::now()-begin).count();
}
bool survey(bool accept,int pass) {
    Terrain t;
    Walker w;
    t.visit(w,4);
    t.prepare(w.eye);
    auto hit=t.target(w);
    records::valid(hit && hit->kind==Rock::copper);
    auto before=t.checkpoint(w);
    bool accepted=true;
    auto start=Clock::now();
    try {t.populate(true,true,3701,accept,Uplands::Recipe::incised);}
    catch(const std::invalid_argument &){accepted=false;}
    double cost=us(start);
    auto bytes=t.checkpoint(w);
    bool kept=t.resident(hit->cell)==hit->kind;
    bool replay=false;
    try {
        Walker r;
        auto restored=Terrain::restore(bytes,r);
        replay=restored.checkpoint(r)==bytes;
    } catch(const std::invalid_argument &) {}
    bool correct=accepted==accept && replay && kept!=accept && (bytes!=before)==accept;
    std::cout<<(accept?"populate":"reject")<<','<<pass<<','<<cost<<','<<correct<<','<<bytes.size()<<'\n';
    return correct;
}
bool recovery() {
    bool passed=true;
    using Basin=Uplands::Basin;
    Geology g(4000,384,3701,3701,true);
    Uplands::Map land(g,true,true,Uplands::Recipe::incised);
    Basin wet(land,Basin::Layout::regions);
    wet.feeding=true;
    for(int i=0;i<960*60;++i)wet.advance();
    int region=Basin::owner(2*(wet.source/Basin::n*Basin::width+wet.source%Basin::n));
    records::valid(wet.owned(region)>0);
    for(int pass=0;pass<7;++pass)for(bool hold:{false,true}) {
        auto w=wet;
        w.suspend(region,hold);
        auto before=w.checkpoint();
        double recover=0,restore=0;
        bool correct=true;
        constexpr int rounds=512;
        for(int i=0;i<rounds;++i) {
            auto start=Clock::now();
            w.recover();
            recover+=us(start);
            correct&=hold?w.checkpoint()==before:!w.resident() && !w.feeding &&
                std::abs(w.reserve()-Basin::supply)<1.e-6;
            start=Clock::now();
            w.load(before);
            restore+=us(start);
            records::valid(before==w.checkpoint());
        }
        std::cout<<(hold?"suspended":"recover")<<','<<pass<<','<<recover/rounds<<','<<correct<<','<<before.size()<<'\n';
        std::cout<<(hold?"reload_held":"reload")<<','<<pass<<','<<restore/rounds<<",1,"<<before.size()<<'\n';
        passed&=correct;
    }
    return passed;
}
void advancement() {
    using Basin=Uplands::Basin;
    Geology g(4000,384,3701,3701,true);
    Uplands::Map land(g,true,true,Uplands::Recipe::incised);
    for(bool half:{false,true}) {
        constexpr int ticks=480*60;
        Basin control(land);
        control.feeding=true;
        for(int i=0;i<ticks;++i)control.advance(half);
        auto expected=control.checkpoint();
        for(int pass=0;pass<7;++pass) {
            Basin w(land,Basin::Layout::regions);
            w.feeding=true;
            auto start=Clock::now();
            for(int i=0;i<ticks;++i)w.advance(half);
            double cost=us(start)/ticks;
            records::valid(w.checkpoint()==expected);
            std::cout<<(half?"two_steps":"one_step")<<','<<pass<<','<<cost<<",1,"<<expected.size()<<'\n';
        }
    }
}
}
int main(int argc,char **argv) {
    std::cout<<"operation,pass,us,correct,save_bytes\n";
    std::string_view mode=argc==2?argv[1]:"";
    if(mode=="water")return recovery()?0:1;
    if(mode=="advance"){advancement();return 0;}
    if(mode!="survey")return 2;
    bool passed=true;
    for(int i=0;i<7;++i){passed&=survey(i%2,i);passed&=survey(!(i%2),i);}
    return passed?0:1;
}
