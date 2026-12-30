#include "basin_site.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <source_location>
#include <string>
#include <string_view>

namespace {
using namespace spatial;
using namespace formations;
using Clock=std::chrono::steady_clock;
constexpr unsigned pairs=64;
constexpr double bed=-9.5;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("wedge benchmark at "+std::to_string(at.line()));
}
double elapsed(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
template<size_t N> double median(std::array<double,N> values) {
    std::sort(values.begin(),values.end());
    return values[N/2];
}

// Closed-form integral independent of chart clipping and current pages.
// At height y the removed depth along Z is a clamped linear function.
// Its integral is the difference of two positive-part quadratics.
struct Volumes {
    double clay{},sand{};
    Volumes operator-(Volumes b) const {return {clay-b.clay,sand-b.sand};}
    void add(Volumes b) {clay+=b.clay;sand+=b.sand;}
    double total() const {return clay+sand;}
    double error(const Strata::Ledger &ledger) const {
        for(unsigned i=0;i<ledger.size();++i)
            if(i!=unsigned(Rock::clay) && i!=unsigned(Rock::sand))check(!ledger[i].volume);
        return std::max(std::abs(ledger[unsigned(Rock::clay)].volume-clay),
                        std::abs(ledger[unsigned(Rock::sand)].volume-sand));
    }
};
struct Tool {
    Box b;
    bool wedge;
    bool contains(Vec p) const {
        return b.contains(p) && (!wedge || p.y-b.lo.y>=p.z-b.lo.z);
    }
    Volumes measure(Box clip) const {
        double width=std::min(b.hi.x,clip.hi.x)-std::max(b.lo.x,clip.lo.x);
        double low=std::max(b.lo.y,clip.lo.y),high=std::min(b.hi.y,clip.hi.y);
        double nearZ=std::max(b.lo.z,clip.lo.z),farZ=std::min(b.hi.z,clip.hi.z);
        if(width<=0 || low>=high || nearZ>=farZ)return {};
        auto primitive=[&](double y) {
            if(!wedge)return width*(farZ-nearZ)*(y-low);
            auto square=[&](double z) {
                double r=std::max(0.,(y-b.lo.y)-(z-b.lo.z));
                return r*r;
            };
            return .5*width*(square(nearZ)-square(farZ));
        };
        double boundary=primitive(std::clamp(bed,low,high));
        return {boundary-primitive(low),primitive(high)-boundary};
    }
};
struct Step {Tool tool;Volumes receipt;};
struct Study {unsigned size;std::string_view order;};
struct Work {
    std::array<Step,2*pairs> steps;
    std::array<Vec,16*pairs> probes;
    Volumes expected;
    unsigned hits{};
    explicit Work(Study trial) {
        double d=trial.size*Outcrop::fine;
        bool fine=trial.size==1;
        for(unsigned i=0;i<pairs;++i) {
            Vec p{-109.75+double(i%8),bed-d*.5,628.25+double(i/8)};
            if(fine)p.y=bed-(i%2)*d;
            Vec extent{d,d,d};
            Vec shift=fine?Vec{}:Vec{d*.5,0,trial.size>=4?d*.25:0};
            Tool a{{p,p+extent},trial.order!="box_box"},b{{p+shift,p+shift+extent},false};
            auto cutA=a.measure(a.b),cutB=b.measure(b.b),overlap=a.measure(b.b);
            check(overlap.total()>0 && cutB.total()>overlap.total());
            if(trial.order=="box_wedge") {
                steps[2*i]={b,cutB};
                steps[2*i+1]={a,cutA-overlap};
            } else {
                steps[2*i]={a,cutA};
                steps[2*i+1]={b,cutB-overlap};
            }
            expected.add(cutA);
            expected.add(cutB-overlap);
            for(unsigned j=0;j<16;++j) {
                auto q=p+Vec{.25+.5*(j&3),(j&4)?.75:.25,(j&8)?.75:.25}*d;
                probes[16*i+j]=q;
                hits+=a.contains(q) || b.contains(q);
            }
        }
    }
};

void run(const Geology &g,Study trial) {
    Work work(trial);
    BasinSite site(g,BasinSite::Recipe::wedge);
    auto start=site.retained(0);
    auto applyTo=[](BasinSite &s,Tool t){check(s.carve(s.generation(),t.b,Outcrop::boxLimit,t.wedge));};
    double worst=0;
    for(auto &[t,receipt]:work.steps) {
        auto proposal=site.preview(t.b,t.wedge);
        check(proposal && receipt.total()>0);
        applyTo(site,t);
        worst=std::max({worst,receipt.error(site.lastReceipt()),receipt.error(proposal->ledger)});
    }
    auto end=site.retained(0);
    double residual=0,mass=0;
    for(unsigned i=1;i<start.size();++i) {
        residual=std::max(residual,std::abs(start[i].volume-end[i].volume-site.chips()[i].volume));
        mass=std::max(mass,std::abs(start[i].mass-end[i].mass-site.chips()[i].mass));
    }
    auto total=work.expected.error(site.chips());
    check(worst<1.e-12 && total<1.e-11 && residual<1.e-8 && mass<1.e-4);
    size_t ramps=0;
    for(auto &[key,group]:site.voids().ramps())ramps+=group.size();
    auto before=Clock::now();
    auto bytes=site.checkpoint();
    auto save=elapsed(before);
    before=Clock::now();
    auto copy=BasinSite::restore(g,bytes,true,true);
    auto restore=elapsed(before);
    check(copy.checkpoint()==bytes && copy.support()==site.support() &&
          copy.voids().ramps()==site.voids().ramps());
    for(size_t i=0;i<work.steps.size();++i) {
        auto &[t,receipt]=work.steps[i];
        check(copy.wedgeAt(i)==t.wedge && copy.scars()[i]==t.b && receipt.error(copy.strokeReceipt(i))<1.e-12);
    }
    for(unsigned i=0;i<work.probes.size();++i) {
        auto p=work.probes[i];
        auto k=2*(i/16);
        bool vacant=work.steps[k].tool.contains(p) || work.steps[k+1].tool.contains(p);
        check(copy.vacant(p)==vacant && site.vacant(p)==vacant);
        check(site.sample(p)==(vacant?Rock::air:site.regions[0].sample(p)));
    }
    std::array<double,13> edit,undo,lookup;
    for(unsigned repeat=0;repeat<edit.size();++repeat) {
        before=Clock::now();
        for(size_t i=0;i<work.steps.size();++i)check(copy.mend(copy.generation()));
        undo[repeat]=elapsed(before)/work.steps.size();
        check(copy.supportCount()==0 && Strata::total(copy.chips()).volume==0);
        before=Clock::now();
        for(auto &step:work.steps)applyTo(copy,step.tool);
        edit[repeat]=elapsed(before)/work.steps.size();
        check(work.expected.error(copy.chips())<1.e-11);
        before=Clock::now();
        unsigned hits=0;
        for(unsigned pass=0;pass<16;++pass)
            for(auto p:work.probes)hits+=copy.vacant(p);
        lookup[repeat]=elapsed(before)*1000/(16*work.probes.size());
        check(hits==16*work.hits);
    }
    check(copy.voids().ramps()==site.voids().ramps() && copy.support()==site.support());
    auto chips=Strata::total(site.chips());
    std::cout<<trial.size*Outcrop::fine*1000<<','<<trial.order<<','<<pairs<<','<<site.supportCount()-ramps
             <<','<<ramps<<','<<site.voids().bytes()<<','<<site.cutBytes()<<','<<bytes.size()
             <<','<<work.steps[0].receipt.total()<<','<<work.steps[1].receipt.total()
             <<','<<site.chips()[unsigned(Rock::clay)].volume<<','<<site.chips()[unsigned(Rock::sand)].volume
             <<','<<chips.volume<<','<<chips.mass<<','<<worst<<','<<total<<','<<residual<<','<<mass
             <<','<<work.hits<<','<<median(edit)<<','<<median(undo)<<','<<median(lookup)
             <<','<<save<<','<<restore/1000<<std::endl;
}
}

int main(int argc,char **argv) {
    bool reverse=argc==2 && std::string_view(argv[1])=="--reverse";
    check(argc==1 || reverse);
    std::vector<Study> studies{{1,"wedge_box"}};
    for(unsigned size:{2,8,64})
        for(auto order:{"box_box","box_wedge","wedge_box"})studies.push_back({size,order});
    if(reverse)std::reverse(studies.begin(),studies.end());
    Geology g;
    std::cout<<"width_mm,order,pairs,boxes,ramps,support_B,cut_B,save_B,first_m3,second_m3,clay_m3,sand_m3,total_m3,total_kg,"
               "max_receipt_error_m3,stock_error_m3,residual_m3,residual_kg,hits_of_1024,edit_us,undo_us,"
               "lookup_ns,save_us,restore_ms\n"<<std::setprecision(15);
    for(auto study:studies)run(g,study);
}
