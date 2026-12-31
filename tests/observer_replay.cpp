#include "survey_origin.hpp"
#include "survey_observer.hpp"
#include <iostream>
#include <source_location>

namespace {
using namespace clearing::survey;
void check(bool ok,std::source_location p=std::source_location::current()) {
    if(!ok)throw std::runtime_error("observer replay "+std::to_string(p.line()));
}
// Full enumeration, including dry triangles. Distinct from the incremental
// public projection. The Crown patch origin is the southwest station.
void compare(const Water &s,const Rows &rows,obs::View v) {
    size_t count=0;
    auto p=s.point(0);
    for(int k=0;k<Water::triangles;++k) {
        double x=p.x+4*((k/2)%64+(k%2?1.:2.)/3);
        double z=p.z+4*(k/128+(k%2?2.:1.)/3);
        if(x<16*(v.centre.x-2) || x>=16*(v.centre.x+3) || z<16*(v.centre.z-2) ||
           z>=16*(v.centre.z+3) || s.volume(k)<=0)continue;
        auto r=rows.at(k+1);
        check(std::abs(x-r.x)<1e-9 && std::abs(z-r.z)<1e-9 && r.y==s.stage(k));
        check(r.appearance==(v.appearance?unsigned(1+Water::owner(k)):0));
        ++count;
    }
    check(count==rows.size());
}
auto run(const spatial::save::Bytes &start,obs::Mode mode) {
    clearing::Walker w;
    auto t=clearing::Terrain::restore(start,w);
    auto &s=*t.uplands->crown;
    auto group=centre(s.point(s.pass));
    WetSurface sample;
    obs::Publisher p(sample.sources(),mode,8);
    obs::Stats stats;
    Rows held;
    for(int n=0;n<16;++n){
        for(int i=0;i<12;++i)t.advance(true);
        if(n==13)check(s.recover());
        if(n==14)s.feeding=true;
        sample.update(s);
        std::array<std::optional<obs::View>,8> views;
        views.fill(group);
        views[5]=centre(s.point(s.source),n%2);
        views[6]=centre(s.point(s.downstream),false);
        if(n>=2 && n<=9)views[7].reset();
        p.publish(views,stats);
        for(int i=0;i<8;++i){
            if(!views[i]){check(confirmed(p,i)==held);continue;}
            if(auto v=p.pending(i)){
                check(!p.deliver(i,v+1,stats));
                check(p.deliver(i,v,stats) && !p.deliver(i,v,stats));
            }
            check(p.view(i)==views[i]);
            if(i==0 || i>=5)compare(s,confirmed(p,i),*views[i]);
            else check(confirmed(p,i)==confirmed(p,0));
        }
        if(n==1){held=confirmed(p,7);check(!held.empty());}
        if(n==10)check(confirmed(p,7)!=held);
    }
    std::cout<<"plans "<<stats.plans<<" projected "<<stats.projected<<" recoveries "<<stats.recoveries<<"\n";
    if(mode==obs::Mode::vector)check(stats.recoveries>0);
    return std::pair{t.checkpoint(w),stats.plans};
}
}
int main(int argc,char **argv){
    for(int i=1;i<std::max(argc,2);++i){
        auto start=survey_test::origin(argc==1?nullptr:argv[i]);
        auto [direct,many]=run(start,obs::Mode::direct);
        auto [shared,few]=run(start,obs::Mode::vector);
        check(shared==direct && few<many);
    }
}
