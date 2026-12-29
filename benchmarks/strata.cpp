#include "allocation_meter.hpp"
#include "../examples/strata_site.hpp"
#include "../examples/basin_site.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <random>

namespace {
using namespace spatial;
using Clock=std::chrono::steady_clock;
void check(bool ok) {
    if(!ok)throw std::runtime_error("inconsistent strata benchmark");
}

// Read each result outside the timer. Allocation columns give maxima per
// batch and exclude the input, result checking and the timer's own output.
struct Run {
    int width;
    size_t count;
    template<class Op,class Read>
    void time(const char *label,Op op,Read read) const {
        std::array<double,9> us;
        size_t peak=0,held=0,calls=0;
        double checksum=0;
        for(double &t:us) {
            size_t before=allocation::peak=allocation::live,prevCalls=allocation::calls;
            auto start=Clock::now();
            auto result=op();
            t=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
            peak=std::max(peak,allocation::peak-before);
            if(allocation::live>before)held=std::max(held,allocation::live-before);
            calls=std::max(calls,allocation::calls-prevCalls);
            checksum+=read(result);
        }
        std::sort(us.begin(),us.end());
        std::cout<<label<<','<<width<<','<<count<<','<<us.size()<<','<<held<<','<<peak<<','
                 <<calls<<','<<us[4]<<','<<us[8]<<','<<checksum<<'\n';
    }
    template<class Op>
    void time(const char *label,Op op) const {time(label,op,[](double sum){return sum;});}
};

// Bounded resampling control. One byte per cubic cell. Coordinates supplied
// to this benchmark are known to be inside this particular dense box.
struct Dense {
    Vec base;
    unsigned scale,nx,ny,nz;
    std::vector<Rock> cells;
    Dense(const Strata &s,Box region,unsigned mult):base(region.lo),scale(mult) {
        Vec size=(region.hi-base)*scale;
        nx=unsigned(size.x);ny=unsigned(size.y);nz=unsigned(size.z);
        cells.resize(size_t(nx)*ny*nz);
        for(unsigned z=0;z<nz;++z)for(unsigned x=0;x<nx;++x) {
            auto c=*s.column(base.x+(x+.5)/scale,base.z+(z+.5)/scale);
            for(unsigned y=0;y<ny;++y) {
                double level=base.y+(y+.5)/scale;
                cells[y+ny*(x+nx*z)]=level<c.ground?c.base:
                    level>=c.soffit && level<c.crest?c.cap:Rock::air;
            }
        }
    }
    Rock sample(Vec p) const {
        auto offset=(p-base)*scale;
        return cells[unsigned(offset.y)+ny*(unsigned(offset.x)+nx*unsigned(offset.z))];
    }
    double top(Vec p) const {
        auto offset=(p-base)*scale;
        unsigned index=ny*(unsigned(offset.x)+nx*unsigned(offset.z));
        for(unsigned y=ny;y>0;--y)if(Geology::solid(cells[index+y-1]))return base.y+y/double(scale);
        return base.y;
    }
    double solid() const {
        return double(std::count_if(cells.begin(),cells.end(),Geology::solid))/(scale*scale*scale);
    }
};

void points(const Geology &geo,const Strata &s) {
    Box box=s.bounds();
    box.hi.y=std::ceil(box.hi.y);
    std::mt19937 rng(3701);
    auto pick=[&] {return rng()/4294967296.;};
    std::vector<Vec> probes(65536);
    for(auto &p:probes)
        p={std::lerp(box.lo.x,box.hi.x,pick()),std::lerp(box.lo.y,box.hi.y,pick()),
           std::lerp(box.lo.z,box.hi.z,pick())};
    auto read=[&](auto query) {
        size_t sum=0;
        for(Vec p:probes)sum+=unsigned(query(p));
        return sum;
    };
    auto width=geo.extent();
    Run query{width,probes.size()};
    query.time("point_GEO2",[&]{return read([&](Vec p){return s.sample(p);});});
    query.time("point_GEO1",[&]{return read([&](Vec p) {
        return geo.sample(int(std::floor(p.x)),int(std::floor(p.y)),int(std::floor(p.z)));
    });});
    if(width!=4000)return;
    std::cout<<"# region_height_m="<<box.hi.y-box.lo.y<<",solid_m3="
             <<Strata::total(s.retained()).volume<<"\n";
    for(unsigned mult:{1,2,4}) {
        Dense d(s,box,mult);
        Run{width,d.cells.size()}.time("resample",[&]{return Dense(s,box,mult);},
            [](const Dense &v){return v.solid();});
        query.time("point_dense",[&]{return read([&](Vec p){return d.sample(p);});});
        unsigned occupancyErrors=0,materialErrors=0;
        double worst=0,squares=0;
        for(Vec p:probes) {
            Rock a=s.sample(p),b=d.sample(p);
            check(a!=Rock::unknown);
            occupancyErrors+=Geology::solid(a)!=Geology::solid(b);
            materialErrors+=a!=b;
            double dy=d.top(p)-s.column(p.x,p.z)->height();
            worst=std::max(worst,std::abs(dy));
            squares+=dy*dy;
        }
        std::cout<<"# pitch_m="<<1./mult<<",solid_m3="<<d.solid()
                 <<",solid_air_disagreements="<<occupancyErrors
                 <<",all_disagreements="<<materialErrors<<",max_top_m="<<worst
                 <<",rms_top_m="<<std::sqrt(squares/probes.size())<<'\n';
    }
}

Obstacles derived(const Strata &s) {
    Scene scene;
    auto faces=s.surface();
    scene.items.reserve(faces.size());
    for(auto &f:faces)scene.items.push_back({unsigned(scene.items.size()+1),f.triangle,1});
    return Obstacles(scene);
}
void crossings(const Strata &s) {
    Run one{4000,1};
    one.time("extract",[&]{return s.surface();},[](auto &faces){return faces.size();});
    one.time("extract_index",[&]{return derived(s);},[](auto &index){return index.storageBytes();});
    Obstacles index=derived(s);
    // Start near the ground. Include rays pointing uphill and out of
    // the chart, where both paths may legitimately miss.
    std::mt19937 rng(214);
    auto pick=[&] {return rng()/2147483648.-1;};
    for(double reach:{6.,60.}) {
        std::vector<std::pair<Vec,Vec>> rays(reach==6?2048:256);
        for(auto &[p,d]:rays) {
            double x=-96+31*pick(),z=576+31*pick();
            p={x,s.column(x,z)->ground+1.6,z};
            d={pick(),pick(),pick()};
        }
        auto direct=[&](Vec p,Vec d) {
            auto h=s.first(p,d,reach);
            return h?h->metres:-1.;
        };
        auto indexed=[&](Vec p,Vec d) {return index.distance(p,d,reach).value_or(-1);};
        auto batch=[&](auto f) {
            double sum=0;
            for(auto &[p,d]:rays)sum+=f(p,d);
            return sum;
        };
        Run run{4000,rays.size()};
        run.time("pick_GEO2",[&]{return batch(direct);});
        run.time("distance_index",[&]{return batch(indexed);});
        unsigned hits=0;
        for(auto &[p,d]:rays) {
            auto m=direct(p,d);
            check(std::abs(m-indexed(p,d))<1.e-8);
            hits+=m>=0;
        }
        std::cout<<"# reach_m="<<reach<<",hits="<<hits<<"\n";
    }
}
void site(int width) {
    Geology geo(width);
    Strata s(formations::causeway(geo));
    Run one{width,1};
    one.time("generate_validate",[&]{return Strata(formations::causeway(geo));},
             [](auto &model){return model.storageBytes();});
    std::cout<<"# nodes="<<s.layout().nodes.size()<<",provider_bytes="<<s.storageBytes()
             <<",checkpoint_bytes="<<s.checkpoint().size()<<"\n";
    points(geo,s);
    if(width!=4000)return;
    crossings(s);
    one.time("ledger",[&]{return Strata::total(s.retained()).volume;});
    unsigned i=0;
    for(auto &k:s.layout().nodes) {
        if(k.soffit-k.ground>2 && k.crest-k.soffit>1)break;
        ++i;
    }
    auto roundtrip=[&] {
        check(s.dig(s.revision(),i,Strata::ceiling,.25));
        check(s.replace(s.revision()));
    };
    for(unsigned j=0;j<Journal::capacity;++j)roundtrip();
    Run{width,128}.time("edit_undo",[&] {
        for(unsigned j=0;j<128;++j)roundtrip();
        return s.revision();
    });
    for(auto part:{Strata::floor,Strata::ceiling,Strata::top})check(s.dig(s.revision(),i,part,.25));
    one.time("checkpoint",[&]{return s.checkpoint();},[](auto &bytes){return bytes.size();});
    auto saved=s.checkpoint();
    one.time("regenerate_restore",[&]{return Strata::restore(formations::causeway(geo),saved);},
        [&](const Strata &copy) {
            check(copy.checkpoint()==saved);
            return Strata::total(copy.stock()).volume;
        });
    std::cout<<"# edited_bytes="<<s.storageBytes()<<",checkpoint_bytes="<<saved.size()
             <<",stock_m3="<<Strata::total(s.stock()).volume<<"\n";
}
void basin(int width) {
    using formations::BasinSite;
    Geology geo(width);
    BasinSite s(geo);
    Run one{width,1};
    auto bytes=[](const BasinSite &model) {
        return model.regions[0].storageBytes()+model.regions[1].storageBytes();
    };
    one.time("paired_generate",[&]{return BasinSite(geo);},bytes);
    one.time("pocket",[&]{return s.regions[1].pocket(-96,709).value().volume;});
    std::cout<<"# provider_bytes="<<bytes(s)<<",checkpoint_bytes="<<s.checkpoint().size()<<"\n";
    std::vector<Vec> points(65536);
    std::mt19937 rng(214);
    auto draw=[&]{return rng()/4294967296.;};
    for(auto &p:points)p={-160+128*draw(),-18+50*draw(),608+128*draw()};
    Run{width,points.size()}.time("sample",[&]{
        unsigned sum=0;
        for(auto p:points)sum+=unsigned(s.sample(p));
        return sum;
    });
    if(width!=4000)return;
    auto ledger=[&]{
        return Strata::total(s.retained(0)).volume+Strata::total(s.retained(1)).volume;
    };
    double initial=ledger();
    auto &a=s.regions[0];
    auto &l=a.layout();
    auto k=unsigned(std::find(l.x.begin(),l.x.end(),-96.)-l.x.begin()+
                    (std::find(l.z.begin(),l.z.end(),666.)-l.z.begin())*l.x.size());
    auto edit=[&]{check(a.dig(a.revision(),k,Strata::floor) && a.replace(a.revision()));};
    for(unsigned j=0;j<Journal::capacity;++j)edit();
    Run{width,128}.time("edit_undo",[&]{
        for(unsigned j=0;j<128;++j)edit();
        return a.revision();
    });
    check(a.dig(a.revision(),k,Strata::floor));
    Vec west{-103,2,672};
    // Time the first payout independently from the immutable cached receipt.
    one.time("cut_measure_restore",[&]{
        check(s.toggle(west,{}));
        double volume=0;
        for(auto &region:s.regions)volume+=Strata::total(s.passage.removed(region,true)).volume;
        check(s.toggle(west,{}));
        return volume;
    });
    check(s.toggle(west,{}));
    one.time("paired_ledger",ledger);
    auto saved=s.checkpoint();
    formations::BasinRead reader(s);
    auto cycle=[&](unsigned side) {
        reader.admit(geo,side);
        size_t bytes=reader.decodedBytes();
        reader.retire(side);
        return bytes;
    };
    one.time("admit_A_retire",[&]{return cycle(0);});
    reader.admit(geo,0);
    one.time("admit_B_retire_with_A",[&]{return cycle(1);});
    one.time("checkpoint",[&]{return s.checkpoint();},[](auto &data){return data.size();});
    one.time("regenerate_restore",[&]{return BasinSite::restore(geo,saved,true);},
             [&](auto &copy){check(copy.checkpoint()==saved);return copy.receipt().volume;});
    double residual=initial-ledger()-s.receipt().volume-Strata::total(a.stock()).volume;
    check(std::abs(residual)<1.e-7);
    std::cout<<"# baseline_m3="<<initial<<",edited_bytes="<<bytes(s)<<",checkpoint_bytes="<<saved.size()
             <<",balance_m3="<<residual<<"\n";
}
} // namespace

int main(int argc,char **argv) {
    std::cout<<std::setprecision(12)
             <<"work,width_m,batch,repeats,max_live_growth_B,max_peak_growth_B,max_allocations,"
               "median_batch_us,max_batch_us,checksum\n";
    bool paired=argc==2 && std::string_view(argv[1])=="--basin";
    if(!paired && argc!=1)return 2;
    for(int width:{4000,16000,64000})(paired?basin:site)(width);
}
