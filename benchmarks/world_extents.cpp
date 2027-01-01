// WS1 control. No allocation or scan of a hypothetical full-size atlas.
#include "geology.hpp"
#ifdef WS1_TERRAIN
#include "terrain.hpp"
#include "forest.hpp"
#endif
#include <algorithm>
#include <chrono>
#include <iostream>
#include <source_location>

namespace {
using namespace spatial;
using Clock=std::chrono::steady_clock;
using Patch=std::array<Rock,4096>;
constexpr unsigned seeds[]={3701,7793,9187};
constexpr int widths[]={1000,2000,4000,8000,20000,32000,64000};
constexpr int samples=100;
void check(bool pass,std::source_location l=std::source_location::current()) {
    if(!pass)throw std::runtime_error("WS1 check at line "+std::to_string(l.line()));
}
template<class Op> bool accepts(Op op) {
    try {op();return true;} catch(const std::invalid_argument &) {return false;}
}
struct Series {
    std::vector<double> values;
    template<class Op> void time(Op op) {
        auto begin=Clock::now();
        op();
        auto end=Clock::now();
        values.push_back(std::chrono::duration<double,std::micro>(end-begin).count());
    }
    void report(const char *name,const Geology &g,size_t units,size_t payload=0) {
        std::sort(values.begin(),values.end());
        auto n=values.size();
        auto p=[&](size_t k){return values[(n*k+99)/100-1];};
        std::cout<<name<<','<<g.extent()<<','<<g.seed()<<','<<g.regionSeed()<<','<<units<<','
                 <<g.count()<<','<<g.storageBytes()<<','<<g.checkpoint().size()<<','<<payload<<','
                 <<n<<','<<p(50)<<','<<p(95)<<','<<p(99)<<','<<values.back()<<'\n';
    }
};

// Independent point-by-point traversal for the bulk layout. Ground truth
// for the deep controls below is the specified intact granite at -220 m.
Patch reference(const Geology &g) {
    Patch result;
    for(int i=0;i<4096;++i)result[i]=g.sample(i%16-8,56+i/16%16,i/256-8);
    return result;
}
void boundaries(Geology &g) {
    auto h=g.extent()/2;
    auto before=g.checkpoint();
    for(int a:{-h-1,-h,h-1,h})for(int b:{-h-1,-h,h-1,h}) {
        bool inside=a>=-h && a<h && b>=-h && b<h;
        check(g.sample(a,-384,b)==(inside?Rock::granite:Rock::unknown));
        check(g.sample(a,-385,b)==Rock::unknown);
        if(!inside)check(!g.dig(a,-220,b));
    }
    std::array<Rock,2> edge;
    g.fill(h-1,-220,-h,2,1,1,edge);
    check(edge[0]==Rock::granite && edge[1]==Rock::unknown);
    check(!accepts([&]{g.fragments(h-1,-220,-h,2,1,1);}));
    check(g.checkpoint()==before);
}
void probe(int width,unsigned seed,const Patch &control) {
    Geology g(width,384,seed);
    boundaries(g);
    auto cold=g.checkpoint();
    Series construct,bulk,retained,trip,dig,restore;
    size_t bytes=g.storageBytes();
    Patch patch;
    std::array<Geology::Column,256> columns;
    for(int i=0;i<256;++i)columns[i]=g.column(i%16-8,i/16-8);
    check(reference(g)==control);
    for(int k=0;k<samples;++k) {
        construct.time([&] {
            for(int i=0;i<128;++i) {
                Geology copy(width,384,seed);
                check(copy.storageBytes()==bytes);
            }
        });
        bulk.time([&]{g.fill(-8,56,-8,16,16,16,patch);});
        check(patch==control);
        retained.time([&]{
            for(int i=0;i<4096;++i)patch[i]=g.sample(columns[i%16+i/256*16],56+i/16%16);
        });
        check(patch==control);
    }
    // A longer trip deliberately visits more positions as extent increases.
    std::int64_t sum=0;
    for(int k=0;k<8;++k) {
        std::int64_t current=0;
        trip.time([&] {
            for(int x=-width/2;x<width/2;++x)current+=g.surface(x,x);
        });
        if(k)check(current==sum);
        sum=current;
    }
    check(sum>0 && g.checkpoint()==cold);
    construct.report("construct_128",g,128);
    bulk.report("fill_16cubed",g,4096,sizeof(patch));
    retained.report("retained_16cubed",g,4096,sizeof(columns)+sizeof(patch));
    trip.report("diagonal",g,width);
    // Fresh edit owner for each pass. A repeated edit is refused and
    // the retained column must see the new occupancy after transfer.
    for(int k=0;k<samples;++k) {
        Geology current(width,384,seed);
        dig.time([&]{check(current.dig(0,-220,0));});
        check(!current.dig(0,-220,0) && current.sample(columns[136],-220)==Rock::air);
        auto saved=current.checkpoint();
        restore.time([&]{g=Geology::restore(saved);});
        check(g.checkpoint()==saved && g.count()==1 && g.parcelKind(0,-220,0)==Rock::granite);
        check(g.inventory().volume==1 && g.inventory().mass==2710);
        check(current.replace(0,-220,0) && current.inventory().volume==0 &&
              current.inventory().mass==0 && current.sample(columns[136],-220)==Rock::granite);
    }
    dig.report("dig_1",g,1);
    restore.report("restore_1",g,1);
}

// Same logical extent, increasing remote edits. Compare addresses that
// share the x search interval with the query to those outside that interval.
void pressure(int x,int count) {
    Geology g;
    for(int i=0;i<count;++i)check(g.dig(x,-220,128+i));
    check(g.count()==size_t(count) && g.inventory().mass==count*2710.);
    auto before=g.checkpoint();
    Patch patch;
    Series bulk;
    for(int k=0;k<samples;++k) {
        bulk.time([&]{
            for(int i=0;i<32;++i)g.fill(-8,-224,-8,16,16,16,patch);
        });
        check(std::ranges::all_of(patch,[](Rock r){return r==Rock::granite;}));
    }
    check(g.checkpoint()==before);
    bulk.report(x?"deep_other_x_32":"deep_same_x_32",g,4096*32,sizeof(patch));
}

void admission() {
    std::cerr<<"width_m,depth_m,geology_seed,region_seed,riverlands_provider,game_atlas\n";
    auto trial=[](int w,int depth,unsigned seed,unsigned region) {
        auto regionOK=accepts([&]{Geology g(w,depth,seed,region,true,Geology::Layout::riverlands);});
        check(regionOK==(w==4000 && depth==384 && seed==3701 && region!=0));
        std::cerr<<w<<','<<depth<<','<<seed<<','<<region<<','<<regionOK<<',';
#ifdef WS1_TERRAIN
        // On a rejected width try the actual atlas gate independently
        // with the generic provider. Never forge a regional descriptor.
        if(w!=4000) {
            auto admitted=accepts([&]{clearing::Terrain::atlas(Geology(w,depth,seed));});
            check(!admitted);
            std::cerr<<"generic_rejected";
        } else if(regionOK) {
            Geology g(w,depth,seed,region,true,Geology::Layout::riverlands);
            std::vector<std::uint32_t> atlas;
            Series build;
            build.time([&]{atlas=clearing::Terrain::atlas(g);});
            check(atlas.size()==2004002);
            build.report("survey_atlas",g,atlas.size()/2,atlas.size()*sizeof(atlas[0]));
            std::cerr<<"regional_accepted";
        } else std::cerr<<"no_provider";
#else
        std::cerr<<"unbuilt";
#endif
        std::cerr<<'\n';
    };
    for(auto region:seeds)for(auto width:widths)trial(width,384,3701,region);
    trial(4000,128,3701,3701);
    trial(4000,384,7793,3701);
    trial(4000,384,3701,0);
    for(auto w:{998,1001,64002,128000})check(!accepts([&]{Geology g(w,384);}));
    for(auto depth:{127,128,4096,4097})
        check(accepts([&]{Geology g(1000,depth);})==(depth==128 || depth==4096));
}
#ifdef WS1_TERRAIN
void population(unsigned region) {
    using namespace clearing;
    std::unique_ptr<Terrain> terrain;
    Series prepared,forestStart,publish;
    prepared.time([&] {
        terrain=std::make_unique<Terrain>();
        terrain->populate(true,true,region,true,Uplands::Recipe::wild,Geology::Layout::riverlands);
    });
    auto &g=terrain->world();
    check(g.extent()==4000 && g.regionSeed()==region && g.riverlands());
    auto before=g.checkpoint();
    std::shared_ptr<const forest::Stand> stand;
    forestStart.time([&]{stand=terrain->stand();});
    check(stand && stand==terrain->stand() && !stand->trees.empty());
    std::vector<forest::Word> words;
    for(int i=0;i<16;++i) {
        std::vector<forest::Word> next;
        publish.time([&]{next=stand->publish();});
        if(i)check(next==words);
        words.swap(next);
    }
    check(g.checkpoint()==before && !words.empty());
    prepared.report("terrain_start",g,1);
    forestStart.report("stand_start",g,stand->trees.size(),stand->trees.size()*sizeof(forest::Instance));
    publish.report("stand_publish",g,stand->trees.size(),words.size()*sizeof(words[0]));
}
#endif
}
int main() try {
    std::cout<<"operation,width_m,geology_seed,region_seed,units,edits,provider_bytes,checkpoint_bytes,"
                "payload_bytes,n,p50_us,p95_us,p99_us,max_us\n";
    for(auto seed:seeds) {
        auto control=reference(Geology(4000,384,seed));
        for(auto width:widths)probe(width,seed,control);
    }
    for(auto count:{0,64,512,1024})for(auto x:{0,1024})pressure(x,count);
    admission();
#ifdef WS1_TERRAIN
    Series library;
    size_t entries=0;
    library.time([&]{entries=clearing::forest::library().words.size();});
    library.report("stand_library",Geology(),entries,entries*sizeof(clearing::forest::Word));
    for(auto region:seeds)population(region);
#endif
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
