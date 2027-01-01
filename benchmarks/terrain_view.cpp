#include "terrain.hpp"
#include "forest.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string_view>
#include <thread>
using namespace clearing;
using Clock=std::chrono::steady_clock;
static double us(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
// Optional packet evidence is written outside every timed interval.
static int riverlands(const char *filename) {
    std::ofstream out;
    if(filename) {
        if(std::filesystem::exists(filename))throw std::invalid_argument("packet file already exists");
        out.exceptions(std::ios::badbit|std::ios::failbit);
        out.open(filename,std::ios::binary);
    }
    auto packet=[&](unsigned offset,std::span<const uint32_t> words) {
        if(!filename)return;
        uint32_t header[]={offset,uint32_t(words.size())};
        out.write(reinterpret_cast<const char *>(header),sizeof header);
        out.write(reinterpret_cast<const char *>(words.data()),std::streamsize(words.size_bytes()));
    };
    Terrain t;
    t.populate(true,true,3701,true,Uplands::Recipe::wild,Geology::Layout::riverlands);
    std::cout<<"phase,sample,pages,upload_B,prepare_us\n";
    for(int i=0;i<3;++i) {
        auto start=Clock::now();
        auto map=Terrain::atlas(t.world());
        auto elapsed=us(start);
        packet(0,map);
        std::cout<<"atlas,"<<i<<",0,"<<map.size()*4<<','<<elapsed<<'\n';
    }
    auto sample=[&](const char *name,int i,Vec eye,unsigned expected) {
        auto start=Clock::now();
        auto pages=t.prepare(eye);
        auto elapsed=us(start);
        records::valid(pages.size()==expected);
        size_t bytes=0;
        for(auto id:pages)t.page(id).ranges([&](unsigned offset,auto words) {
            packet(Terrain::mapWords+id*Terrain::pageWords+offset,words);
            bytes+=words.size_bytes();
        });
        std::cout<<name<<','<<i<<','<<pages.size()<<','<<bytes<<','<<elapsed<<'\n';
    };
    for(int i=0;i<24;++i)sample("jump",i,{-1800.+i*152,42.+32*(i%4),-200.},Terrain::slots);
    sample("start",0,{-988.,95.,-120.},Terrain::slots);
    for(int i=0;i<96;++i)sample("slide",i,{-980.+i*8,95.,-120.},Terrain::across);
    for(int i=0;i<96;++i)sample("still",i,{-220.,95.,-120.},0);
    if(filename)out.close();
    return 0;
}
// Time the calling thread. Pace ordinary movement at an 8 ms target so
// generation can overlap the interval, then deliberately outrun the worker.
// Compare every published byte after timing, independent of thread timing.
static int moving() {
    Terrain original;
    original.populate(true,true,3701,true,Uplands::Recipe::wild,Geology::Layout::riverlands);
    std::cout<<"mode,phase,frame,pages,prepare_us,queued,used,missed,discarded,pending,upload_B,max_strip_B\n";
    using Packet=std::pair<unsigned,Terrain::Page>;
    std::vector<std::vector<Packet>> control;
    for(bool async:{false,true}) {
        Terrain t=original;
        Terrain::Stream stream;
        size_t cursor=0;
        auto frame=[&](const char *phase,unsigned i,Vec eye,bool pace=true) {
            auto start=Clock::now();
            auto changed=async?t.prepareMoving(eye,stream):t.prepare(eye);
            auto elapsed=us(start);
            size_t bytes=0;
            for(unsigned id:changed)t.page(id).ranges([&](unsigned,auto words){bytes+=words.size_bytes();});
            if(!async) {
                auto &packets=control.emplace_back();
                packets.reserve(changed.size());
                for(auto id:changed)packets.emplace_back(id,t.page(id));
            } else {
                auto &packets=control.at(cursor++);
                records::valid(packets.size()==changed.size());
                for(size_t j=0;j<changed.size();++j) {
                    auto &[id,b]=packets[j];
                    auto &a=t.page(changed[j]);
                    records::valid(id==changed[j] && a.words==b.words && a.changed==b.changed);
                }
            }
            auto &f=stream.arrivals;
            std::cout<<(async?"predict":"blocking")<<','<<phase<<','<<i<<','<<changed.size()<<','<<elapsed
                     <<','<<f.queued<<','<<f.used<<','<<f.missed<<','<<f.discarded<<','<<f.pending<<','<<bytes
                     <<','<<(async?sizeof(Terrain::Page)*Terrain::Stream::limit:0)<<'\n';
            if(pace)std::this_thread::sleep_until(start+std::chrono::milliseconds(8));
        };
        frame("start",0,{-991,95,-120});
        for(int i=1;i<=128;++i)frame("flight",i,{-991.+1.5*i,95,-120});
        for(int i=1;i<=64;++i)frame("reverse",i,{-799.-1.5*i,95,-120});
        for(int i=1;i<=64;++i)frame("diagonal",i,{-895.-2.*i,95,-120.+2.*i});
        for(int i=1;i<=32;++i)frame("burst",i,{-1023.+8.*i,95,8},false);
        frame("jump",0,{256,150,256});
    }
    return 0;
}
int main(int argc,char **argv) try {
    if(argc==2 && std::string_view(argv[1])=="--stream")return moving();
    if(argc==2 && std::string_view(argv[1])=="--forest") {
        std::cout<<"sample,prepare_ms,bytes,checksum\n";
        for(int i=0;i<4;++i) {
            auto start=Clock::now();
            forest::Library models;
            auto elapsed=us(start);
            records::View bytes{reinterpret_cast<const uint8_t *>(models.words.data()),
                                std::span(models.words).size_bytes()};
            std::cout<<i<<','<<elapsed/1000<<','<<bytes.size()<<','<<records::checksum(bytes)<<'\n';
        }
        return 0;
    }
    if(argc>1) {
        if(argc>3 || std::string_view(argv[1])!="--riverlands")
            throw std::invalid_argument("usage: terrain_view_bench [--stream | --forest | --riverlands [new packet file]]");
        return riverlands(argc==3?argv[2]:nullptr);
    }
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
} catch(const std::exception &e) {std::cerr<<e.what()<<'\n';return 1;}
