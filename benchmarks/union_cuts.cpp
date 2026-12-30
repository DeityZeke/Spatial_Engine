#include "basin_site.hpp"
#include "excavation.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <source_location>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace {
using namespace spatial;
using Site=formations::BasinSite;
using Clock=std::chrono::steady_clock;
constexpr Vec origin{-110,-10.0625,628};
constexpr double fine=1./128,unit=fine*fine*fine;
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok)throw std::runtime_error("union benchmark line "+std::to_string(loc.line()));
}
double elapsed(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}

enum class Path {compact,dispersed,overlap};
Box command(Path path,unsigned i) {
    unsigned x,y,z,n=1;
    if(path==Path::compact) {
        x=i%64;z=i/64%64;y=i/4096;
    } else if(path==Path::dispersed) {
        // Odd stride permutes a 256 x 256 x 32 lattice with no face neighbours.
        unsigned j=i*923067u;
        x=1+4*(j%256);z=1+4*(j/256%256);y=1+4*(j/65536%32);
    } else {
        // Advance one fine step at a time across the clay/sand contact.
        x=7+i%1000;y=68;z=1+10*(i/1000);n=8;
    }
    Vec p=origin+Vec{double(x),double(y),double(z)}*fine;
    return {p,p+Vec{1,1,1}*(fine*n)};
}

// Independent integer union. Store one word only for each occupied
// 64-cell X run. Everything here lies below the surface in two beds.
struct Count {
    unsigned clay{},sand{};
    void add(Count b) {clay+=b.clay;sand+=b.sand;}
    double discrepancy(const Strata::Ledger &ledger) const {
        return std::max(std::abs(ledger[unsigned(Rock::clay)].volume-clay*unit),
                        std::abs(ledger[unsigned(Rock::sand)].volume-sand*unit));
    }
};
struct Mask {
    std::unordered_map<unsigned,uint64_t> rows;
    Count total;
    static unsigned index(double v) {
        check(v>=0 && v<=1024 && v==std::floor(v));
        return unsigned(v);
    }
    bool contains(Vec p) const {
        Vec cell=(p-origin)*128;
        unsigned x=index(std::floor(cell.x)),y=index(std::floor(cell.y)),z=index(std::floor(cell.z));
        auto i=rows.find((y*1024+z)*16+x/64);
        return i!=rows.end() && ((i->second>>(x%64))&1);
    }
    Count insert(Box b,bool disjoint=false) {
        Vec p=(b.lo-origin)*128,q=(b.hi-origin)*128;
        check(p.x<q.x && p.y<q.y && p.z<q.z && q.y<=128);
        Count added;
        for(unsigned y=index(p.y);y<index(q.y);++y)
            for(unsigned z=index(p.z);z<index(q.z);++z)
                for(unsigned x=index(p.x);x<index(q.x);) {
                    unsigned width=std::min(64-x%64,index(q.x)-x);
                    auto &word=rows[(y*1024+z)*16+x/64];
                    auto bits=(UINT64_MAX>>(64-width))<<(x%64);
                    if(disjoint)check(!(word&bits));
                    (y<72?added.clay:added.sand)+=std::popcount(bits&~word);
                    word|=bits;
                    x+=width;
                }
        total.add(added);
        return added;
    }
};
unsigned confirmSupport(const Site &site,const Mask &expected) {
    Mask m;
    size_t peak=0,count=0;
    for(auto &[key,bucket]:site.support()) {
        check(!bucket.empty());
        peak=std::max(peak,bucket.size());
        for(auto b:bucket)m.insert(b,true);
        count+=bucket.size();
    }
    check(count==site.supportCount() && m.rows==expected.rows);
    return unsigned(peak);
}

using Track=std::array<Vec,128>;
Track probes(const Site &site) {
    Track points;
    auto &log=site.scars();
    for(size_t i=0;i<points.size();++i) {
        auto b=log[(i*7919u)%log.size()];
        auto c=(b.lo+b.hi)*.5;
        switch(i%4) {
        case 0:points[i]=c;break;
        case 1:points[i]={b.lo.x,c.y,c.z};break;
        case 2:points[i]={b.hi.x,c.y,c.z};break;
        default:points[i]={c.x,origin.y+1.,c.z};break;
        }
    }
    return points;
}
bool flat(const Site &site,Vec p) {
    if(!formations::Outcrop::bounds.contains(p))return false;
    for(auto b:site.scars())if(b.contains(p))return true;
    return false;
}
double queryNs(const Track &track,unsigned repeats,auto query,unsigned hits) {
    std::array<double,5> samples;
    for(auto &s:samples) {
        auto start=Clock::now();
        unsigned tally=0;
        for(unsigned i=0;i<repeats;++i)
            for(auto p:track)tally+=query(p);
        s=elapsed(start)*1000/(repeats*track.size());
        check(tally==hits*repeats);
    }
    std::sort(samples.begin(),samples.end());
    return samples[2];
}

void run(const Geology &g,Path path,std::string_view name,unsigned limit,bool reverse) {
    Site site(g);
    auto initial=site.retained(0);
    Mask m;
    std::vector<Count> receipts;
    double peakReceipt=0;
    for(unsigned n:{128,1000,10000,100000}) {
        if(n>limit)break;
        unsigned from=unsigned(site.scars().size());
        for(unsigned i=from;i<n;++i) {
            auto added=m.insert(command(path,i));
            check(added.clay+added.sand>0);
            receipts.push_back(added);
        }
        auto start=Clock::now();
        for(unsigned i=from;i<n;++i) {
            check(site.carve(site.generation(),command(path,i)));
            peakReceipt=std::max(peakReceipt,receipts[i].discrepancy(site.lastReceipt()));
        }
        double advance=elapsed(start)/(n-from);
        check(peakReceipt<1.e-12 && site.scars().size()==n);
        auto peak=confirmSupport(site,m);
        size_t supportBytes=site.support().size()*sizeof(CutSupport::Pages::value_type);
        for(auto &[key,boxes]:site.support())supportBytes+=boxes.capacity()*sizeof(Box);
        auto chips=Strata::total(site.chips());
        auto kept=site.retained(0);
        double oracle=m.total.discrepancy(site.chips()),residual=0,mass=0;
        for(unsigned k=1;k<kept.size();++k) {
            if(k!=unsigned(Rock::clay) && k!=unsigned(Rock::sand))check(site.chips()[k].volume==0);
            residual=std::max(residual,std::abs(initial[k].volume-kept[k].volume-site.chips()[k].volume));
            mass=std::max(mass,std::abs(initial[k].mass-kept[k].mass-site.chips()[k].mass));
        }
        check(oracle<1.e-9 && residual<1.e-8 && mass<1.e-4);

        auto points=probes(site);
        unsigned hits=0;
        for(auto p:points) {
            bool vacant=m.contains(p);
            check(flat(site,p)==vacant && site.vacant(p)==vacant);
            check(site.sample(p)==(vacant?Rock::air:site.regions[0].sample(p)));
            hits+=vacant;
        }
        double scan=0,lookup=0;
        for(bool indexed:{reverse,!reverse}) {
            if(indexed)lookup=queryNs(points,64,[&](Vec p){return site.vacant(p);},hits);
            else scan=queryNs(points,n<=1000?8:1,[&](Vec p){return flat(site,p);},hits);
        }
        auto rev=site.generation();
        check(!site.carve(rev,site.scars().front()) && !site.mend(rev-1));
        check(rev==site.generation());
        start=Clock::now();
        auto saved=site.checkpoint();
        auto save=elapsed(start);
        start=Clock::now();
        auto fresh=Site::restore(g,saved,true);
        auto replay=elapsed(start);
        check(fresh.checkpoint()==saved && fresh.scars()==site.scars() && fresh.support()==site.support());
        check(m.total.discrepancy(fresh.chips())<1.e-9);
        start=Clock::now();
        formations::BasinRead read(fresh);
        auto capture=elapsed(start);
        start=Clock::now();
        read.admit(g,0);
        auto admit=elapsed(start);
        for(auto p:points)check(read.sample(p)==site.sample(p));
        read.retire(0);
        check(read.sample(points.front())==Rock::unknown && !read.decodedBytes());

        auto last=receipts.back();
        Count prior{m.total.clay-last.clay,m.total.sand-last.sand};
        // The last fine column of a sweep lies outside every preceding cut.
        auto end=site.scars().back().hi-Vec{.5,.5,.5}*fine;
        check(site.vacant(end));
        std::array<double,31> undo,recut;
        for(unsigned i=0;i<undo.size();++i) {
            start=Clock::now();
            check(fresh.mend(fresh.generation()));
            undo[i]=elapsed(start);
            check(fresh.scars().size()==n-1 && prior.discrepancy(fresh.chips())<1.e-9);
            check(!fresh.vacant(end));
            start=Clock::now();
            check(fresh.carve(fresh.generation(),site.scars().back()));
            recut[i]=elapsed(start);
            check(last.discrepancy(fresh.lastReceipt())<1.e-12);
        }
        std::sort(undo.begin(),undo.end());
        std::sort(recut.begin(),recut.end());
        check(fresh.support()==site.support());
        std::cout<<name<<','<<n<<','<<site.support().size()<<','<<peak<<','<<site.supportCount()
                 <<','<<site.scars().capacity()*sizeof(Box)<<','<<supportBytes<<','<<site.cutBytes()<<','<<saved.size()
                 <<','<<chips.volume<<','<<chips.mass<<','<<peakReceipt<<','<<oracle<<','<<residual<<','<<mass
                 <<','<<hits<<','<<scan<<','<<lookup<<','<<advance<<','<<undo[15]<<','<<recut[15]<<','<<save
                 <<','<<replay/1000<<','<<capture<<','<<admit/1000<<std::endl;
    }
}
} // namespace

int main(int argc,char **argv) {
    bool reverse=argc==2 && std::string_view(argv[1])=="--reverse";
    check(argc==1 || reverse || (argc==2 && std::string_view(argv[1])=="--quick"));
    unsigned limit=argc==1 || reverse?100000:1000;
    Geology g;
    std::cout<<"path,cuts,buckets,max_boxes_per_bucket,current_boxes,log_capacity_B,support_B,cut_B,save_B,"
                "cut_m3,cut_kg,max_receipt_error_m3,chip_error_m3,residual_m3,residual_kg,"
                "hits_of_128,scan_ns,lookup_ns,batch_us_per_cut,undo_us,recut_us,save_us,"
                "replay_ms,capture_us,admit_ms\n"<<std::setprecision(15);
    if(reverse)run(g,Path::overlap,"overlap",limit,reverse);
    else run(g,Path::compact,"compact",limit,reverse);
    run(g,Path::dispersed,"dispersed",limit,reverse);
    if(reverse)run(g,Path::compact,"compact",limit,reverse);
    else run(g,Path::overlap,"overlap",limit,reverse);
}
