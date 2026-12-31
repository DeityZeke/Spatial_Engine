#include "terrain.hpp"
#include "thermal_core.hpp"
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
using Core=formations::ThermalCore;
using Key=Core::Key;
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok)throw std::runtime_error("core_replay.cpp "+std::to_string(loc.line()));
}
template<class F> void invalid(F f) {
    try {f();}catch(const std::invalid_argument &){return;}
    check(false);
}
constexpr Vec origin{-896,-192,16};
constexpr double d=1./128,capacity=2710.*790.;
constexpr uint64_t count=uint64_t(2048)*2048*2048;

// A local authority for this headless branch. The Terrain base is
// frozen after admission. Never consult its metre pages for a fine
// query inside the core, or add their mass to the refined result.
struct Survey {
    Walker camera{};
    Terrain base;
    Core core;
    explicit Survey(const save::Bytes &save):base(Terrain::restore(save,camera)),core(base.world()) {
        check(base.checkpoint(camera)==save && base.paused && Core::bounds().lo==origin);
        check(Core::bounds().hi==origin+Vec{16,16,16});
        base.prepare(origin+Vec{8,8,8});
        for(int z=16;z<32;++z)for(int x=-896;x<-880;++x)for(int y=-192;y<-176;++y) {
            Vec p{x+.5,y+.5,z+.5};
            check(base.resident({x,y,z})==Rock::granite && base.materialAt(p)==Rock::granite);
            check(core.sample(p)==Rock::granite);
        }
        check(base.checkpoint(camera)==save);
    }
    Rock materialAt(Vec p) const {
        return Core::bounds().contains(p)?core.sample(p):base.materialAt(p);
    }
    save::Bytes checkpoint() const {
        auto save=base.checkpoint(camera),layer=core.checkpoint();
        records::Writer w;
        w.put(unsigned(save.size()));
        w.data.insert(w.data.end(),save.begin(),save.end());
        w.data.insert(w.data.end(),layer.begin(),layer.end());
        records::seal(w);
        return std::move(w.data);
    }
    static Survey reload(const save::Bytes &bytes) {
        auto r=records::openChecked(bytes);
        auto base=r.take(r.get());
        Survey branch(save::Bytes(base.begin(),base.end()));
        branch.core=Core::restore(r.rest,branch.base.world());
        check(branch.checkpoint()==bytes);
        return branch;
    }
};
struct Deposit {
    Key key;
    std::optional<double> rise;
    Vec corner() const {
        return origin+Vec{2*d*key[0],2*d*key[1],2*d*key[2]};
    }
};
struct Reference {
    std::vector<Deposit> patches;
    void record(Core &c,Key key,std::optional<double> rise) {
        check(c.record(key,rise));
        patches.push_back({key,rise});
    }
    double retire(Core &c) {
        auto p=patches.back();
        double out=c.retire(p.key);
        check(out==p.rise.value_or(0.)*capacity*8*d*d*d);
        patches.pop_back();
        return out;
    }
    // Point enumeration of only the represented 1/128 m cells. Test
    // windows are aligned at this pitch, including the clipping cases.
    Aggregate compare(const Core &c,Box b) const {
        double joules=0.,known=0.,missing=0.;
        unsigned records=0;
        for(auto &patch:patches) {
            bool seen=false;
            for(int i=0;i<8;++i) {
                auto p=patch.corner()+Vec{(i%2+.5)*d,(i/2%2+.5)*d,(i/4+.5)*d};
                auto reading=c.anomaly(p);
                if(patch.rise) {
                    check(reading.state==Coverage::uniform && reading.payload==patch.rise);
                    check(c.temperature(p)==12.+*patch.rise);
                } else check(reading.state==Coverage::unavailable && !c.temperature(p));
                if(!b.contains(p))continue;
                if(!patch.rise){missing+=d*d*d;continue;}
                known+=d*d*d;
                joules+=d*d*d*capacity*(*patch.rise);
                seen=true;
            }
            records+=seen;
        }
        auto q=c.summaries().query(b).value;
        check(q.records==records && q.covered==known && q.unknown==missing);
        check(q.total==joules && q.weight==known*capacity);
        if(missing || !known)check(!q.mean());
        else check(*q.mean()==joules/(known*capacity));
        return q;
    }
    void audit(const Core &c) const {
        auto sum=compare(c,Core::bounds());
        check(c.summaries().all()==sum);
        double children=0.,covered=0.,unknown=0.;
        for(int i=0;i<8;++i) {
            auto p=origin+Vec{double(i%2),double(i/2%2),double(i/4)};
            auto q=compare(c,{p,p+Vec{1,1,1}});
            children+=q.total;covered+=q.covered;unknown+=q.unknown;
        }
        check(sum.total==children && sum.covered==covered && sum.unknown==unknown);
        compare(c,{origin,origin+Vec{d,2*d,d}});
        compare(c,{origin+Vec{1-d,1-d,1-d},origin+Vec{1+d,1+d,1+d}});
        if(unknown)check(!c.retained());
        else {
            auto matter=c.retained().value(),stock=c.stock();
            check(matter.volume+stock.volume==4096.);
            check(matter.mass+stock.mass==4096.*2710);
            check(matter.capacity+stock.capacity==4096.*capacity);
            check(matter.energy+stock.energy==4096.*capacity*12.+children);
        }
    }
};

void verify(const Survey &s,bool open) {
    auto q=s.core.material();
    check(q.occupied==count-(open?2048:0));
    check(open?(q.state==Coverage::partial && q.leaves>1):(q.state==Coverage::uniform && q.leaves==1));
    check(s.core.stock().volume==(open?16*d*d:0));
    // Independent 2050 x 3 x 3 stencil across both ends and every
    // longitudinal cell. The far caps belong to the original Terrain.
    for(int i=-1;i<=2048;++i)for(int j=1;j<=3;++j)for(int k=0;k<=2;++k) {
        Vec p=origin+Vec{(i+.5)*d,(j+.5)*d,(k+.5)*d};
        bool hole=open && i>=0 && i<2048 && j==2 && k==1;
        check(s.materialAt(p)==(hole?Rock::air:Rock::granite));
        if(hole)check(!s.core.temperature(p));
    }
    auto entry=origin+Vec{0,2*d,d};
    check(s.materialAt(entry)==(open?Rock::air:Rock::granite));
    check(s.materialAt(entry+Vec{0,d,0})==Rock::granite);
    check(s.materialAt(entry+Vec{16,0,0})==Rock::granite);
    check(s.materialAt({19999,0,0})==Rock::unknown);
}
save::Bytes trial(const char *name,const save::Bytes &input) {
    Survey s(input);
    auto &c=s.core;
    auto original=c.checkpoint();
    verify(s,false);
    Reference ref;
    ref.audit(c);
    check(c.thermal().leaves==1 && !c.summaries().nodes());
    ref.record(c,{0,0,0},20.);
    ref.record(c,{1,0,0},0.);
    for(unsigned i=0;i<8;++i)ref.record(c,{63+i%2,63+i/2%2,63+i/4},4.+i);
    check(c.temperature(origin)==32.);
    check(c.anomaly(origin+Vec{2*d,0,0}).state==Coverage::uniform);
    check(c.anomaly(origin+Vec{4*d,0,0}).state==Coverage::empty);
    ref.record(c,{2,0,0},{});
    ref.audit(c);
    auto unavailable=s.checkpoint();
    check(c.summaries().query(Core::bounds()).cached==1 && c.summaries().all().unknown>0.);
    s=Survey::reload(unavailable);ref.audit(c);
    check(ref.retire(c)==0.);
    ref.audit(c);
    auto before=s.checkpoint();
    check(!c.bore(1,1) && !c.bore(2048,1) && !c.repair());
    check(!c.record({0,0,0},25.) && !c.record({2,3,4},-1.));
    try {c.bore(2,1,1);check(false);}catch(const std::length_error &){}
    check(before==s.checkpoint());
    auto capped=c;
    for(unsigned i=0;i<6;++i)check(capped.record({100-i,3,3},5.));
    auto limit=capped.checkpoint();
    check(!capped.record({3,3,5},8.) && capped.checkpoint()==limit);
    check(Core::restore(limit,s.base.world()).checkpoint()==limit);

    auto held=c;
    check(c.bore(2,1));
    auto saved=s.checkpoint();
    check(!c.record({3,1,0},9.) && !c.bore(10,11) && saved==s.checkpoint());
    verify(s,true);ref.audit(c);
    check(held.material().leaves==1 && held.temperature(origin+Vec{0,2*d,d})==12.);
    s=Survey::reload(saved);
    verify(s,true);ref.audit(c);
    auto cut=c;
    auto leaves=c.thermal().leaves;
    check(c.repair());
    verify(s,false);ref.audit(c);
    check(leaves>1 && leaves==c.thermal().leaves && held.checkpoint()==c.checkpoint());
    s=Survey::reload(s.checkpoint());
    verify(s,false);ref.audit(c);
    auto repaired=c.checkpoint();

    auto changed=s.base.world();
    check(changed.dig(-896,-192,16));
    invalid([&]{(void)Core::restore(repaired,changed);});
    check(changed.replace(-896,-192,16)); // material matches, lineage differs
    invalid([&]{(void)Core::restore(repaired,changed);});
    auto broken=saved;
    broken.back()^=1;
    invalid([&]{(void)Survey::reload(broken);});
    // Change the bore to cross a live thermal tile and re-seal TRC1.
    records::Writer clash{cut.checkpoint()};
    clash.data.resize(clash.data.size()-4);
    clash.data[12]=1;
    records::seal(clash);
    invalid([&]{(void)Core::restore(clash.data,s.base.world());});

    double returned=0.;
    while(!ref.patches.empty()) {
        returned+=ref.retire(c);
        ref.audit(c);
    }
    check(returned==cut.summaries().all().total && c.thermal().leaves==1);
    check(!c.summaries().nodes() && !c.summaries().bytes() && c.checkpoint()==original);
    check(s.base.checkpoint(s.camera)==input && cut.material().occupied==count-2048);
    std::cout<<name<<" base_B="<<input.size()<<" layer_B="<<repaired.size()
             <<" cut_leaves="<<cut.material().leaves<<" thermal_leaves="<<leaves
             <<" summary_nodes="<<cut.summaries().nodes()<<" returned_J="<<returned
             <<" stock_kg="<<cut.stock().mass<<'\n';
    return cut.checkpoint();
}
}
int main(int argc,char **argv) {
    Terrain t;
    Walker w{};
    t.populate(true,true,3701,true,Uplands::Recipe::wild);
    t.visit(w,14);t.paused=true;
    auto expected=trial("generated",t.checkpoint(w));
    for(int i=1;i<argc;++i)check(expected==trial(argv[i],save::read(argv[i])));
}
