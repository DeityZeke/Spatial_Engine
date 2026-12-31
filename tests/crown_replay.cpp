#include "terrain.hpp"
#include <iostream>
#include <source_location>
using namespace clearing;
namespace {
void check(bool ok,std::source_location p=std::source_location::current()) {
    if(!ok)throw std::runtime_error("Crown replay "+std::to_string(p.line()));
}
void replay(unsigned seed,const char *file=nullptr){
    Terrain t;
    Walker w{};
    t.populate(true,true,seed,true,Uplands::Recipe::wild);
    auto &u=*t.uplands;
    auto &s=*u.crown;
    auto p=s.point(s.pass);
    t.visitScenic(w,{p+Vec{2,21,1},p,"Spill"});
    t.paused=true;
    std::vector<unsigned> stages(Uplands::crownWords);
    auto publish=[&](){
        u.publish([](unsigned,auto){});
        auto [offset,data]=u.publishCrown();
        std::copy(data.begin(),data.end(),stages.begin()+offset);
        check(u.publishCrown().second.empty());
        check(stages[2]==unsigned(s.wetCount()));
        for(int k=0;k<s.triangles;k++)check(std::bit_cast<float>(stages[4+k])==float(s.stage(k)));
        int i=s.i0+s.pass%s.n,j=s.j0+s.pass/s.n;
        check(u.overview(i,j)==s.point(s.pass).y && u.elevation(i,j)==s.point(s.pass).y);
    };
    publish();
    s.feeding=true;
    for(int i=0;i<1800;++i)t.advance(true);
    publish();
    auto first=s.checkpoint();
    u.earthwork(false,p,{});
    check(first==s.checkpoint());
    u.earthwork(false,w.eye,p);
    check(first==s.checkpoint());
    u.earthwork(false,w.eye,{});
    check(s.placed() && s.point(s.pass).y==p.y+4. && s.stock().volume==0);
    publish();
    for(int i=0;i<1800;++i)t.advance(true);
    auto bytes=file?save::read(file):t.checkpoint(w);
    Walker other{};
    auto copy=Terrain::restore(bytes,other);
    check(copy.paused && copy.uplands->atCrown(other.eye));
    check(bytes==copy.checkpoint(other));
    auto &v=*copy.uplands;
    check(v.crown->checkpoint()==s.checkpoint());
    auto joined=Uplands::Crown(u.land(),seed,Uplands::Crown::Layout::joined);
    joined.feeding=true;
    for(int i=0;i<3600;++i) {
        if(i==1800)check(joined.barrier(true));
        joined.advance();
    }
    check(s.checkpoint()==joined.checkpoint());
    v.publish([](unsigned,auto){});
    copy.visitWest(other,7);v.retire();check(!v.live());
    for(int i=0;i<313;++i) {copy.advance(true);t.advance(true);joined.advance();}
    check(!v.live() && s.checkpoint()==v.crown->checkpoint() && s.checkpoint()==joined.checkpoint());
    v.admit(copy.world());
    for(auto basin:{&u,&v}) {
        basin->earthwork(false,w.eye,{});
        basin->earthwork(true,w.eye,{});
        check(basin->crown->excavated() && basin->crown->stock().volume==128.);
    }
    publish();
    check(s.checkpoint()==v.crown->checkpoint());
    check(s.recover());publish();check(stages[2]==0 && std::abs(s.reserve()-2400)<1e-8);
    std::cout<<(file?file:"generated")<<" seed "<<seed<<" bytes "<<bytes.size()<<" wet replay matched\n";
}
}
int main(int argc,char **argv){
    if(argc==1)for(auto seed:{3701u,7793u,9187u})replay(seed);
    else for(int i=1;i<argc;i++)replay(3701,argv[i]);
}
