#include "terrain.hpp"
#include <iostream>
#include <source_location>
using namespace clearing;
namespace {
using Air=Terrain::Gallery;
void check(bool ok,std::source_location p=std::source_location::current()) {
    if(!ok)throw std::runtime_error("Gallery replay "+std::to_string(p.line()));
}
void run(unsigned seed,const char *file=nullptr) {
    Terrain t;
    Walker w{};
    t.populate(true,true,seed,true,Uplands::Recipe::wild);
    t.paused=true;
    check(t.visitGallery(w) && t.atGallery(w.eye));
    auto &s=*t.gallery;
    check(s.release());
    s.seal(Air::north,true);
    for(int i=0;i<1800;i++)t.advance(true);
    auto record=file?save::read(file):t.checkpoint(w);
    Walker o{};
    auto restored=Terrain::restore(record,o);
    check(restored.torch==2 && restored.atGallery(o.eye) && restored.paused && restored.checkpoint(o)==record);
    auto &copy=*restored.gallery;
    check(s.checkpoint(t.world())==copy.checkpoint(restored.world()));
    check(!copy.release() && copy.sealed(Air::north));
    check(copy.flux(Air::north)==0. && copy.used());
    auto snapshot=copy.inventory();
    for(int i=0;i<60;++i)restored.advance();
    check(snapshot==copy.inventory());
    double observed=0;
    copy.visitTracer([&](Vec p,double g,int volume){
        check(copy.bounds().contains(p) && g>0 && volume>0);
        observed+=g;
    });
    check(std::abs(observed-snapshot.smoke)<1.e-8);
    for(auto x:{&s,&copy}){
        x->wind(-6);x->seal(Air::north,false);x->seal(Air::shaft,true);
    }
    restored.visitEast(o,0);
    auto &basin=*restored.uplands->crown;
    basin.feeding=true;
    for(int i=0;i<1811;++i) {t.advance(true);restored.advance(true);}
    check(s.checkpoint(t.world())==copy.checkpoint(restored.world()));
    check(basin.wetCount()>0 && t.uplands->crown->wetCount()==0);
    check(std::abs(copy.inventory().smoke+copy.exported().smoke-Air::tracer)<1e-7);
    auto joint=restored.checkpoint(o);
    auto server=Terrain::restore(joint,o);
    check(server.checkpoint(o)==joint && bool(server.gallery));
    check(server.visitGallery(o) && server.gallery->clock()==3611);
    check(!server.gallery->release());
    for(int i=0;i<49;++i){server.advance(true);restored.advance(true);}
    check(server.gallery->inventory()==copy.inventory());
    check(server.uplands->checkpoint()==restored.uplands->checkpoint());
    std::cout<<seed<<" "<<(file?file:"generated")<<" bytes "<<record.size()<<" tracer g "<<snapshot.smoke
             <<" after reversal "<<copy.inventory().smoke<<" joint bytes "<<joint.size()<<'\n';
}
}
int main(int argc,char **argv){
    if(argc==1)for(auto seed:{3701u,7793u,9187u})run(seed);
    else for(int i=1;i<argc;i++)run(3701,argv[i]);
}
