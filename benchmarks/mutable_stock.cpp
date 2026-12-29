#include "../examples/terrain_receipts.hpp"
#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>

// Same single-threaded allocation convention as terrain_storage. Track
// ordinary C++ requests including shared control blocks and journal copies.
// No allocator metadata, aligned allocations or stack space.
namespace meter {
struct alignas(std::max_align_t) Entry {size_t bytes;};
size_t live{},peak{},calls{};
}
void *operator new(size_t n) {
    using namespace meter;
    if(n>SIZE_MAX-sizeof(Entry)) throw std::bad_alloc();
    auto p=static_cast<Entry *>(std::malloc(n+sizeof(Entry)));
    if(!p) throw std::bad_alloc();
    p->bytes=n;
    live+=n;
    peak=std::max(peak,live);
    ++calls;
    return p+1;
}
void operator delete(void *p) noexcept {
    if(!p) return;
    auto h=static_cast<meter::Entry *>(p)-1;
    meter::live-=h->bytes;
    std::free(h);
}
void operator delete(void *p,size_t) noexcept {::operator delete(p);}

namespace {
using namespace terrain_trial;
using Clock=std::chrono::steady_clock;
constexpr int repeats=21;
constexpr int cycles=16;
struct Series {
    std::array<double,repeats> us{};
    size_t samples{},calls{},peak{},retained{},tracked{},wire{};
    void run(auto op) {
        auto initial=meter::live,startCalls=meter::calls;
        meter::peak=initial;
        auto start=Clock::now();
        op();
        us[samples++]=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
        calls=std::max(calls,meter::calls-startCalls);
        peak=std::max(peak,meter::peak-initial);
    }
    void footprint(const auto &s,size_t initial) {
        retained=std::max(retained,meter::live-initial+sizeof(s));
        tracked=std::max(tracked,s.storageBytes());
    }
    void print(const char *owner,const char *phase,int count,int active,int operations) {
        if(!samples)return;
        valid(samples==repeats);
        std::sort(us.begin(),us.end());
        auto pct=[&](size_t p){return us[(p*samples+99)/100-1];};
        double mean=0;
        for(double v:us)mean+=v/samples;
        std::cout<<owner<<','<<count<<','<<active<<','<<phase<<','<<operations<<','<<samples<<','
                 <<calls<<','<<peak<<','<<retained<<','<<tracked<<','<<wire<<','
                 <<mean<<','<<pct(50)<<','<<pct(95)<<','<<pct(99)<<','<<us.back()<<'\n';
    }
};
Point site(int i) {return {-32+i/128,-256,-64+i%128};}
template<class Owner> void run(const char *label,int n,int active) {
    Series dig,coldSave,promote,heat,warmSave,reload,read,cycle,deny;
    for(int pass=0;pass<repeats;pass++) {
        auto start=meter::live;
        Owner s;
        dig.run([&]{
            for(int i=0;i<n;i++) {
                auto [x,y,z]=site(i);
                valid(s.dig(x,y,z));
            }
        });
        dig.footprint(s,start);
        valid(s.inventory().mass==n*2710.);
        {
            save::Bytes image;
            coldSave.run([&]{image=s.checkpoint();});
            coldSave.wire=image.size();
            valid(image.size()==36+24*size_t(n));
        }
        auto selected=[&](int i){return i*(n/active);};
        auto parcel=[&](int i) {
            auto [x,y,z]=site(selected(i));
            return s.parcel(x,y,z);
        };
        read.run([&] {
            for(int i=0;i<active;i++) valid(parcel(i)->highWater()==unsigned(selected(i)+2));
        });
        if constexpr(std::is_same_v<Owner,Geology>) {
            // The production stock is immutable. Time one detached numerical
            // control per selected owner without publishing it into GEO1.
            std::array<SolidOwner,64> comparison;
            heat.run([&] {
                for(int i=0;i<active;i++) comparison[i]=hot::heated(*parcel(i),2'000'000);
            });
            for(int i=0;i<active;i++) valid(comparison[i]->budget().supplied==2'000'000);
            auto bytes=s.checkpoint();
            std::optional<Owner> loaded;
            reload.run([&]{loaded.emplace(Owner::restore(bytes));});
            valid(loaded->checkpoint()==bytes);
        } else {
            auto energy=s.inventory().energy;
            promote.run([&] {
                for(int i=0;i<active;i++) valid(s.individual(site(selected(i)),true));
            });
            promote.footprint(s,start);
            auto apply=[&](unsigned joules) {
                for(int i=0;i<active;i++) {
                    auto k=selected(i);
                    valid(s.heat(site(k),k+2,s.revision(),joules));
                }
            };
            heat.run([&]{apply(2'000'000);});
            heat.footprint(s,start);
            cycle.run([&]{for(int i=0;i<cycles;i++)apply(1000);});
            cycle.footprint(s,start);
            valid(s.inventory().energy==energy+active*(2'000'000+cycles*1000));
            valid(s.pooledInventory().volume==n-active);
            save::Bytes bytes;
            warmSave.run([&]{bytes=s.checkpoint();});
            warmSave.wire=bytes.size();
            std::optional<Owner> loaded;
            auto initial=meter::live;
            reload.run([&]{loaded.emplace(Owner::restore(bytes));});
            reload.footprint(*loaded,initial);
            deny.run([&]{
                for(int i=0;i<active;i++) {
                    auto p=site(selected(i));
                    valid(!loaded->individual(p,false) && !loaded->replace(p[0],p[1],p[2]));
                }
            });
            valid(loaded->checkpoint()==bytes);
        }
    }
    dig.print(label,"dig",n,active,n);
    coldSave.print(label,"cold_save",n,active,n);
    read.print(label,"cold_read",n,active,active);
    promote.print(label,"promote",n,active,active);
    heat.print(label,std::is_same_v<Owner,Geology>?"detached_control":"first_heat",n,active,active);
    cycle.print(label,"further_heat",n,active,active*cycles);
    warmSave.print(label,"hot_save",n,active,n);
    reload.print(label,std::is_same_v<Owner,Geology>?"cold_restore":"hot_restore",n,active,n);
    deny.print(label,"reject_merge_and_return",n,active,active);
}
}
int main() {
    std::cout<<std::setprecision(8)
             <<"owner,cuts,selected,phase,ops,samples,max_calls,peak_extra_B,retained_B,tracked_B,wire_B,"
               "mean_us,p50_us,p95_us,p99_us,max_us\n";
    for(auto [n,k]:{std::pair{1,1},{128,8},{8192,1},{8192,64}}) {
        run<Geology>("GEO1",n,k);
        run<Stock<Direct>>("signed",n,k);
        run<Stock<Prefix>>("prefix",n,k);
    }
}
