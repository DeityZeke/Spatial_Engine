#include "basin_site.hpp"
#include <bit>
#include <random>
#include <source_location>
#include <string>

namespace {
using namespace spatial;
using namespace formations;
using Recipe=BasinSite::Recipe;
using Ledger=Strata::Ledger;
constexpr double unit=Outcrop::fine;

void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("wedge cut at "+std::to_string(at.line()));
}
void same(const Ledger &a,const Ledger &b,std::source_location at=std::source_location::current()) {
    auto near=[&](double u,double v){check(std::abs(u-v)<2.e-12*std::max(1.,std::abs(v)),at);};
    for(unsigned i=0;i<a.size();++i) {
        near(a[i].volume,b[i].volume);
        near(a[i].mass,b[i].mass);
        near(a[i].capacity,b[i].capacity);
        near(a[i].energy,b[i].energy);
    }
}
struct Tool {
    Box b;
    bool wedge;
    bool contains(Vec p) const {
        return b.contains(p) && (!wedge || p.y-b.lo.y>=p.z-b.lo.z);
    }
};
Box cube(Vec lo,double width=.5) {return {lo,lo+Vec{width,width,width}};}
void reject(save::Bytes bytes,const Geology &g) {
    bytes.resize(bytes.size()-4);
    records::Writer w{std::move(bytes)};
    records::seal(w); // Exercise semantic checks with a valid checksum.
    try {(void)BasinSite::restore(g,w.data);}
    catch(const std::invalid_argument &) {return;}
    check(false);
}

// Independent oracle for buried tools. Each unit cell has two triangular
// halves in YZ. All slopes go through grid corners. The lower and upper
// triangle therefore suffice for exact support at every X in the row.
constexpr Vec origin{-106.25,-9.75,631.75};
constexpr unsigned n=64;
struct Mask {
    std::array<std::uint64_t,n*n*2> halves{};
    Ledger add(Tool t,bool disjoint=false) {
        std::array<unsigned,2> added{};
        auto index=[](double x) {
            check(x==std::floor(x) && x>=0 && x<=n);
            return unsigned(x);
        };
        auto a=(t.b.lo-origin)*(1./unit),b=(t.b.hi-origin)*(1./unit);
        for(int i=0;i<3;++i)check(index(a[i])<index(b[i]));
        if(t.wedge)check(b.y-a.y==b.z-a.z);
        auto bits=(UINT64_MAX>>(n-unsigned(b.x-a.x)))<<unsigned(a.x);
        for(unsigned y=index(a.y);y<b.y;++y)for(unsigned z=index(a.z);z<b.z;++z) {
            int d=int(y-a.y)-int(z-a.z);
            if(t.wedge && d<0)continue;
            for(unsigned h=0;h<2;++h) {
                if(h && t.wedge && d==0)continue;
                auto &row=halves[(y*n+z)*2+h];
                if(disjoint)check(!(row&bits));
                added[y>=n/2]+=std::popcount(bits&~row);
                row|=bits;
            }
        }
        Ledger result{};
        for(unsigned i=0;i<2;++i) {
            auto rock=i?Rock::sand:Rock::clay;
            result[unsigned(rock)]=Geology::inventory(rock,added[i]*unit*unit*unit*.5);
        }
        return result;
    }
    void verify(const BasinSite &s) const {
        Mask rebuilt;
        size_t count=0;
        for(bool wedge:{false,true})
            for(auto &[key,group]:wedge?s.voids().ramps():s.support()) {
                check(!group.empty());
                for(auto b:group) {
                    auto page=Outcrop::cell(b.lo,.5);
                    auto q=(page.lo-Outcrop::bounds.lo)*2;
                    check(key==unsigned(q.x+16*(q.z+16*q.y)));
                    for(int i=0;i<3;++i)check(b.hi[i]<=page.hi[i]);
                    rebuilt.add({b,wedge},true);
                    ++count;
                }
            }
        check(halves==rebuilt.halves && count==s.supportCount());
    }
};

void histories(const Geology &g) {
    BasinSite s(g,Recipe::wedge);
    std::vector<Tool> commands;
    std::vector<Ledger> totals(1);
    std::vector<Mask> masks(1);
    auto add=[&](unsigned x,unsigned y,unsigned z,unsigned side,bool wedge) {
        auto b=cube(origin+Vec{double(x),double(y),double(z)}*unit,side*unit);
        Mask next=masks.back();
        auto receipt=next.add({b,wedge});
        bool ok=Strata::total(receipt).volume>0;
        auto revision=s.generation();
        auto plan=s.preview(b,wedge);
        check(bool(plan)==ok && s.carve(revision,b,SIZE_MAX,wedge)==ok);
        check(s.generation()==revision+ok);
        if(!ok) {
            masks.back().verify(s);
            same(s.chips(),totals.back());
            return;
        }
        same(plan->ledger,receipt);
        same(s.lastReceipt(),receipt);
        auto total=totals.back();
        for(unsigned i=1;i<receipt.size();++i)if(receipt[i].volume)
            total[i]=Geology::inventory(Rock(i),total[i].volume+receipt[i].volume);
        same(s.chips(),total);
        next.verify(s);
        // Check the diagonal itself, both sides one ULP away and high faces.
        auto p=(b.lo+b.hi)*.5;
        for(auto point:{p,Vec{p.x,std::nextafter(p.y,b.lo.y),p.z},
                        Vec{p.x,std::nextafter(p.y,b.hi.y),p.z},b.lo,b.hi}) {
            bool old=std::any_of(commands.begin(),commands.end(),[&](Tool t){return t.contains(point);});
            bool inside=Tool{b,wedge}.contains(point);
            check(s.vacant(point)==(inside || old));
            check(s.restores(point)==(inside && !old));
        }
        masks.push_back(next);
        totals.push_back(total);
        commands.push_back({b,wedge});
    };
    add(8,15,7,32,true);
    add(16,19,8,32,true); // lower slope already owns part of this stroke
    add(13,12,18,32,true);
    add(22,17,21,16,false);
    add(13,12,18,32,true); // union still covers every half of the earlier ramp
    std::mt19937 random(173);
    for(unsigned i=0;i<96;++i) {
        unsigned width=1u<<(random()%5);
        auto offset=[&]{return unsigned(random()%(n-width+1));};
        unsigned x=offset(),y=offset(),z=offset();
        add(x,y,z,width,bool(i%3));
    }
    add(0,0,0,64,false); // swallow all earlier shapes across eight pages
    check(s.supportCount()==8 && s.voids().ramps().empty());
    auto bytes=s.checkpoint();
    auto replay=BasinSite::restore(g,bytes,true,true);
    check(bytes==replay.checkpoint() && replay.scars().size()==commands.size());
    while(!commands.empty()) {
        size_t i=commands.size()-1;
        check(replay.wedgeAt(i)==commands.back().wedge && replay.scars()[i]==commands.back().b);
        same(replay.lastReceipt(),s.strokeReceipt(i));
        check(replay.mend(replay.generation()));
        commands.pop_back();
        totals.pop_back();
        masks.pop_back();
        masks.back().verify(replay);
        same(replay.chips(),totals.back());
    }
    check(!replay.mend(replay.generation()));
}

void boundaries(const Geology &g) {
    BasinSite s(g,Recipe::wedge);
    auto b=cube(origin,unit);
    check(s.carve(s.generation(),b,1,true));
    auto bytes=s.checkpoint();
    auto revision=s.generation();
    auto p=(b.lo+b.hi)*.5;
    auto below=Vec{p.x,std::nextafter(p.y,b.lo.y),p.z};
    check(s.vacant(p) && !s.vacant(below));
    for(bool wedge:{false,true}) {
        check(!s.carve(revision-1,b,SIZE_MAX,wedge));
        check(!s.carve(revision,b,0,wedge));
        check(!s.carve(revision,cube(b.hi,unit*.5),SIZE_MAX,wedge));
    }
    check(!s.carve(revision,b,SIZE_MAX,true) && s.checkpoint()==bytes);
    BasinRead read(s);
    check(s.carve(revision,b,1,false));
    same(s.strokeReceipt(0),s.lastReceipt());
    check(s.vacant(below) && s.restores(below) && !s.restores(p));
    check(s.voids().ramps().empty() && s.supportCount()==1);
    for(int i=0;i<2;++i) {
        check(read.sample(p)==Rock::unknown);
        read.admit(g,0);
        check(read.sample(p)==Rock::air && read.sample(below)==Rock::clay);
        read.retire(0);
    }
    auto invalid=bytes;
    invalid[0]=unsigned(Recipe::overlapping);
    reject(invalid,g);
    invalid=bytes;
    invalid[27]|=0x40; // unknown width/shape bits
    reject(invalid,g);
    invalid=s.checkpoint();
    invalid[35]|=0x80; // duplicate wedge instead of complementary box
    reject(invalid,g);
    BasinSite old(g,Recipe::overlapping);
    check(!old.preview(b,true) && !old.carve(old.generation(),b,SIZE_MAX,true));
}

void crossing(const Geology &g) {
    // A quarter-metre ramp rises through clay and sand. The crossing
    // box covers half its width and the rear 3/4 of its depth.
    Tool a{cube(origin+Vec{.0625,.125,.0625},.25),true};
    Tool b{cube(a.b.lo+Vec{.125,0,.0625},.25),false};
    Mask first,second;
    auto wedge=first.add(a),box=second.add(b);
    auto addBox=first.add(b),addWedge=second.add(a);
    check(first.halves==second.halves);
    check(Strata::total(wedge).volume==.0078125 && Strata::total(box).volume==.015625);
    check(Strata::total(addBox).volume==.015625-.125*.1875*.1875/2);
    check(Strata::total(addWedge).volume==.0078125-.125*.1875*.1875/2);
    Ledger saved;
    BasinSite s(g,Recipe::wedge);
    auto baseline=s.retained(0);
    for(bool reverse:{false,true}) {
        auto t=reverse?b:a,u=reverse?a:b;
        check(s.carve(s.generation(),t.b,SIZE_MAX,t.wedge));
        auto flat=s.support(),ramps=s.voids().ramps();
        same(s.lastReceipt(),reverse?box:wedge);
        check(s.carve(s.generation(),u.b,SIZE_MAX,u.wedge));
        same(s.lastReceipt(),reverse?addWedge:addBox);
        first.verify(s);
        if(reverse)same(saved,s.chips());
        saved=s.chips();
        auto kept=s.retained(0);
        for(unsigned i=1;i<saved.size();++i) {
            check(std::abs(baseline[i].volume-kept[i].volume-saved[i].volume)<1.e-9);
            check(std::abs(baseline[i].mass-kept[i].mass-saved[i].mass)<1.e-5);
        }
        check(s.mend(s.generation()));
        check(s.support()==flat && s.voids().ramps()==ramps);
        same(s.chips(),reverse?box:wedge);
        check(s.mend(s.generation()));
        same(s.retained(0),baseline);
    }
    // The public service accepts unequal widths along X only. Verify
    // native profile correspondence and reject unequal slope extents.
    Excavation cuts(Outcrop::bounds,512);
    auto wide=a.b;
    wide.hi.x+=.125;
    check(cuts.cut(s.regions[0],wide,true,SIZE_MAX,true));
    auto native=profiles::native(12).value();
    for(int j=1;j<32;++j) {
        Vec q=wide.lo+Vec{.0625,.25*native.height(.25,j/32.),.25*j/32.};
        check(cuts.support().contains(q));
        check(!cuts.support().contains({q.x,std::nextafter(q.y,wide.lo.y),q.z}));
    }
    wide.hi.z+=.125;
    check(!cuts.preview(s.regions[0],wide,true,true) && !cuts.cut(s.regions[0],wide,true,SIZE_MAX,true));
}

// Measure the sloping survey face without using projected triangles,
// cutter fragments or page indices. Each XZ sample spans both beds.
void slope(const Geology &g) {
    BasinSite s(g,Recipe::wedge);
    Vec p{-106,-4.5625,629};
    Tool a{cube(p),true},b{cube(p+Vec{.25,0,.125}),false};
    Ledger integral{};
    constexpr double dx=1./1024;
    for(double x=p.x+dx*.5;x<b.b.hi.x;x+=dx)for(double z=p.z+dx*.5;z<b.b.hi.z;z+=dx) {
        auto top=std::min(a.b.hi.y,s.regions[0].column(x,z).value().ground);
        double base=a.b.hi.y;
        if(x<a.b.hi.x && z<a.b.hi.z)base=p.y+(z-p.z);
        if(x>=b.b.lo.x && z>=b.b.lo.z)base=p.y;
        auto length=[&](double y){return std::max(0.,y-base);};
        auto sandstone=length(std::min(top,-4.5));
        integral[unsigned(Rock::sandstone)].volume+=sandstone*dx*dx;
        integral[unsigned(Rock::shale)].volume+=(length(top)-sandstone)*dx*dx;
    }
    Ledger saved{};
    for(bool reverse:{false,true}) {
        Tool first=reverse?b:a,last=reverse?a:b;
        check(s.carve(s.generation(),first.b,SIZE_MAX,first.wedge));
        auto prior=s.chips();
        check(s.carve(s.generation(),last.b,SIZE_MAX,last.wedge));
        for(auto bed:{Rock::sandstone,Rock::shale}) {
            auto volume=integral[unsigned(bed)].volume;
            check(volume>0 && std::abs(s.chips()[unsigned(bed)].volume-volume)<1.e-6);
        }
        if(reverse)same(saved,s.chips());
        saved=s.chips();
        check(s.mend(s.generation()));
        same(prior,s.chips());
        check(s.mend(s.generation()));
    }
}
}

int main() {
    Geology g;
    crossing(g);
    histories(g);
    boundaries(g);
    slope(g);
}
