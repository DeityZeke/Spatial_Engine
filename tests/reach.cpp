#include "../examples/river_reach.hpp"
#include <cmath>
#include <iostream>
#include <source_location>

namespace {
using namespace spatial;
using Port=TerrainWater::Port;
using Plan=reach::Plan;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("Ridge check failed at "+std::to_string(at.line()));
}
struct Site {
    Geology g;
    TerrainWater water{g,reach::site};
    void work(Plan task,bool back=false) {
        check(water.editBatch(g,g.revision(),reach::work(g,task,back),back));
        auto bytes=water.checkpoint(g);
        // A new discovery certifies every lateral support again.
        check(TerrainWater::restore(bytes,g).checkpoint(g)==bytes);
    }
    void run(unsigned count) {
        while(count--) {
            water.advance();
            auto b=water.balance();
            check(std::abs(b.kgError)<1.e-6 && std::abs(b.jouleError)<1.e-3);
            check(std::abs(b.source+b.receiver+b.overflow+b.reach+b.supply+b.flight+b.collected-32000)<1.e-6);
        }
    }
    void fill(double upper=19000) {
        check(water.transfer(0,upper));
        run(10);
        check(water.balance().source==upper && !water.balance().flight && !water.balance().reach);
        work(Plan::channel);
    }
};
double middle(const TerrainWater &w) {
    unsigned a=reach::index(-881,19),b=a+reach::site.width;
    for(auto f:w.flows()) {
        if(f.from==a && f.to==b)return f.m3s;
        if(f.from==b && f.to==a)return -f.m3s;
    }
    return 0;
}
void physical() {
    Site open;
    auto &w=open.water;
    check(w.capacityKg()==32000 && w.lip()==49);
    check(w.floor(reach::index(-881,16))==48 && w.floor(reach::index(-881,25))==45);
    check(w.floor(reach::index(-882,25))==46 && w.floor(reach::index(-883,25))==45);
    open.fill();
    check(open.g.count()==22);
    open.run(1);
    // One open face of width 1, unit donor, initially dry on a flat bed.
    check(std::abs(w.balance().netOutM3s-.5*std::sqrt(9.81))<1.e-10);
    check(!w.balance().flight && !w.balance().receiver && !w.balance().overflow);
    open.run(1);
    check(w.balance().flight>0 && !w.balance().receiver);
    open.run(238);
    check(w.balance().receiver>500 && !w.balance().overflow);
    auto dam=open;
    dam.work(Plan::barrier,true);
    auto mid=reach::index(-881,19);
    check(dam.g.count()==20 && dam.water.floor(reach::index(-881,21))==47);
    check(dam.water.level(mid)==w.level(mid)); // upstream response takes time
    dam.run(120);open.run(120);
    check(dam.water.level(mid)>w.level(mid)+.7 && middle(dam.water)<middle(w)*.5);
    auto bypass=dam;
    bypass.work(Plan::bypass);
    dam.work(Plan::barrier);
    dam.run(60);open.run(60);bypass.run(60);
    check(middle(dam.water)>middle(w)+.6 && bypass.water.balance().overflow>50);
    check(!w.balance().overflow);
    open.run(540);
    check(w.balance().overflow>100 && w.balance().receiver>3000 && !w.balance().collected);
    check(w.edit(open.g,open.g.revision(),reach::sill,false));
    check(w.floor(reach::index(-882,25))==45);
    open.run(60);
    check(w.edit(open.g,open.g.revision(),reach::sill,true));
    check(w.floor(reach::index(-882,25))==46);
    check(w.recover(w.command()) && std::abs(w.balance().supply-32000)<1.e-7);
    for(unsigned i=0;i<w.size();++i)check(w.momentum(i)==Vec{} && w.floor(i)==w.level(i));

    Site primed;
    primed.fill();
    check(primed.water.transfer(1,3000,Port::receiver));
    bool uphill=false,reverse=false;
    for(int i=0;i<600;++i) {
        auto &p=primed.water;
        double gradient=p.level(mid+reach::site.width)-p.level(mid);
        primed.run(1);
        double q=middle(p);
        uphill|=gradient>.0001 && q>.05;
        reverse|=q<-.05;
    }
    check(uphill && reverse);
}
void residence() {
    Site full;
    full.fill();
    full.run(50);
    auto partial=full;
    auto &p=partial.water;
    check(p.balance().flight>0);
    p.reduce(1,true);
    check(p.currentBytes()<full.water.currentBytes());
    for(int tick=0;tick<1200;++tick) {
        if(tick==100)p.reduce(0,true);
        if(tick==150) {
            auto wet=p.checkpoint(partial.g);
            p=TerrainWater::restore(wet,partial.g);
            p.reduce(0,true);
        }
        if(tick==220)p.reduce(1,true);
        if(tick==300 || tick==380)for(auto s:{&partial,&full})s->work(Plan::barrier,tick==300);
        if(tick==470)p.reduce(0,false);
        if(tick==900)p.reduce(1,false);
        full.run(1);
        partial.run(1);
        if(tick%10==0 || tick==1199)check(p.checkpoint(partial.g)==full.water.checkpoint(full.g));
    }
    check(p.balance().overflow>0);
}
void refill() {
    Site s;
    s.fill();
    auto &w=s.water;
    s.run(1800);
    check(w.transfer(w.command(),19000));
    s.run(19800);
    auto film=w.balance();
    check(film.source>55 && film.source<65 && film.netOutM3s>0 && film.netOutM3s<.005);
    s.run(3600);
    check(w.balance().source<film.source-10);
    check(w.recover(w.command()) && std::abs(w.balance().supply-32000)<1.e-7);

    // Recover leaves the cut open. Rapid top-ups used to produce a
    // nonzero impulse in a dry column several ticks after the keypress.
    for(int gap:{0,1,7,8,11,16,22,30,40,60}) {
        auto again=s;
        auto &water=again.water;
        check(water.transfer(water.command(),19000));
        again.run(gap);
        check(water.transfer(water.command(),19000)==(gap!=0));
        again.run(720);
        auto snap=water.checkpoint(again.g);
        check(TerrainWater::restore(snap,again.g).checkpoint(again.g)==snap);
        check(water.balance().receiver>0);
    }
}
// Exercise very shallow tails as well as repeated changes of bed and head.
void endurance() {
    for(unsigned variant=0;variant<3;++variant) {
        Site s;
        auto &w=s.water;
        check(w.transfer(0,19000));
        s.work(Plan::channel);
        bool closed=false;
        unsigned changes=0;
        for(unsigned i=0;i<36000;++i) {
            if(variant && i%480==202) {
                auto cells=reach::work(s.g,Plan::barrier,!closed);
                if(w.editBatch(s.g,s.g.revision(),cells,!closed)) {
                    closed=!closed;
                    ++changes;
                }
            }
            if(variant && i%1093==900)w.transfer(w.command(),3000);
            if(variant && i%2013==49)w.transfer(w.command(),-2000,Port::receiver);
            if(variant==2 && i==663)s.work(Plan::bypass);
            s.run(1);
            if(i%60==0) {
                auto bytes=w.checkpoint(s.g);
                check(TerrainWater::restore(bytes,s.g).checkpoint(s.g)==bytes);
            }
        }
        check(!variant || changes>60);
        auto b=w.balance();
        std::cout<<"600s variant "<<variant<<" dam changes "<<changes<<" kg "<<b.kgError
                 <<" J "<<b.jouleError<<" collected kg "<<b.collected<<'\n';
    }
}
void rejection() {
    Site s;
    s.fill();
    s.run(60);
    auto &w=s.water;
    auto before=w.checkpoint(s.g),rock=s.g.checkpoint();
    auto c=reach::dam;
    std::array<reach::Cell,2> twice{c,c};
    check(!w.editBatch(s.g,s.g.revision(),twice,true));
    check(!w.edit(s.g,s.g.revision()-1,c,true) && !w.transfer(0,1));
    // A buried excavation would invalidate lateral support.
    check(!w.edit(s.g,s.g.revision(),{-881,46,17},false));
    check(w.checkpoint(s.g)==before && s.g.checkpoint()==rock);
    auto reject=[&](const save::Bytes &bytes){
        try {TerrainWater::restore(bytes,s.g);}
        catch(const std::invalid_argument &) {return true;}
        return false;
    };
    auto bad=before;
    bad[bad.size()/2]^=16;
    check(reject(bad));
    // Forge horizontal momentum on a dry corner, retaining a valid outer checksum.
    records::Writer forged;
    forged.data.assign(before.begin(),before.end()-4);
    size_t pos=2*4+2*8+6*4+3*4+3*4;
    forged.data[pos+7]=63;
    records::seal(forged);
    check(reject(forged.data));
    int y=s.g.surface(100,100)-1;
    check(w.edit(s.g,s.g.revision(),{100,y,100},false));
    check(reject(before));
    check(TerrainWater::restore(w.checkpoint(s.g),s.g).balance().flight==w.balance().flight);
}
}
int main(){physical();residence();refill();rejection();endurance();}
