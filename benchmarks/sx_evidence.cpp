#include "sx_evidence.hpp"
#include "watershed.hpp"
#include <chrono>
#include <iostream>
#include <string_view>
#include <bit>

namespace {
using namespace sx;
using Clock=std::chrono::steady_clock;
double elapsed(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
void water() {
    using W=formations::Watershed;
    const char *modes[]={"scatter","rows","retained"};
    std::cout<<"seed,repeat,mode,phase,tick_us,wet,edges,changed_sweeps,storage_B,crossing_kg,save_bytes\n";
    for(unsigned seed:{3701,7793,9187}) {
        Geology g(4000,384,3701,seed,true);
        formations::Landscape land(g,true,true,formations::Landscape::Recipe::incised);
        std::array<save::Bytes,5> baseline;
        for(int rep=0;rep<3;++rep)for(int j=0;j<3;++j) {
            int mode=(j+rep)%3;
            W w(land,W::Layout::regions,W::Frontier(mode));
            for(int phase=1;phase<=5;++phase) {
                if(phase==1)w.feeding=true;
                if(phase==3)for(int k:w.trench)records::valid(w.change(k,-4));
                if(phase==4)w.feeding=false;
                if(phase==5)w.recover();
                double gross=0;
                int changed=0;
                auto before=w.wetMask();
                auto start=Clock::now();
                for(int i=0;i<4800;++i){
                    for(int tick=0;tick<6;++tick)w.advance();
                    gross+=w.last.acrossKg;
                    changed+=before!=w.wetMask();
                    before=w.wetMask();
                }
                double cost=elapsed(start)/28800;
                auto record=w.checkpoint();
                if(!rep && !j)baseline[phase-1]=record;
                else records::valid(baseline[phase-1]==record);
                std::cout<<seed<<','<<rep<<','<<modes[mode]<<','<<phase<<','<<cost<<','<<w.wetCount()
                         <<','<<w.last.edges<<','<<changed<<','<<w.storageBytes()<<','<<gross<<','<<record.size()<<'\n';
            }
        }
    }
}

enum class Policy {direct,eager,dirty,journal,hot};
const char *names[]={"direct","eager","dirty","journal","hot"};
// One excavated local parcel and fifteen remote read supports. Aliasing
// requests in the four-slot case force replacement under memory pressure.
struct Case {int edits,reads,capacity;bool remote;};
struct Entry {
    int id=-1;
    std::optional<Slot> slot;
};
std::vector<Proof> trial(Policy policy,Case c,int rep) {
    Geology g;
    EvidenceLine line;
    int z=int(g.ore().z);
    auto patch=[&](int id){return Patch{8*id,53,z};};
    std::vector<Entry> entries(c.capacity);
    int builds=0,evicted=0,hits=0;
    auto query=[&](int id) {
        if(policy==Policy::direct){++builds;return prepare(g,patch(id));}
        auto &e=entries[id%c.capacity];
        if(e.id!=id) {
            if(e.id!=-1)++evicted;
            e.slot.emplace(Geology::terrain,patch(id).bounds());
            e.id=id;
        }
        if(auto cached=e.slot->lookup(line,g.journal())){++hits;return *cached;}
        ++builds;
        auto ticket=e.slot->request(line,g.journal());
        return *e.slot->publish(ticket,line,g.journal(),prepare(g,patch(id)));
    };
    constexpr int rounds=512;
    std::vector<double> latencies;
    latencies.reserve(rounds);
    std::vector<Proof> observed;
    observed.reserve(rounds*c.reads);
    int edits=0;
    auto start=Clock::now();
    for(int i=0;i<rounds;++i) {
        for(int j=0;j<c.edits;++j) {
            int x=c.remote?-32:0,y=c.remote?-200:53;
            records::valid(edits++%2?g.replace(x,y,z):g.dig(x,y,z));
            if(policy==Policy::eager || policy==Policy::dirty) {
                // Advance even clean stamps while history is still available.
                for(auto &e:entries)if(e.slot && !e.slot->lookup(line,g.journal()) &&
                    policy==Policy::eager)query(e.id);
                if(policy==Policy::eager && !entries[0].slot && !c.remote)query(0);
            }
        }
        if(policy==Policy::hot)query(0); // coalesce once before the read burst
        int id=c.capacity==4?i%16:0;
        auto before=Clock::now();
        auto first=query(id);
        latencies.push_back(elapsed(before));
        observed.push_back(first);
        for(int j=1;j<c.reads;++j)observed.push_back(query((id+j)%16));
    }
    double total=elapsed(start);
    uint64_t checksum=0;
    for(auto v:observed)
        checksum=std::rotl(checksum,7)+v.known+std::rotl(v.solid,13)+std::rotl(v.copper,29);
    std::sort(latencies.begin(),latencies.end());
    auto pct=[&](int rank){return latencies[(rounds*rank-1)/100];};
    std::cout<<names[int(policy)]<<','<<rep<<','<<c.edits<<','<<c.reads<<','<<c.remote<<','<<c.capacity
             <<','<<total/rounds<<','<<builds<<','<<hits<<','<<evicted<<','<<pct(50)<<','<<pct(95)
             <<','<<pct(99)<<','<<latencies.back()<<','<<entries.capacity()*sizeof(Entry)<<','<<checksum<<'\n';
    return observed;
}
void cache() {
    std::cout<<"policy,repeat,edits,reads,remote,slots,round_us,builds,hits,evictions,first_p50_us,first_p95_us,first_p99_us,first_max_us,slot_bytes,checksum\n";
    for(auto c:{Case{0,32,16,false},Case{1,1,16,false},Case{1,32,16,false},
                Case{8,1,16,false},Case{40,1,16,false},Case{8,4,16,true},
                Case{40,4,16,true},Case{1,8,4,false},Case{0,8,4,false}}) {
        std::optional<std::vector<Proof>> control;
        for(int rep=0;rep<5;++rep)for(int j=0;j<5;++j) {
            auto value=trial(Policy((j+rep)%5),c,rep);
            if(!control)control=value;
            records::valid(*control==value);
        }
    }
}
}
int main(int argc,char **argv) {
    if(argc==2 && std::string_view(argv[1])=="water")water();
    else cache();
}
