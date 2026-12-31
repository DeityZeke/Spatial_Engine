#include "terrain.hpp"
#include <iostream>
#include <source_location>

namespace {
using namespace clearing;
using Ledger=Strata::Ledger;
void check(bool ok,std::source_location loc=std::source_location::current()) {
    if(!ok)throw std::runtime_error("outcrop_replay.cpp "+std::to_string(loc.line()));
}
void near(double got,double want) {
    check(std::abs(got-want)<2.e-10*std::max(1.,std::abs(want)));
}
void stock(const Ledger &ledger,Rock a,double va,Rock b,double vb) {
    for(unsigned i=1;i<ledger.size();++i) {
        auto r=Rock(i);
        auto q=Geology::inventory(r,r==a?va:r==b?vb:0.);
        auto got=ledger[i];
        near(got.volume,q.volume);near(got.mass,q.mass);
        near(got.capacity,q.capacity);near(got.energy,q.energy);
    }
}
constexpr double step=1./16;
Box cube(Vec lo,double d) {return {lo,lo+Vec{d,d,d}};}
void restart(Terrain &t,Walker &w) {
    auto save=t.checkpoint(w);
    t=Terrain::restore(save,w);
    check(t.checkpoint(w)==save);
    if(!t.basin())t.prepare(w.eye);
    check(t.basin() && t.checkpoint(w)==save);
}

// Mean positive part of a linear function over a triangle. When only
// one vertex is positive the contributing triangle is similar along
// both incident edges. For one negative vertex add back that deficit.
double positive(double a,double b,double c) {
    std::array<double,3> h{a,b,c};
    std::sort(h.begin(),h.end());
    auto [lo,mid,hi]=h;
    if(hi<=0.)return 0.;
    double mean=(lo+mid+hi)/3.;
    if(lo>=0.)return mean;
    if(mid<=0.)return hi*hi*hi/(3.*(hi-lo)*(hi-mid));
    return mean-lo*lo*lo/(3.*(mid-lo)*(hi-lo));
}
struct Amount {
    double sandstone{},shale{};
    void checkLedger(const Ledger &q) const {stock(q,Rock::sandstone,sandstone,Rock::shale,shale);}
    double total() const {return sandstone+shale;}
};

// Only the four source knots enter this reference. Each test cell lies
// wholly within one bed. A grid diagonal follows the source diagonal.
struct Reference {
    static constexpr Vec origin{-106,-4.5625,629};
    struct Cell {
        Vec lo;
        double volume;
        Rock bed;
        bool empty{};
    };
    std::array<Cell,512> cells{};
    Amount removed{};
    double a,b,c,d;
    double ground(double x,double z) const {
        double u=x-origin.x,v=z-origin.z;
        return u>v?(1-u)*a+(u-v)*b+v*d:(1-v)*a+(v-u)*c+u*d;
    }
    explicit Reference(const Terrain &t) {
        auto &l=t.basin()->regions[0].layout();
        unsigned nx=unsigned(l.x.size());
        unsigned i=unsigned(std::find(l.x.begin(),l.x.end(),origin.x)-l.x.begin());
        unsigned j=unsigned(std::find(l.z.begin(),l.z.end(),origin.z)-l.z.begin());
        check(i+1<nx && j+1<l.z.size() && l.x[i+1]==origin.x+1 && l.z[j+1]==origin.z+1);
        auto root=i+j*nx;
        check(!l.reversed(root) && !l.foldCell(root));
        auto knot=[&](unsigned k) {
            check(!l.warped(k) && l.nodes[k].ground==l.nodes[k].crest);
            return l.nodes[k].ground;
        };
        a=knot(root);b=knot(root+1);c=knot(root+nx);d=knot(root+nx+1);
        for(int z=0;z<8;++z)for(int x=0;x<8;++x)for(int y=0;y<8;++y) {
            auto p=origin+Vec{x*step,y*step,z*step};
            auto above=[&](double base) {
                double h=ground(p.x,p.z)-base,i=ground(p.x+step,p.z)-base;
                double j=ground(p.x,p.z+step)-base,k=ground(p.x+step,p.z+step)-base;
                return .5*step*step*(positive(h,i,k)+positive(h,j,k));
            };
            auto v=above(p.y)-above(p.y+step);
            cells[x+8*(y+8*z)]={p,v,y?Rock::shale:Rock::sandstone};
        }
    }
    Amount cut(Box b) {
        Amount added;
        for(auto &s:cells) {
            Vec centre=s.lo+Vec{step*.5,step*.5,step*.5};
            if(s.empty || !b.contains(centre) || s.volume<=0)continue;
            s.empty=true;
            (s.bed==Rock::shale?added.shale:added.sandstone)+=s.volume;
        }
        removed.shale+=added.shale;removed.sandstone+=added.sandstone;
        return added;
    }
    void verify(const Terrain &t) const {
        removed.checkLedger(t.basin()->chips());
        for(auto &s:cells)for(double f:{.25,.75}) {
            auto p=s.lo+Vec{f*step,.5*step,(1.-f)*step};
            auto expected=s.empty || p.y>=ground(p.x,p.z)?Rock::air:s.bed;
            check(t.materialAt(p)==expected);
        }
    }
};
void dense(const save::Bytes &input) {
    Walker w{};
    auto t=Terrain::restore(input,w);
    t.visit(w,49);
    check(t.basin() && t.basin()->wedges() && t.basin()->scars().empty());
    Reference ref(t);
    ref.verify(t);
    auto pristine=t.checkpoint(w);
    auto large=cube(Reference::origin,.5);
    check(t.aimedCell(w,t.target(w))==large);
    t.excavate(w);
    auto aimed=ref;
    auto first=aimed.cut(large);
    check(first.sandstone>0 && first.shale>0 && first.total()<.125);
    first.checkLedger(t.basin()->lastReceipt());
    aimed.verify(t);t.replace(w);ref.verify(t);

    std::vector<Amount> history;
    std::vector<Box> tools;
    int refused=0,partial=0,intersecting=0;
    auto uncut=ref;
    for(int i=0;i<224;++i) {
        // Permute the 7 x 7 x 7 origins of two-cell strokes. Interleave
        // individual cubes so later cuts often straddle several receipts.
        int k=(37*i+19)%343;
        double side=i%3?2*step:step;
        auto box=cube(Reference::origin+Vec{(k%7)*step,(k/7%7)*step,(k/49)*step},side);
        auto prev=ref.removed;
        auto add=ref.cut(box);
        auto before=t.basin()->checkpoint();
        bool accepted=t.carve(box,false);
        check(accepted==(add.total()>0));
        if(!accepted) {
            check(before==t.basin()->checkpoint());
            ++refused;
            continue;
        }
        partial+=add.total()<side*side*side-1.e-12;
        auto isolated=uncut;
        intersecting+=isolated.cut(box).total()>add.total()+1.e-12;
        add.checkLedger(t.basin()->lastReceipt());
        ref.removed.checkLedger(t.basin()->chips());
        history.push_back(prev);tools.push_back(box);
    }
    check(tools.size()>60 && refused>0 && partial>20 && intersecting>20);
    ref.verify(t);
    auto compact=t.checkpoint(w);
    check(compact.size()==pristine.size()+8*tools.size());
    restart(t,w);
    check(t.basin()->scars()==tools);
    ref.verify(t);

    // Rebuild the accepted shape through disjoint cubic client cuts.
    Walker v{};
    auto cubic=Terrain::restore(pristine,v);
    cubic.visit(v,49);
    size_t cubes=0;
    for(auto &s:ref.cells)if(s.empty) {
        check(cubic.carve(cube(s.lo,step),false));
        ++cubes;
    }
    restart(cubic,v);ref.verify(cubic);
    check(cubes>tools.size() && cubic.checkpoint(v).size()==pristine.size()+8*cubes);
    for(size_t i=history.size();i--;) {
        t.replace(w);
        check(t.basin()->scars().size()==i);
        history[i].checkLedger(t.basin()->chips());
    }
    Reference(t).verify(t);
    std::cout<<"aimed_m3="<<first.sandstone<<'+'<<first.shale<<" accepted="<<tools.size()
             <<" refused="<<refused<<" partial="<<partial<<" intersecting="<<intersecting<<" cubes="<<cubes
             <<" removed_m3="<<ref.removed.total()<<'\n';
}

struct Mixed {
    double clay{},sand{},open{},below{};
    bool operator==(const Mixed &) const=default;
};

// This 0.75 m buried support crosses the clay/sand boundary at its
// midpoint. A ramp diagonal can only split a reference cube along Y=Z
// in local coordinates. Each triangle is uniform in X. At the middle
// X face a half-square is open only if both adjacent prisms are empty.
Mixed mixedRead(const Terrain &t,bool ramp,bool box) {
    constexpr Vec origin{-106.25,-9.875,631.75};
    Mixed m;
    for(int j=0;j<12;++j)for(int k=0;k<12;++k)for(int half:{0,1}) {
        bool left=false;
        for(int i=0;i<12;++i) {
            bool inclined=ramp && i>=2 && i<10 && j>=2 && j<10 && k>=2 && k<10 &&
                          (j>k || (j==k && half));
            bool square=box && i>=4 && j>=2 && j<10 && k>=4;
            bool cut=inclined || square;
            auto p=origin+Vec{(i+.5)*step,(j+(half?.75:.25))*step,(k+(half?.25:.75))*step};
            check(t.materialAt(p)==(cut?Rock::air:j<6?Rock::clay:Rock::sand));
            if(cut)(j<6?m.clay:m.sand)+=.5*step*step*step;
            if(i==5)left=cut;
            if(i==6 && cut && left) {
                m.open+=.5*step*step;
                if(j<6)m.below+=.5*step*step;
            }
        }
    }
    auto &s=*t.basin();
    stock(s.chips(),Rock::clay,m.clay,Rock::sand,m.sand);
    auto bounds=cube(origin,.75);
    auto whole=s.space(bounds);
    check(whole.known() && whole.stamp.edits==s.generation());
    near(*whole.occupied(unsigned(Rock::clay)),.75*.75*.375-m.clay);
    near(*whole.occupied(unsigned(Rock::sand)),.75*.75*.375-m.sand);
    near(*whole.capacity(),m.clay+m.sand);
    auto left=bounds,right=bounds;
    left.hi.x=right.lo.x=origin.x+.375;
    std::array regions{s.space(left),s.space(right)};
    SpaceGraph graph(regions);
    check(graph.known());
    near(*graph.aperture(0,1),m.open);
    near(*graph.aperture(0,1,-9.5),m.below);
    return m;
}
Mixed crossing(const save::Bytes &input,bool rampFirst) {
    Walker w{};
    auto t=Terrain::restore(input,w);
    t.visit(w,49);
    auto empty=mixedRead(t,false,false);
    auto base=t.checkpoint(w).size();
    auto cut=[&](bool ramp) {
        auto lo=ramp?Vec{-106.125,-9.75,631.875}:Vec{-106,-9.75,632};
        check(t.carve(cube(lo,.5),ramp));
    };
    cut(rampFirst);
    auto first=mixedRead(t,rampFirst,!rampFirst);
    stock(t.basin()->lastReceipt(),Rock::clay,first.clay,Rock::sand,first.sand);
    cut(!rampFirst);
    auto both=mixedRead(t,true,true);
    check(both.open>first.open && both.clay+both.sand>first.clay+first.sand);
    check(t.checkpoint(w).size()==base+16);
    auto receipt=[&] {
        stock(t.basin()->strokeReceipt(0),Rock::clay,first.clay,Rock::sand,first.sand);
        stock(t.basin()->strokeReceipt(1),Rock::clay,both.clay-first.clay,Rock::sand,both.sand-first.sand);
    };
    receipt();
    auto old=t.checkpoint(w);
    check(!t.carve(cube({-106,-9.75,632},.5),false) && old==t.checkpoint(w));
    restart(t,w);receipt();
    check(mixedRead(t,true,true)==both);
    t.replace(w);
    check(mixedRead(t,rampFirst,!rampFirst)==first);
    t.replace(w);
    check(mixedRead(t,false,false)==empty);
    std::cout<<(rampFirst?"ramp":"box")<<" first_area_m2="<<first.open<<" mixed_area_m2="<<both.open
             <<" lower_m2="<<both.below<<" removed_m3="<<both.clay<<'+'<<both.sand<<'\n';
    return both;
}

// Cubic Terrain runs independently bracket the ramp. At cells touched
// by its diagonal take either none or the entire cube. The box remains
// exact at both resolutions. Restart uses the player log.
Mixed cover(const save::Bytes &input,int n,bool outside) {
    Walker w{};
    auto t=Terrain::restore(input,w);
    t.visit(w,49);
    auto base=t.checkpoint(w).size();
    constexpr Vec origin{-106.25,-9.875,631.75};
    int width=6*n;
    double pitch=.75/width;
    Mixed m;
    int count=0;
    for(int i=0;i<width;++i)for(int j=0;j<width;++j)for(int k=0;k<width;++k) {
        bool ramp=i>=n && i<5*n && j>=n && j<5*n && k>=n && k<5*n && (j>k || (j==k && outside));
        bool box=i>=2*n && j>=n && j<5*n && k>=2*n;
        if(!ramp && !box)continue;
        check(t.carve(cube(origin+Vec{i*pitch,j*pitch,k*pitch},pitch),false));
        ++count;
        (j<3*n?m.clay:m.sand)+=pitch*pitch*pitch;
        if(i==3*n) {
            m.open+=pitch*pitch;
            if(j<3*n)m.below+=pitch*pitch;
        }
    }
    check(t.checkpoint(w).size()==base+8*count);
    restart(t,w);
    auto &s=*t.basin();
    stock(s.chips(),Rock::clay,m.clay,Rock::sand,m.sand);
    auto a=cube(origin,.75),b=a;
    a.hi.x=b.lo.x=origin.x+.375;
    std::array regions{s.space(a),s.space(b)};
    SpaceGraph graph(regions);
    check(graph.known());
    near(*regions[0].capacity()+*regions[1].capacity(),m.clay+m.sand);
    near(*graph.aperture(0,1),m.open);
    near(*graph.aperture(0,1,-9.5),m.below);
    std::cout<<"pitch="<<pitch<<" outer="<<outside<<" cubes="<<count
             <<" m3="<<m.clay+m.sand<<" area_m2="<<m.open<<'\n';
    return m;
}
void replay(const char *name,const save::Bytes &input) {
    std::cout<<name<<" bytes="<<input.size()<<'\n';
    dense(input);
    auto a=crossing(input,true),b=crossing(input,false);
    check(a==b);
    Mixed coarsest{};
    for(int n:{1,2}) {
        auto low=cover(input,n,false),high=cover(input,n,true);
        for(auto f:{&Mixed::clay,&Mixed::sand,&Mixed::open,&Mixed::below}) {
            check(low.*f<=a.*f && a.*f<=high.*f && (low.*f+high.*f)*.5==a.*f);
            if(n==1)coarsest.*f=high.*f-low.*f;
            else check(coarsest.*f==2.*(high.*f-low.*f));
        }
    }
}
}
int main(int argc,char **argv) {
    Terrain t;
    Walker w{};
    t.populate(true,true,3701,true,Uplands::Recipe::wild);
    t.visit(w,49);t.paused=true;
    replay("generated",t.checkpoint(w));
    for(int i=1;i<argc;++i)replay(argv[i],save::read(argv[i]));
}
