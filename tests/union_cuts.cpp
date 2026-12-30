#include "basin_site.hpp"
#include "excavation.hpp"
#include <source_location>
#include <string>

namespace {
using namespace spatial;
using namespace formations;
using Ledger=Strata::Ledger;

void check(bool pass,std::source_location at=std::source_location::current()) {
    if(!pass)throw std::runtime_error("cut union at "+std::to_string(at.line()));
}
void same(const Ledger &a,const Ledger &b,std::source_location at=std::source_location::current()) {
    auto near=[&](double u,double v){check(std::abs(u-v)<=1.e-10*std::max(1.,std::abs(v)),at);};
    for(unsigned i=0;i<a.size();++i) {
        near(a[i].volume,b[i].volume);
        near(a[i].mass,b[i].mass);
        near(a[i].capacity,b[i].capacity);
        near(a[i].energy,b[i].energy);
    }
}
Box cube(Vec p,double d=.5) {return {p,p+Vec{d,d,d}};}

// Independent oracle for buried strokes. Partition at every tool plane,
// bed and reported support boundary. Every resulting open interval is
// uniform, so a single midpoint determines the exact volume in each bed.
// Sample the low corner too, where ownership can change on all three axes.
Ledger partition(const BasinSite &site,const std::vector<Box> &history) {
    check(site.scars()==history);
    std::array<std::vector<double>,3> planes;
    planes[1].push_back(-9.5);
    auto add=[&](Box b) {
        for(int i=0;i<3;++i) {
            planes[i].push_back(b.lo[i]);
            planes[i].push_back(b.hi[i]);
        }
    };
    for(auto b:history)add(b);
    std::vector<Box> cover;
    for(auto &[key,group]:site.support()) {
        check(!group.empty());
        auto bucket=Outcrop::cell(group.front().lo,.5);
        auto local=(bucket.lo-Outcrop::bounds.lo)*2;
        check(key==unsigned(local.x+16*(local.z+16*local.y)));
        for(auto b:group) {
            for(int i=0;i<3;++i)
                check(b.lo[i]<b.hi[i] && b.lo[i]>=bucket.lo[i] && b.hi[i]<=bucket.hi[i]);
            add(b);
            cover.push_back(b);
            for(auto c:group) {
                unsigned equal=0;
                bool touch=false;
                for(int i=0;i<3;++i) {
                    equal+=b.lo[i]==c.lo[i] && b.hi[i]==c.hi[i];
                    touch|=b.lo[i]==c.hi[i] || b.hi[i]==c.lo[i];
                }
                check(!touch || equal!=2); // no remaining full-face merge
            }
        }
    }
    check(cover.size()==site.supportCount());
    if(history.empty()) {
        check(cover.empty());
        return {};
    }
    for(auto &p:planes) {
        std::sort(p.begin(),p.end());
        p.erase(std::unique(p.begin(),p.end()),p.end());
        p.insert(p.begin(),p.front()-Outcrop::fine);
        p.push_back(p.back()+Outcrop::fine);
    }
    Ledger result{};
    auto &[x,y,z]=planes;
    for(size_t i=1;i<x.size();++i)for(size_t j=1;j<y.size();++j)for(size_t k=1;k<z.size();++k) {
        Vec lo{x[i-1],y[j-1],z[k-1]},hi{x[i],y[j],z[k]};
        auto mid=(lo+hi)*.5;
        auto contains=[&](Box b){return b.contains(mid);};
        bool removed=std::any_of(history.begin(),history.end(),contains);
        check(std::count_if(cover.begin(),cover.end(),contains)==int(removed));
        Rock bed=mid.y< -9.5?Rock::clay:Rock::sand;
        check(site.regions[0].sample(mid)==bed);
        bool restored=removed && std::none_of(history.begin(),history.end()-1,contains);
        for(auto p:{lo,mid}) {
            check(site.sample(p)==(removed?Rock::air:bed));
            check(site.restores(p)==restored);
        }
        if(removed) {
            auto d=hi-lo;
            result[unsigned(bed)].volume+=d.x*d.y*d.z;
        }
    }
    for(unsigned i=1;i<result.size();++i)
        result[i]=Geology::inventory(Rock(i),result[i].volume);
    return result;
}

void stroke(BasinSite &s,std::vector<Box> &history,Box b) {
    auto before=s.chips();
    auto revision=s.generation();
    auto proposal=s.preview(b);
    check(proposal && !proposal->pieces.empty());
    check(s.carve(revision,b) && s.generation()==revision+1);
    history.push_back(b);
    auto result=partition(s,history);
    same(s.chips(),result);
    for(unsigned i=1;i<result.size();++i)
        result[i]=Geology::inventory(Rock(i),result[i].volume-before[i].volume);
    same(s.lastReceipt(),result);
    same(proposal->ledger,result);
}

void buried(const Geology &g) {
    Vec p{-106.25,-9.75,631.75};
    auto a=cube(p),b=cube(p+Vec{.25,0,0}),c=cube(p+Vec{17,9,15}*Outcrop::fine);
    BasinSite s(g);
    auto original=s.retained(0);
    std::vector<Box> history;
    stroke(s,history,a);
    check(s.support().size()==8);
    stroke(s,history,b);
    auto half=s.lastReceipt();
    for(auto rock:{Rock::clay,Rock::sand})
        check(std::abs(half[unsigned(rock)].volume-.03125)<1.e-12);
    stroke(s,history,c);
    auto retained=s.retained(0);
    for(unsigned i=1;i<original.size();++i)
        check(std::abs(original[i].volume-retained[i].volume-s.chips()[i].volume)<1.e-9);

    BasinSite reverse(g);
    std::vector<Box> other;
    for(auto tool:{c,b,a})stroke(reverse,other,tool);
    same(s.chips(),reverse.chips());
    auto bytes=s.checkpoint();
    auto replay=BasinSite::restore(g,bytes,true);
    check(replay.checkpoint()==bytes && replay.support()==s.support());
    same(replay.chips(),partition(replay,history));
    for(size_t i=0;i<history.size();++i)same(replay.strokeReceipt(i),s.strokeReceipt(i));
    auto saved=replay.support();
    auto revision=replay.generation();
    check(!replay.mend(revision-1) && !replay.carve(revision-1,cube(b.hi)));
    check(!replay.carve(revision,cube(b.hi),0));
    // Exact duplicate, nested, covered jointly, outside, off-grid and dry air.
    for(auto bad:{a,cube(p,Outcrop::fine),cube(p+Vec{.125,0,0}),
                  cube(Outcrop::bounds.hi),cube(p+Vec{.501,0,0}),cube({-106,-.625,629})}) {
        check(!replay.preview(bad) && !replay.carve(revision,bad));
        check(replay.checkpoint()==bytes && replay.support()==saved);
        same(replay.chips(),s.chips());
        same(replay.lastReceipt(),s.lastReceipt());
    }
    while(!history.empty()) {
        auto last=history.back();
        check(replay.mend(revision) && replay.generation()==revision+1);
        ++revision;
        history.pop_back();
        same(replay.chips(),partition(replay,history));
        check(replay.preview(last).has_value());
        if(history.size()==2)same(replay.lastReceipt(),half);
    }
    same(replay.lastReceipt(),{});
    check(!replay.mend(revision));
    same(replay.retained(0),original);
}

void condense(const Geology &g) {
    BasinSite s(g);
    std::vector<Box> history;
    Vec p{-106,-9.5625,632};
    for(unsigned i=0;i<8;++i)
        stroke(s,history,cube(p+Vec{i&1?.25:0.,i&2?.25:0.,i&4?.25:0.},.25));
    check(s.supportCount()==1 && s.scars().size()==8 && !s.preview(cube(p)));
    check(s.mend(s.generation()));
    history.pop_back();
    same(s.chips(),partition(s,history));
    stroke(s,history,cube(p));
    check(std::abs(Strata::total(s.lastReceipt()).volume-.015625)<1.e-12);

    // Removing a coarse stroke restores precisely the previous fine hole.
    BasinSite nested(g);
    history.clear();
    auto fine=cube(p+Vec{13,8,23}*Outcrop::fine,Outcrop::fine);
    stroke(nested,history,fine);
    stroke(nested,history,cube(p));
    check(nested.mend(nested.generation()));
    history.pop_back();
    same(nested.chips(),partition(nested,history));
}

void limits(const Geology &g) {
    BasinSite s(g);
    auto &bed=s.regions[0];
    Excavation cuts(Outcrop::bounds,512);
    Vec p{-106,-9.5625,632};
    auto a=cube(p),b=cube(p+Vec{.25,0,0});
    check(cuts.cut(bed,a,true,1));
    auto saved=cuts.support().pages();
    auto stock=cuts.stock();
    auto tiny=cube(b.lo,pitch*.5);
    check(!cuts.preview(bed,tiny) && !cuts.cut(bed,tiny,true,2));
    check(!cuts.preview(bed,b,false) && !cuts.cut(bed,b,false,2));
    check(cuts.preview(bed,b) && !cuts.cut(bed,b,true,1));
    check(cuts.support().pages()==saved && cuts.history().size()==1);
    same(stock,cuts.stock());
    check(cuts.cut(bed,b,true,2) && cuts.support().size()==2);
    // Undo can only restore newly opened space, never the overlapping half.
    check(!cuts.restores(b.lo) && cuts.restores(p+Vec{.5,0,0}) && !cuts.restores(b.hi));
    same(cuts.receipt(0),stock);
    check(cuts.undo() && cuts.support().pages()==saved && cuts.restores(b.lo));
    same(cuts.stock(),stock);
    check(cuts.undo() && !cuts.undo() && cuts.support().pages().empty());
    // Subtracting the domain origin first would round a point just
    // below this top face up into an absent neighbour.
    Excavation shifted({{-106,-41.5625,632},{-105,-8.5625,633}},512);
    check(shifted.cut(bed,a,true,1));
    check(shifted.support().contains({p.x,std::nextafter(a.hi.y,p.y),p.z}));
    check(!shifted.support().contains({p.x,a.hi.y,p.z}));
    same(cuts.stock(),{});
}

void slope(const Geology &g) {
    // Integrate vertical columns over the union footprint directly from
    // the uncut survey. No triangle clipper or support boxes in this sum.
    BasinSite s(g);
    Vec p{-106,-4.5625,629};
    auto a=cube(p),b=cube(p+Vec{0,0,.25});
    constexpr double dx=1./512.;
    double stone=0,shale=0;
    for(double x=p.x+.5*dx;x<a.hi.x;x+=dx)for(double z=p.z+.5*dx;z<b.hi.z;z+=dx) {
        double h=s.regions[0].column(x,z).value().ground;
        stone+=std::clamp(h-p.y,0.,.0625)*dx*dx;
        shale+=std::clamp(h+4.5,0.,.4375)*dx*dx;
    }
    check(stone>0 && shale>0 && stone+shale<.1875);
    for(auto tool:{a,b})check(s.carve(s.generation(),tool));
    check(std::abs(s.chips()[unsigned(Rock::sandstone)].volume-stone)<2.e-6);
    check(std::abs(s.chips()[unsigned(Rock::shale)].volume-shale)<2.e-6);
    BasinSite reverse(g);
    for(auto tool:{b,a})check(reverse.carve(reverse.generation(),tool));
    same(s.chips(),reverse.chips());
}
}

int main() {
    Geology g;
    buried(g);
    condense(g);
    limits(g);
    slope(g);
}
