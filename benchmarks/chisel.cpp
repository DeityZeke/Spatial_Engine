#include "basin_site.hpp"
#include "strata_cell.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <source_location>
#include <string_view>

namespace {
using namespace spatial;
using Site=formations::BasinSite;
using Clock=std::chrono::steady_clock;
constexpr Vec origin{-110,-10.0625,628};

void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok)throw std::runtime_error("chisel benchmark line "+std::to_string(loc.line()));
}
double medianUs(auto action,unsigned repeats=1) {
    action();
    std::array<double,9> runs;
    for(auto &u:runs) {
        auto start=Clock::now();
        for(unsigned i=0;i<repeats;++i)action();
        u=std::chrono::duration<double,std::micro>(Clock::now()-start).count()/repeats;
    }
    std::sort(runs.begin(),runs.end());
    return runs[runs.size()/2];
}
double side(Box b) {return b.hi.x-b.lo.x;}
Box cube(Vec p,double step) {return {p,p+Vec{step,step,step}};}
double capacity(Box b) {return side(b)*side(b)*side(b);}

// Check the accepted height field without visiting triangles or invoking
// the clipping code. Each point contributes an exact interval per bed.
using Volumes=std::array<double,unsigned(Rock::unknown)>;
Volumes integrate(const Strata &s,Box b,unsigned n) {
    Volumes sum{};
    auto &beds=s.layout().beds;
    double step=side(b)/n;
    for(unsigned j=0;j<n;++j)for(unsigned i=0;i<n;++i) {
        auto c=s.column(b.lo.x+(i+.5)*step,b.lo.z+(j+.5)*step);
        check(c && !c->roof());
        double top=std::min(c->ground,b.hi.y);
        for(size_t k=0;k<beds.size() && beds[k].base<top;++k) {
            double lo=std::max(b.lo.y,beds[k].base);
            double hi=k+1<beds.size()?std::min(top,beds[k+1].base):top;
            if(hi>lo)sum[unsigned(beds[k].rock)]+=hi-lo;
        }
    }
    for(auto &v:sum)v*=step*step;
    return sum;
}
double error(const Volumes &expected,const Strata::Ledger &actual) {
    double worst=0;
    for(unsigned i=1;i<expected.size();++i)
        worst=std::max(worst,std::abs(expected[i]-actual[i].volume));
    return worst;
}
Box mixedFront(const Strata &s) {
    // Search the front of the outcrop at the sandstone / shale contact.
    Box best{};
    double score=1.e9;
    for(int i=2;i<13;++i)for(int j=0;j<8;++j) {
        auto b=cube(origin+Vec{.5*i,5.5,.5*j},.5);
        auto trial=integrate(s,b,12);
        if(trial[unsigned(Rock::shale)]<.002 || trial[unsigned(Rock::sandstone)]<.002)continue;
        double v=trial[unsigned(Rock::shale)]+trial[unsigned(Rock::sandstone)];
        if(v>.9*capacity(b))continue;
        auto mid=(b.lo+b.hi)*.5;
        double cost=std::abs(mid.x+105.75)+std::abs(mid.z-628.75)+std::abs(v/capacity(b)-.5);
        if(cost<score){score=cost;best=b;}
    }
    check(score<1.e9);
    return best;
}
struct Neighbourhood {
    std::array<StrataCell,27> cells;
    size_t bytes{};
    unsigned occupied{};
    explicit Neighbourhood(const Strata &s,Box b) {
        unsigned i=0;
        for(int z=-1;z<=1;++z)for(int y=-1;y<=1;++y)for(int x=-1;x<=1;++x) {
            auto region=cube(b.lo+Vec{double(x),double(y),double(z)}*side(b),side(b));
            auto &cell=cells[i++];
            cell=StrataCell::derive(s,region).value();
            bytes+=cell.storageBytes();
            occupied+=!cell.pieces.empty();
        }
    }
};

void scales(Site &site,Box b) {
    std::cout<<"pitch_m,x,y,z,pieces,occupied_of_27,cell_B,neighbourhood_B,cell_us,neighbourhood_us,"
                "carve_mend_us,cut_m3,cut_kg,sandstone_m3,shale_m3,midpoint_error_m3,"
                "max_child_residual_m3,chip_residual_m3,retained_residual_m3\n";
    auto &s=site.regions[0];
    auto initial=site.retained(0);
    for(;;) {
        double h=side(b),volume=capacity(b);
        auto cell=StrataCell::derive(s,b).value();
        auto all=Strata::total(cell.ledger);
        check(all.volume>0 && all.volume<volume);
        double oracle=error(integrate(s,b,1024),cell.ledger);
        check(oracle<volume*1.e-5);
        Neighbourhood batch(s,b);
        check(Strata::total(batch.cells[13].ledger).volume==all.volume);
        double oneUs=medianUs([&]{
            auto q=StrataCell::derive(s,b).value();
            check(Strata::total(q.ledger).volume==all.volume);
        },128);
        double groupUs=medianUs([&]{
            Neighbourhood q(s,b);
            check(q.bytes==batch.bytes && q.occupied==batch.occupied);
        },8);

        // Restrict the same owner to eight children. Continue only along
        // the most nearly half-filled child so detail follows the surface.
        Volumes summed{};
        Box next{};
        double score=1.;
        for(unsigned i=0;i<8;++i) {
            auto child=cube(b.lo+Vec{double(i&1),double((i>>1)&1),double(i>>2)}*(h*.5),h*.5);
            auto clip=StrataCell::derive(s,child).value();
            for(size_t k=1;k<summed.size();++k)summed[k]+=clip.ledger[k].volume;
            double cost=std::abs(Strata::total(clip.ledger).volume/capacity(child)-.5);
            if(cost<score){score=cost;next=child;}
        }
        auto childError=error(summed,cell.ledger);
        check(childError<1.e-10*volume);

        check(site.carve(site.generation(),b));
        auto held=site.retained(0),stock=site.chips();
        double debit=0,balance=0;
        for(size_t i=1;i<stock.size();++i) {
            debit=std::max(debit,std::abs(stock[i].volume-cell.ledger[i].volume));
            balance=std::max(balance,std::abs(initial[i].volume-held[i].volume-stock[i].volume));
        }
        check(debit<=1.e-12 && balance<=1.e-8 && site.mend(site.generation()));
        double cycle=medianUs([&]{
            check(site.carve(site.generation(),b));
            check(site.mend(site.generation()));
        },64);
        check(site.scars().empty() && std::abs(Strata::total(site.chips()).volume)<1.e-12);
        std::cout<<h<<','<<b.lo.x<<','<<b.lo.y<<','<<b.lo.z<<','<<cell.pieces.size()<<','
                 <<batch.occupied<<','<<cell.storageBytes()<<','<<batch.bytes<<','<<oneUs<<','
                 <<groupUs<<','<<cycle<<','<<all.volume<<','<<all.mass<<','
                 <<cell.ledger[unsigned(Rock::sandstone)].volume<<','<<cell.ledger[unsigned(Rock::shale)].volume
                 <<','<<oracle<<','<<childError<<','<<debit<<','<<balance<<std::endl;
        if(h==1./128)break;
        check(score<.5);
        b=next;
    }
}

struct Contact {
    Box box;
    Vec inside,under;
};
// Disjoint, adjacent footprints following the front face. The sample
// point of each removed interval is strictly below its original top.
std::array<Contact,128> contacts(const Strata &s,Box anchor) {
    std::array<Contact,128> result;
    for(unsigned i=0;i<result.size();++i) {
        double x=anchor.lo.x-.875+(i%16+.5)/8.,z=anchor.lo.z+(i/16+.5)/8.;
        double y=s.column(x,z).value().ground;
        double bottom=origin.y+(std::ceil((y-origin.y)*8)-1)/8.;
        result[i]={cube({x-.0625,bottom,z-.0625},.125),{x,(bottom+y)*.5,z},{x,bottom-.03,z}};
        check(formations::Outcrop::valid(result[i].box));
    }
    return result;
}
void history(const Geology &g,Site &site,Box anchor) {
    std::cout<<"cuts,active_B,reserved_B,site_save_B,chip_m3,chip_kg,max_residual_m3,max_residual_kg,"
                "near_us,away_us,mend_recut_us,save_us,restore_check_us,readmit_A_us\n";
    auto path=contacts(site.regions[0],anchor);
    auto start=site.retained(0);
    auto base=site.regions[0].checkpoint(),other=site.regions[1].checkpoint();
    double sum=0;
    auto query=[&](bool away) {
        return medianUs([&]{
            for(auto c:path)sum+=unsigned(site.sample(c.inside+(away?Vec{12,0,0}:Vec{})));
        },16)/path.size();
    };
    for(unsigned n:{0,1,8,32,64,128}) {
        while(site.scars().size()<n) {
            auto &c=path[site.scars().size()];
            check(Geology::solid(site.sample(c.inside)));
            check(site.carve(site.generation(),c.box));
            check(site.sample(c.inside)==Rock::air && Geology::solid(site.sample(c.under)));
        }
        auto v=site.generation();
        if(n)check(!site.carve(v,path.front().box) && !site.mend(v-1));
        if(n==128)check(!site.carve(v,cube({-104,-8.0625,632},.5)));
        check(site.generation()==v);
        double near=query(false),away=query(true);
        double repeat=n?medianUs([&]{
            check(site.mend(site.generation()) && site.carve(site.generation(),path[n-1].box));
        },8):0.;
        auto held=site.retained(0);
        double residual=0,mass=0;
        for(unsigned k=1;k<held.size();++k) {
            auto chip=site.chips()[k];
            residual=std::max(residual,std::abs(start[k].volume-held[k].volume-chip.volume));
            mass=std::max(mass,std::abs(start[k].mass-held[k].mass-chip.mass));
        }
        check(residual<1.e-8 && mass<1.e-4);
        check(site.regions[0].checkpoint()==base && site.regions[1].checkpoint()==other);
        auto saved=site.checkpoint();
        double save=medianUs([&]{check(site.checkpoint().size()==saved.size());},64);
        double replay=medianUs([&]{check(Site::restore(g,saved,true).checkpoint()==saved);});
        auto restored=Site::restore(g,saved);
        check(restored.checkpoint()==saved && restored.scars()==site.scars());
        for(unsigned k=1;k<held.size();++k)check(restored.chips()[k].volume==site.chips()[k].volume);
        formations::BasinRead read(restored);
        auto admit=medianUs([&]{
            read.admit(g,0);
            check(read.sample(path[0].inside)==site.sample(path[0].inside));
            read.retire(0);
            check(read.sample(path[0].inside)==Rock::unknown && read.decodedBytes()==0);
        });
        read.admit(g,1);
        check(read.sample(path[0].inside)==Rock::unknown);
        read.admit(g,0);
        for(unsigned i=0;i<path.size();++i) {
            auto &p=path[i];
            auto r=site.sample(p.inside);
            check(i<n?r==Rock::air:Geology::solid(r));
            check(restored.sample(p.inside)==r && read.sample(p.inside)==r);
            check(read.sample(p.under)==site.regions[0].sample(p.under));
        }
        auto chips=Strata::total(site.chips());
        std::cout<<n<<','<<n*sizeof(Box)<<','<<site.scars().capacity()*sizeof(Box)<<','
                 <<saved.size()<<','<<chips.volume<<','<<chips.mass<<','<<residual<<','<<mass<<','
                 <<near<<','<<away<<','<<repeat<<','<<save<<','<<replay<<','<<admit<<std::endl;
    }
    check(sum>0);
    while(!site.scars().empty())check(site.mend(site.generation()));
    check(Strata::total(site.chips()).volume==0);
    auto held=site.retained(0);
    for(unsigned k=1;k<held.size();++k)check(start[k].volume==held[k].volume);
    for(auto &p:path)check(site.sample(p.inside)==site.regions[0].sample(p.inside));
}
} // namespace

int main(int argc,char **argv) {
    Geology g;
    Site site(g,Site::Recipe::outcrop);
    auto b=mixedFront(site.regions[0]);
    std::cout<<std::setprecision(15);
    if(argc==1)scales(site,b);
    else {
        check(argc==2 && std::string_view(argv[1])=="--history");
        history(g,site,b);
    }
}
