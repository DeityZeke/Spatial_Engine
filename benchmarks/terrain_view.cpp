#include "terrain.hpp"
#include <chrono>
#include <iostream>
#include <string_view>
using namespace clearing;
using Clock=std::chrono::steady_clock;
static double us(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
int main() {
    Terrain t;
    Walker w;
    std::cout<<"case,samples,pages,upload_bytes,tracked_B,save_B,mean_us,p95_us,p99_us,worst_us,check\n";
    auto run=[&](std::string_view name,int n,auto op) {
        std::vector<double> samples;
        size_t pages=0,upload=0,sum=0;
        for(int i=0;i<n;++i) {
            auto start=Clock::now();
            auto changed=op(i);
            samples.push_back(us(start));
            pages+=changed.size();
            upload+=changed.size()*Terrain::pageWords*4;
            for(auto j:changed) sum+=t.page(j).words[7];
        }
        auto saved=t.checkpoint(w);
        double mean=0;
        for(double s:samples) mean+=s/n;
        std::sort(samples.begin(),samples.end());
        std::cout<<name<<','<<n<<','<<pages<<','<<upload<<','<<t.storageBytes()<<','<<saved.size()<<','
                 <<mean<<','<<samples[(n*95-1)/100]<<','<<samples[(n*99-1)/100]<<','<<samples.back()<<','<<sum<<'\n';
    };
    t.visit(w,1);
    auto start=Clock::now();
    auto map=Terrain::atlas(t.world());
    double dt=us(start);
    std::cout<<"atlas,1,0,"<<map.size()*4<<','<<map.capacity()*4<<",0,"<<dt<<','<<dt<<','<<dt<<','<<dt<<','<<map[0]<<'\n';
    w.eye={-1900,71,0};
    run("cold",1,[&](int){return t.prepare(w.eye);});
    run("still",1000,[&](int){return t.prepare(w.eye);});
    run("level",475,[&](int){w.eye.x+=8;return t.prepare(w.eye);});
    run("surface",475,[&](int){
        w.eye.x-=8;
        w.eye.y=t.world().surface(int(w.eye.x),0)+2.4;
        return t.prepare(w.eye);
    });
    run("full_rebuild",48,[&](int i){
        // Cold renderer baseline at positions taken every 80 m on the level traverse.
        // Alternate between two disjoint sections to force all slots to change.
        w.eye={-1900.+(i/2+(i%2)*24)*80,71,0};
        return t.prepare(w.eye);
    });
    t.visit(w,4);
    t.prepare(w.eye);
    run("cut",100,[&](int i){
        if(i%2) t.replace(w);else t.excavate(w);
        records::valid(t.world().count()==size_t(1-i%2));
        return t.prepare(w.eye);
    });
    t.excavate(w);
    auto save=t.checkpoint(w);
    run("restore",32,[&](int){
        t=Terrain::restore(save,w);
        return t.prepare(w.eye);
    });
}
