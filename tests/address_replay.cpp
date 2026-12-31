// SP-09 / SP-10. Disposable address indexes over a real survey edit stream.
// Nothing here is a provider, a saved encoding or a replacement for GEO1.
#include "address_prefix.hpp"
#include "terrain.hpp"
#include <chrono>
#include <compare>
#include <iostream>
#include <numbers>
#include <random>
#include <source_location>
#include <type_traits>

namespace {
using namespace clearing;
namespace sx=spatial::prefix;
using sx::Point;
using Owner=Terrain::Cell;
using Clock=std::chrono::steady_clock;
constexpr int unit=1024;
static_assert(unit*spatial::pitch==1.);
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("address_replay.cpp "+std::to_string(at.line()));
}
template<class F> void reject(F f) {
    try { f(); } catch(const std::out_of_range &) { return; }
    check(false);
}
Point ticks(Owner c) {
    return {spatial::Cell(c[0])*unit,spatial::Cell(c[1])*unit,spatial::Cell(c[2])*unit};
}
Owner owner(Point p) {
    Owner c{};
    for(int i=0;i<3;++i) {
        if(p[i]<-spatial::limit || p[i]>=spatial::limit)throw std::out_of_range("survey ticks");
        c[i]=int(sx::unrank(sx::split(p[i],10).base)/unit);
    }
    return c;
}
struct Direction {
    std::array<uint64_t,3> magnitude{};
    unsigned signs{};
    auto operator<=>(const Direction &) const = default;
};
Direction direct(Point p) {
    Direction key;
    for(int i=0;i<3;++i) {
        auto a=sx::directed(p[i]);
        key.signs|=unsigned(a.negative)<<i;
        key.magnitude[i]=a.magnitude;
    }
    return key;
}
Point decode(Direction key) {
    Point p{};
    for(int i=0;i<3;++i)
        p[i]=sx::DirectedCell{bool((key.signs>>i)&1),key.magnitude[i]}.decode();
    return p;
}
// Compare a direct provider key, full engine ticks, separate signs and a
// 16-metre parent with three 4-bit offsets for whole-metre parcels.
struct Native {
    using Key=Owner;
    static constexpr auto name="metres";
    Key pack(Owner c) const {return c;}
    Owner unpack(Key k) const {return k;}
};
struct Full {
    using Key=Point;
    static constexpr auto name="ticks";
    Key pack(Owner c) const {return ticks(c);}
    Owner unpack(Key k) const {return owner(k);}
};
struct Signs {
    using Key=Direction;
    static constexpr auto name="direction";
    Key pack(Owner c) const {return direct(ticks(c));}
    Owner unpack(Key k) const {return owner(decode(k));}
};
struct Local {
    using Key=uint32_t;
    static constexpr auto name="local";
    std::vector<Point> parents;
    static Point base(Owner c){return sx::origin(ticks(c),{14,14,14});}
    void prepare(std::span<const Owner> cells) {
        std::vector<Point> work;
        work.reserve(cells.size());
        for(auto c:cells)work.push_back(base(c));
        std::sort(work.begin(),work.end());
        parents.assign(work.begin(),std::unique(work.begin(),work.end()));
        check(parents.size()<(1u<<20));
    }
    Key pack(Owner c) const {
        auto p=base(c);
        auto it=std::lower_bound(parents.begin(),parents.end(),p);
        if(it==parents.end() || *it!=p)return UINT32_MAX;
        Key k=Key(it-parents.begin())<<12;
        for(int i=0;i<3;++i)k|=Key(sx::split(c[i],4).offset)<<(4*i);
        return k;
    }
    Owner unpack(Key k) const {
        auto p=parents.at(k>>12);
        for(int i=0;i<3;++i)
            p[i]=sx::join({sx::rank(p[i]),((k>>(4*i))&15u)*unit},14);
        return owner(p);
    }
};

template<class Codec> struct Index : Codec {
    struct Row {typename Codec::Key key; unsigned receipt;};
    std::vector<Row> rows;
    explicit Index(std::span<const Owner> cells) {
        if constexpr(std::is_same_v<Codec,Local>)this->prepare(cells);
        rows.reserve(cells.size());
        for(auto c:cells)rows.push_back({this->pack(c),unsigned(rows.size()+1)});
        std::sort(rows.begin(),rows.end(),[](auto &a,auto &b){return a.key<b.key;});
    }
    unsigned find(Owner c) const {
        auto key=this->pack(c);
        auto it=std::lower_bound(rows.begin(),rows.end(),key,[](auto &r,auto k){return r.key<k;});
        return it!=rows.end() && it->key==key?it->receipt:0;
    }
    std::vector<Owner> sequence() const {
        std::vector<Owner> result(rows.size());
        for(auto r:rows)result.at(r.receipt-1)=this->unpack(r.key);
        return result;
    }
};
// Floor is the independent oracle for point ownership. A representable
// address alone does not imply coverage by GEO1 or the survey.
void point(const Terrain &site,Vec p) {
    Owner expected{int(std::floor(p.x)),int(std::floor(p.y)),int(std::floor(p.z))};
    Point a{spatial::index(p.x),spatial::index(p.y),spatial::index(p.z)};
    check(decode(direct(a))==a && owner(a)==expected);
    auto lo=ticks(expected),hi=lo;
    for(auto &v:hi)v+=unit;
    check(spatial::GridBox{lo,hi}.bounds().contains(p));
    auto [x,y,z]=expected;
    check(site.materialAt(p)==site.world().sample(x,y,z));
}
void faces(const Terrain &site) {
    const auto &g=site.world();
    double edge=g.extent()/2.,bottom=-g.depth();
    for(double plane:{-edge,-17.,-16.,-1.,-0.,0.,1.,16.,17.,edge})
        for(double v:{plane-spatial::pitch,std::nextafter(plane,-INFINITY),plane,
                      std::nextafter(plane,INFINITY),plane+spatial::pitch}) {
            point(site,{v,-.5,.5});
            point(site,{.5,-.5,v});
            if(std::abs(plane)<edge)point(site,{.5,v,.5});
        }
    for(double y:{bottom-spatial::pitch,bottom,bottom+spatial::pitch})point(site,{.5,y,.5});
    check(site.materialAt({.5,560.,.5})==Rock::air);
    check(site.materialAt({.5,std::nextafter(560.,INFINITY),.5})==Rock::unknown);
    for(bool xAxis:{true,false})for(int edgeCell:{-2000,1999}) {
        int x=xAxis?edgeCell:0,z=xAxis?0:edgeCell;
        int top=g.surface(x,z);
        auto aim=[&](double v) {
            Walker down{{xAxis?v:.5,top+2.,xAxis?.5:v},0,-std::numbers::pi/2};
            return site.target(down,Terrain::Picking::provider);
        };
        auto hit=aim(edgeCell);
        check(hit && hit->cell==Owner{x,top-1,z});
        check(!aim(edgeCell<0?-edge-spatial::pitch:edge));
    }
    // Exercise negative heights, too, even on a seed with all surface cuts above zero.
    std::vector<Owner> diagonal;
    for(int n:{-17,-16,-1,0,1,15,16})diagonal.push_back({n,n,n});
    Index<Local> local(diagonal);
    check(local.sequence()==diagonal);
    reject([&]{local.unpack(local.pack({0,-g.depth(),0}));});
    const auto limit=spatial::limit;
    check(spatial::index(-limit*spatial::pitch)==-limit);
    check(spatial::index((limit-1)*spatial::pitch)==limit-1);
    for(auto n:{-limit-1,limit,INT64_MIN,INT64_MAX}) {
        reject([&]{spatial::index(n*spatial::pitch);});
        reject([&]{owner(decode(direct({n,0,0})));});
    }
    for(unsigned sign:{0u,1u})reject([&]{decode({{sx::sign,0,0},sign});});
    auto copy=Geology::restore(g.checkpoint());
    auto before=copy.checkpoint();
    for(auto c:{Owner{-2001,0,0},Owner{2000,0,0},Owner{0,0,-2001},Owner{0,0,2000},
                Owner{0,-g.depth()-1,0}}) {
        auto [x,y,z]=owner(decode(direct(ticks(c))));
        check(copy.sample(x,y,z)==Rock::unknown && !copy.dig(x,y,z) && !copy.replace(x,y,z));
    }
    check(copy.checkpoint()==before);
}
struct Result {
    save::Bytes open,closed;
    bool operator==(const Result &) const = default;
};
Result replay(const save::Bytes &bytes,std::span<const Owner> cells) {
    Walker home;
    auto site=Terrain::restore(bytes,home);
    auto start=site.world().revision();
    check(!site.section && !site.world().count());
    std::vector<Rock> materials;
    auto change=[&](Owner c,bool dig,size_t count) {
        auto [x,y,z]=c;
        Walker down{{x+.5,y+3.,z+.5},0,-std::numbers::pi/2};
        const auto &g=site.world();
        auto previous=g.revision();
        if(dig) {
            auto hit=site.target(down,Terrain::Picking::provider);
            check(hit && hit->cell==c && hit->region<0 && !hit->shaped && Geology::solid(hit->kind));
            materials.push_back(hit->kind);
            site.excavate(down);
            auto parcel=g.parcel(x,y,z);
            check(parcel && parcel->highWater()==previous+1 && g.sample(x,y,z)==Rock::air);
        } else {
            site.replace(down);
            check(!g.parcel(x,y,z) && g.sample(x,y,z)==materials[count]);
        }
        check(g.count()==count && g.inventory().volume==double(count) && g.revision()==previous+1);
        const auto &commit=g.journal().records().back();
        check(commit.changes.size()==1 && commit.from==previous && commit.to==previous+1);
        const auto &edit=commit.changes.front();
        auto &support=dig?edit.before:edit.after;
        check(edit.domain==Geology::terrain && edit.channel==spatial::Channel::geometry &&
              support && support->local==spatial::Box{{double(x),double(y),double(z)},{x+1.,y+1.,z+1.}});
        for(int i=0;i<3;++i)check(support->world.lo[i]<=c[i] && support->world.hi[i]>=c[i]+1);
        point(site,{double(x),double(y),double(z)});
        point(site,{x+1.-spatial::pitch,y+1.-spatial::pitch,z+1.-spatial::pitch});
    };
    for(size_t i=0;i<cells.size();++i)change(cells[i],true,i+1);
    auto open=site.checkpoint(home);
    site=Terrain::restore(open,home);
    check(site.checkpoint(home)==open);
    for(size_t i=0;i<cells.size();++i) {
        auto [x,y,z]=cells[i];
        auto receipt=site.world().parcel(x,y,z);
        check(receipt && receipt->highWater()==start+i+1);
    }
    auto [x,y,z]=cells.back();
    site.replace(Walker{{x+.5,y+.5,z+.5},0,0});
    check(site.checkpoint(home)==open);
    for(size_t i=cells.size();i>0;--i)change(cells[i-1],false,i-1);
    check(site.world().revision()==start+2*cells.size());
    return {std::move(open),site.checkpoint(home)};
}

using Cells=std::vector<Owner>;
template<class Codec> void profile(const char *client,const char *shape,const Cells &cells,
                                  const Cells &probes,const Index<Codec> &index,size_t openBytes) {
    using Table=Index<Codec>;
    auto rows=index.rows.capacity()*sizeof(typename Table::Row);
    size_t parents=0,directory=0,work=0;
    if constexpr(std::is_same_v<Codec,Local>) {
        parents=index.parents.size();
        directory=index.parents.capacity()*sizeof(Point);
        work=sizeof(std::vector<Point>)+cells.size()*sizeof(Point);
    }
    auto live=sizeof(Table)+directory+rows;
    // The sorted temporary dies before row allocation. Include the source
    // owner sequence that must coexist with the new immutable lookup table.
    auto peak=sizeof(cells)+cells.capacity()*sizeof(Owner)+sizeof(Table)+directory+std::max(rows,work);
    uint64_t expected=0;
    for(auto c:probes)expected+=index.find(c);
    check(expected==cells.size()*(cells.size()+1)/2);
    constexpr unsigned builds=128,reads=1024;
    for(int pass=0;pass<=5;++pass) {
        uint64_t guard=0,sum=0;
        auto begin=Clock::now();
        for(unsigned i=0;i<builds;++i) {
            Table trial(cells);
            guard+=trial.rows[i%cells.size()].receipt;
        }
        auto middle=Clock::now();
        for(unsigned i=0;i<reads;++i)
            for(auto c:probes)sum+=index.find(c);
        auto end=Clock::now();
        check(guard && sum==expected*reads);
        auto ns=[](auto d){return std::chrono::duration<double,std::nano>(d).count();};
        if(pass)std::cout<<client<<','<<shape<<','<<Codec::name<<','<<pass<<','<<cells.size()<<','
            <<parents<<','<<directory<<','<<sizeof(Table)<<','<<rows<<','<<live<<','<<peak<<','
            <<ns(middle-begin)/builds/1000<<','<<ns(end-middle)/(reads*probes.size())<<','
            <<openBytes<<','<<guard<<','<<sum<<'\n';
    }
}
void run(const char *client,const save::Bytes &bytes,bool measure) {
    Walker home;
    auto site=Terrain::restore(bytes,home);
    check(site.checkpoint(home)==bytes);
    faces(site);
    for(bool scattered:{false,true}) {
        Cells cells,probes;
        constexpr int xs[]{-2000,-513,-17,-1,0,16,509,1999};
        constexpr int zs[]{-2000,-1456,-256,-17,-1,0,16,192};
        for(int j=0;j<8;++j)for(int i=0;i<8;++i) {
            int x=scattered?xs[i]:i-4,z=scattered?zs[j]:j-4;
            int top=site.world().surface(x,z);
            cells.push_back({x,top-1,z});
            probes.push_back(cells.back());
            probes.push_back({x,top,z});
        }
        std::mt19937 rng(3701);
        std::shuffle(probes.begin(),probes.end(),rng);
        std::optional<Result> control;
        auto test=[&]<class Codec>() {
            Index<Codec> index(cells);
            auto decoded=index.sequence();
            check(decoded==cells);
            for(size_t i=0;i<cells.size();++i) {
                auto c=cells[i];
                check(index.find(c)==i+1);
                ++c[1];
                check(!index.find(c));
            }
            check(!index.find({0,-site.world().depth(),0}));
            auto result=replay(bytes,decoded);
            if(!control)control=std::move(result);
            else check(result==*control);
            if(measure)profile(client,scattered?"scattered":"cluster",cells,probes,index,control->open.size());
        };
        test.template operator()<Native>();
        test.template operator()<Full>();
        test.template operator()<Local>();
        test.template operator()<Signs>();
    }
}
}
int main(int argc,char **argv) try {
    check(argc==1 || argc==3);
    if(argc==1) {
        Terrain t;
        Walker home;
        t.populate(true,true,3701,true,Uplands::Recipe::wild);
        t.visit(home,4);
        run("fresh",t.checkpoint(home),false);
        std::cout<<"Signed survey address replay passed\n";
    } else {
        std::cout<<"client,shape,encoding,pass,edits,parents,parent_bytes,header_bytes,row_bytes,"
                     "live_bytes,conversion_peak_bytes,build_us,lookup_ns,open_save_bytes,build_guard,lookup_guard\n";
        run("grid",save::read(argv[1]),true);
        run("mesh",save::read(argv[2]),true);
    }
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
