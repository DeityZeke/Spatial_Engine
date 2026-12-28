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
    std::cout<<"case,samples,pages,upload_bytes,tracked_B,save_B,mean_us,p95_us,p99_us,worst_us,check,mode,pass,p50_us,total_us\n";
    for(int pass=0;pass<3;pass++)for(int attempt=0;attempt<2;++attempt) {
        Terrain t;
        const bool ring=(pass+attempt)%2;
        t.reuseVertical=ring;
        const char *mode=ring?"slabs":"full";
        Walker w;
        auto run=[&](std::string_view name,int n,auto op) {
            std::vector<double> samples;
            size_t pages=0,upload=0,sum=0;
            for(int i=0;i<n;++i) {
                auto start=Clock::now();
                auto changed=op(i);
                samples.push_back(us(start));
                pages+=changed.size();
                for(auto id:changed)t.page(id).ranges([&](unsigned,auto words){upload+=words.size_bytes();});
                // Compare a matched physical sample on every visit even if the
                // policies retain different coverage beyond the visible sphere.
                for(int shift:{-9,0,7}) {
                    int x=int(std::floor(w.eye.x))+shift,y=int(std::floor(w.eye.y))-6,z=int(std::floor(w.eye.z));
                    auto code=t.resident({x,y,z});
                    records::valid(code==t.world().sample(x,y,z));
                    sum=sum*131+unsigned(code)+1;
                }
            }
            auto saved=t.checkpoint(w);
            double mean=0;
            for(double s:samples) mean+=s/n;
            std::sort(samples.begin(),samples.end());
            std::cout<<name<<','<<n<<','<<pages<<','<<upload<<','<<t.storageBytes()<<','<<saved.size()<<','
                     <<mean<<','<<samples[(n*95-1)/100]<<','<<samples[(n*99-1)/100]<<','<<samples.back()<<','<<sum<<','<<mode<<','<<pass
                     <<','<<samples[(n-1)/2]<<','<<mean*n<<'\n';
        };
        t.visit(w,1);
        auto start=Clock::now();
        auto map=Terrain::atlas(t.world());
        double dt=us(start);
        std::cout<<"atlas,1,0,"<<map.size()*4<<','<<map.capacity()*4<<",0,"<<dt<<','<<dt<<','<<dt<<','<<dt<<','<<map[0]<<','<<mode<<','<<pass<<','<<dt<<','<<dt<<'\n';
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
        run("diagonal",96,[&](int i){
            w.eye={-221.+4.*i,-12.+i*3.,-96.+3.*i};
            return t.prepare(w.eye);
        });
        run("descent_return",180,[&](int i){
            w.eye={.5,-350.+std::abs(90-i)*5.,31.5};
            return t.prepare(w.eye);
        });
        w.eye={.5,20.,31.5};
        t.prepare(w.eye);
        run("reverse_at_seam",80,[&](int i){
            w.eye.y=31.9+(i%2)*.2;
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
            t.reuseVertical=ring;
            return t.prepare(w.eye);
        });
    }
}
