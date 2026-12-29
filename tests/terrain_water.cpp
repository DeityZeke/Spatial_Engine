#include "terrain_water.hpp"
#include <source_location>
#include <string>

using namespace spatial;
namespace {
constexpr TerrainWater::Site site{-216,-23,22,16,-211,-16};
constexpr TerrainWater::Cell lip{-206,52,-15};
void check(bool ok,std::source_location l=std::source_location::current()){
    if(!ok)throw std::runtime_error("terrain water "+std::to_string(l.line()));
}
template<class F> void reject(F f){
    try{f();}catch(const std::invalid_argument &){return;}
    check(false);
}
void near(double a,double b){check(std::abs(a-b)<1.e-6);}
void audit(const Geology &g,const TerrainWater &w) {
    auto b=w.balance();
    double stock=b.collected+b.supply;
    for(unsigned i=0;i<w.size();++i) {
        auto s=w.site();
        check(w.floor(i)==g.surface(s.x+int(i%s.width),s.z+int(i/s.width)));
        double h=w.level(i)-w.floor(i);
        check(h>=0);
        stock+=1000*h;
    }
    for(auto &f:w.flights()){
        check(f.height()>w.level(f.to));
        stock+=1000*f.m3;
    }
    near(stock,12000);
    near(b.kgError,0);
    check(std::abs(b.jouleError)<.001);
    near(b.source+b.reach+b.outlet+b.flight+b.lower+b.collected,b.filled-b.withdrawn);
}
void transit() {
    Geology g;
    TerrainWater w(g,site);
    check(w.size()==352 && w.capacityKg()==12000 && w.lip()==53);
    check(w.transfer(0,12000));
    auto filled=w.checkpoint(g);
    check(!w.transfer(0,-3000) && !w.transfer(1,1));
    check(filled==w.checkpoint(g));
    check(w.transfer(1,-3000));
    for(unsigned i=0;i<w.size();++i) if(w.inlet(i))near(w.level(i),52.75);
    check(w.transfer(2,5000));
    for(int i=0;i<120;i++)w.advance();
    check(!w.active() && w.balance().source==12000);
    auto old=g.revision();
    check(w.edit(g,old,lip,false));
    check(!w.edit(g,old,lip,true) && !w.edit(g,g.revision(),lip,false));
    near(g.inventory().mass,1350);
    near(w.balance().source,12000);
    w.advance();
    auto q=w.balance();
    near(q.outlet,1000*hydraulicVolume(1,2,.43,9.81,1./60));
    check(q.outlet>0 && !q.reach && !q.flight);
    for(int i=1;i<360;i++)w.advance();
    q=w.balance();
    check(q.source<9000 && q.source>8000 && q.reach>0 && q.lower>0 && q.flight>0);
    audit(g,w);
    // Losing the journal while a batch falls does not cancel its obligation.
    auto before=w.checkpoint(g);
    auto g2=Geology::restore(g.checkpoint());
    auto other=TerrainWater::restore(before,g2);
    check(g2.journal().records().empty() && other.checkpoint(g2)==before);
    for(int i=0;i<900;i++) {
        w.advance();other.advance();
        if(i%59==0)check(w.checkpoint(g)==other.checkpoint(g2));
    }
    check(w.checkpoint(g)==other.checkpoint(g2) && w.balance().collected>100);
    check(w.edit(g,g.revision(),lip,true));
    near(g.inventory().mass,0);
    double held=w.balance().source;
    for(int i=0;i<180;++i)w.advance();
    near(w.balance().source,held);
    check(w.balance().collected>other.balance().collected);
    check(w.edit(g,g.revision(),lip,false));
    for(int i=0;i<180;++i)w.advance();
    check(w.balance().source<held);
    audit(g,w);
    check(w.recover(w.command()));
    near(w.balance().supply,12000);
    check(!w.recover(w.command()));
    audit(g,w);
    reject([&]{TerrainWater::restore(before,g);});
    before.back()^=1;
    reject([&]{TerrainWater::restore(before,g2);});
}
void changes() {
    Geology g;
    reject([&]{TerrainWater missing(g,{-2010,-23,22,16,-211,-16});});
    reject([&]{TerrainWater partial(g,{-211,-17,5,5,-211,-16});});
    TerrainWater w(g,site);
    check(w.transfer(0,12000));
    auto original=g.checkpoint(),dry=w.checkpoint(g);
    // Undercut with a roof at the same elevation as a neighbour's water.
    check(!w.edit(g,g.revision(),{-206,51,-15},false));
    check(!w.edit(g,g.revision(),{101,190,40},false));
    check(original==g.checkpoint() && dry==w.checkpoint(g));
    auto edit=[&](TerrainWater::Cell c){check(w.edit(g,g.revision(),c,false));};
    // A second route, one half blocked until the second piece moves.
    edit({-207,52,-16});
    for(int i=0;i<150;i++)w.advance();
    check(!w.balance().lower && !w.balance().flight);
    edit({-206,52,-16});
    for(int i=0;i<480;i++)w.advance();
    check(w.balance().lower>1);
    audit(g,w);
    edit({-211,51,-16});
    audit(g,w);
    auto independent=w;
    for(int i=0;i<42;++i) {
        edit({600+i,0,-3});
        w.advance();independent.advance();
    }
    check(w.flights().size()==independent.flights().size());
    for(unsigned i=0;i<w.size();++i)check(w.level(i)==independent.level(i));
    check(g.journal().affects(1,Geology::terrain,{Channel::geometry}));
    audit(g,w);
}
void raisedNeighbour() {
    Geology g;
    TerrainWater w(g,site);
    check(w.transfer(0,12000));
    // A deep hole receives falls from the undisturbed pool. Replacing
    // the adjacent block displaces water into their path in the same tick.
    for(int y=51;y>=49;--y)check(w.edit(g,g.revision(),{-211,y,-16},false));
    TerrainWater::Cell side{-210,51,-16};
    check(w.edit(g,g.revision(),side,false));
    w.advance();
    auto pending=w.flights().size();
    check(w.edit(g,g.revision(),side,true));
    check(w.flights().size()<pending);
    audit(g,w);
    auto saved=w.checkpoint(g);
    auto reload=TerrainWater::restore(saved,g);
    for(int j=0;j<60;++j){reload.advance();w.advance();}
    check(reload.checkpoint(g)==w.checkpoint(g));
}
void pendingLanding() {
    Geology g;
    TerrainWater w(g,site);
    TerrainWater::Cell target{-202,50,-15};
    check(w.edit(g,g.revision(),target,false));
    check(w.transfer(0,12000) && w.edit(g,g.revision(),lip,false));
    for(int i=0;i<180;++i)w.advance();
    auto before=w.checkpoint(g),terrain=g.checkpoint();
    check(std::any_of(w.flights().begin(),w.flights().end(),[](auto f){return f.to==14+8*22;}));
    check(!w.edit(g,g.revision(),target,true));
    check(g.checkpoint()==terrain && w.checkpoint(g)==before);
    audit(g,w);
}
}
int main(){transit();changes();pendingLanding();raisedNeighbour();}
