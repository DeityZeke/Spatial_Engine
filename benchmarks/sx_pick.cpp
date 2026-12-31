#include "pick_comparison.hpp"
#include <bit>
#include <chrono>
#include <iostream>

using namespace clearing;
using Clock=std::chrono::steady_clock;
double us(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
int main() {
    Terrain t;
    Walker w;
    std::cout<<"site,state,pass,mode,prepare_us,rays,ns_ray,hits,checksum\n";
    auto run=[&](const char *site,const char *state,double cost=0.) {
        std::array<Walker,4096> rays;
        std::vector<survey_check::Result> reference(rays.size()),results(rays.size());
        int i=0;
        for(auto &r:rays) {
            r=w;
            r.pitch+=((i/64)-32)*.02;
            r.yaw+=((i%64)-32)*.02;
            ++i;
        }
        for(int rep=0;rep<7;++rep)for(int j=0;j<2;++j) {
            bool reuse=(rep+j)%2;
            auto mode=reuse?Terrain::Picking::reuse:Terrain::Picking::provider;
            auto start=Clock::now();
            for(size_t k=0;k<rays.size();++k)results[k]=t.target(rays[k],mode);
            double time=us(start);
            if(!rep && !j)reference=results;
            else records::valid(survey_check::sameBatch(reference,results));
            // Keep the historical CSV fields for comparison only.
            unsigned hits=0;
            uint64_t hash=0;
            for(const auto &q:results) {
                hash=std::rotl(hash,3);
                if(!q)continue;
                ++hits;
                hash^=std::bit_cast<uint64_t>(q->metres)^unsigned(q->kind);
            }
            std::cout<<site<<','<<state<<','<<rep<<','<<(reuse?"reuse":"direct")<<','<<cost
                     <<','<<rays.size()<<','<<1000.*time/rays.size()<<','<<hits<<','<<hash<<'\n';
        }
    };
    auto admit=[&](const char *site) {
        auto start=Clock::now();t.prepare(w.eye);
        run(site,"resident",us(start));
    };
    t.visit(w,4);run("ore","cold");admit("ore");
    t.excavate(w);run("ore","dirty");admit("cut");
    t.replace(w);t.visit(w,9);admit("shaped");
    t.populate(true,true,3701,true,Uplands::Recipe::incised);
    t.visitWest(w,7);run("gallery","cold");admit("gallery");
    w.pitch=-1.47;run("floor","resident");
    t.visitWest(w,0);admit("ice");
}
