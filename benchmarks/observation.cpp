#include "observation.hpp"
#include "geology.hpp"
#include <algorithm>
#include <bit>
#include <iomanip>
#include <iostream>

namespace {
using namespace spatial::examples::observation;
constexpr int steps=128;
struct Case {
    const char *name;
    unsigned readers,perSource;
    enum Layout { same,overlap,disjoint,sparse,quiet,travel,gap } layout;
};
struct Trial {
    Stats work;
    Publisher::Storage storage;
    size_t population{},sources{},writes{};
    double setupUs{},inputUs{},publicationUs{},deliveryUs{},coldUs{},burstUs{},resumeUs{};
    std::vector<double> ticks;
    Version digest{};
};
Cell centre(Case c,unsigned i,int tick) {
    switch(c.layout) {
    case Case::disjoint: return {int(i%8)*8-28,int(i/8)*8-28};
    case Case::overlap: return {int(i%3)-1,int(i/3%3)-1};
    case Case::travel: return {int((i+tick/8)%3)-1+(tick>=48 && tick<88?32:0),0};
    default: return {0,0};
    }
}
const char *name(Mode mode) {
    return mode==Mode::direct?"direct":mode==Mode::dirty?"dirty":
           mode==Mode::regional?"regional":"vector";
}
void check(bool yes) {
    if(!yes) throw std::runtime_error("publication mismatch");
}
Trial run(Case c,Mode mode) {
    Trial t;
    auto start=Clock::now();
    std::set<Cell> occupied;
    for(int tick:{1,64}) for(unsigned i=0;i<c.readers;++i) {
        auto [cx,cz]=centre(c,i,tick);
        for(int z=-2;z<=2;++z) for(int x=-2;x<=2;++x)
            if(c.layout!=Case::sparse || x==z) occupied.insert({cx+x,cz+z});
    }
    spatial::Geology land;
    Sources world;
    Page records;
    for(auto [x,z]:occupied) {
        auto y=land.surface(x*16+8,z*16+8);
        for(unsigned i=0;i<c.perSource;++i) {
            Record r{records.size()+1,1,x*16.+1+2*(i%8),y+1.,z*16.+1+2*(i/8),i%7+1};
            records.push_back(r);
            world.put(r);
        }
    }
    t.sources=occupied.size();
    t.population=world.size();
    Publisher p(world,mode,c.readers);
    std::vector<std::optional<View>> requests(c.readers);
    t.ticks.reserve(steps);
    t.setupUs=elapsed(start);
    for(int tick=1;tick<=steps;++tick) {
        for(unsigned i=0;i<c.readers;++i) {
            bool sample=c.layout!=Case::gap || tick<57 || tick>64;
            if(c.layout==Case::travel && tick<steps && (i+tick)%(tick<64?4:2)) sample=false;
            if(sample) requests[i]=View{centre(c,i,tick),c.layout!=Case::travel || (i+tick/19)%3!=1};
            else requests[i].reset();
        }
        auto input=Clock::now();
        if(tick>1 && c.layout!=Case::quiet) {
            bool burst=tick==32 || tick==96;
            size_t count=burst?records.size():c.layout==Case::disjoint?c.readers:1;
            for(size_t j=0;j<count;++j) {
                size_t index=burst?j:(tick*37+j*records.size()/count)%records.size();
                auto &r=records[index];
                ++r.revision;
                r.y+=.125;
                if(c.layout==Case::travel && j==0) {
                    // Migrate through a seam, then change occupant on alternate passes.
                    r.x+=16;
                    if(!(tick%9)) {
                        world.remove(r.id);
                        r.id=records.size()+tick;
                    }
                }
                world.put(r);
            }
            t.writes+=count;
        }
        double inputUs=elapsed(input);
        auto issuing=Clock::now();
        p.publish(requests,t.work);
        double publishUs=elapsed(issuing);
        if(tick==96) t.storage=p.storage();
        auto delivery=Clock::now();
        for(unsigned i=0;i<c.readers;++i) {
            if(c.layout==Case::travel && i%8==0 && tick%7 && tick<steps) continue;
            if(auto offer=p.pending(i)) check(p.deliver(i,offer,t.work));
        }
        double deliverUs=elapsed(delivery);
        t.inputUs+=inputUs;
        t.publicationUs+=publishUs;
        t.deliveryUs+=deliverUs;
        double cost=publishUs+deliverUs;
        t.ticks.push_back(cost);
        if(tick==1) t.coldUs=cost;
        if(tick==32) t.burstUs=cost;
        if(tick==65) t.resumeUs=cost;
        // Outside timers. Consume every applied transform in order, including
        // the previous view while a delayed offer is outstanding.
        for(unsigned i=0;i<c.readers;++i) {
            auto append=[&](Version v){t.digest=(t.digest^v)*1099511628211ULL;};
            append(p.confirmed(i));
            if(auto view=p.view(i)) {
                append(view->centre.x); append(view->centre.z); append(view->appearance);
            }
            for(auto &page:p.pages(i)) {
                append(page.size());
                for(auto &r:page) {
                    append(r.id); append(r.revision); append(r.appearance);
                    append(std::bit_cast<Version>(r.x));
                    append(std::bit_cast<Version>(r.y));
                    append(std::bit_cast<Version>(r.z));
                }
            }
        }
    }
    for(unsigned i=0;i<c.readers;++i) check(p.confirmed(i) && !p.pending(i));
    if(c.layout==Case::gap && mode==Mode::vector) check(t.work.recoveries==c.readers);
    if(c.layout==Case::travel) check(t.work.blocked);
    return t;
}
void emit(Case c,Mode m,int repeat,Trial &t) {
    auto &w=t.work;
    auto &b=t.storage;
    std::sort(t.ticks.begin(),t.ticks.end());
    auto percentile=[&](int k){return t.ticks[(steps*k+99)/100-1];};
    std::cout<<c.name<<','<<name(m)<<','<<repeat<<','<<steps<<','<<c.readers<<','<<t.sources<<','
        <<t.population<<','<<t.writes<<','<<w.selections<<','<<w.slots<<','<<w.plans<<','
        <<w.projected<<','<<w.recoveries<<','<<w.blocked<<','<<w.quiet<<','<<w.delivered<<','<<w.copied<<','
        <<t.digest<<','<<b.history<<','<<b.prepared<<','<<b.pending<<','<<b.readers<<','
        <<t.setupUs<<','<<t.inputUs/steps<<','<<w.regionalUs/steps<<','<<w.reconcileUs/steps<<','
        <<w.sourceUs/steps<<','<<w.payloadUs/steps<<','<<t.publicationUs/steps<<','<<t.deliveryUs/steps<<','
        <<(t.publicationUs+t.deliveryUs)/steps<<','<<percentile(50)<<','<<percentile(95)<<','
        <<percentile(99)<<','<<t.ticks.back()<<','<<t.coldUs<<','<<t.burstUs<<','<<t.resumeUs<<'\n';
}
}
int main() {
    std::cout<<std::setprecision(10)
        <<"case,mode,repeat,steps,readers,sources,records,writes,selections,slots,plans,projected,"
          "recoveries,blocked,quiet,delivered,copied,digest,history_B,prepared_B,pending_B,readers_B,"
          "setup_us,input_us,select_us,reconcile_us,prepare_us,offer_us,publish_us,delivery_us,"
          "mean_us,median_us,p95_us,p99_us,max_us,cold_us,tick32_us,tick65_us\n";
    constexpr Case cases[]={{"one",1,32,Case::same},{"crowd",64,32,Case::same},
        {"overlap",64,32,Case::overlap},{"disjoint",64,8,Case::disjoint},
        {"sparse",64,2,Case::sparse},{"quiet",64,32,Case::quiet},
        {"travel",64,32,Case::travel},{"gap",64,32,Case::gap}};
    constexpr Mode policies[]={Mode::direct,Mode::dirty,Mode::regional,Mode::vector};
    for(auto c:cases) {
        auto reference=run(c,Mode::direct);
        for(int repeat=1;repeat<=3;++repeat) for(int i=0;i<4;++i) {
            auto m=policies[(i+repeat-1)%4];
            auto t=run(c,m);
            check(t.digest==reference.digest && t.work.delivered==reference.work.delivered);
            emit(c,m,repeat,t);
        }
    }
}
