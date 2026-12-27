// Standalone address experiment. Each key names one aligned unit cell in one
// frame. IDs are payloads and survive relocation. No engine storage is used.
#include <algorithm>
#include <array>
#include <bit>
#include <charconv>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <limits>
#include <map>
#include <memory_resource>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <vector>

namespace {
using namespace std;
using Point=array<int64_t,3>;
using Id=uint32_t;
using Blob=vector<uint8_t>;
using Clock=chrono::steady_clock;
constexpr Id deleted=numeric_limits<Id>::max();
void check(bool ok) {if(!ok) throw runtime_error("Spatial prefix check failed");}
uint64_t mix(uint64_t x) {
    x=(x^(x>>30))*0xbf58476d1ce4e5b9ULL;
    x=(x^(x>>27))*0x94d049bb133111ebULL;
    return x^(x>>31);
}
struct Hash {
    size_t operator()(Point p) const {
        return mix(p[0])^rotl(mix(p[1]),21)^rotl(mix(p[2]),42);
    }
};
// Count actual container allocation requests, including buckets, nodes,
// capacity slack and simultaneous old and new tables during rehash.
struct Meter final : pmr::memory_resource {
    size_t live{},peak{},calls{};
    void *do_allocate(size_t n,size_t a) override {
        auto p=pmr::new_delete_resource()->allocate(n,a);
        live+=n;
        peak=max(peak,live);
        ++calls;
        return p;
    }
    void do_deallocate(void *p,size_t n,size_t a) override {
        live-=n;
        pmr::new_delete_resource()->deallocate(p,n,a);
    }
    bool do_is_equal(const memory_resource &m) const noexcept override {return &m==this;}
};
int64_t floorAt(int64_t x,int level) {
    int64_t step=int64_t{1}<<level;
    return (x/step-(x%step<0))*step;
}
Point origin(Point p,int level) {
    for(auto &x:p) x=bit_cast<int64_t>(uint64_t(x)&(~uint64_t{}<<level));
    return p;
}
bool offset(Point &p,int axis,int64_t delta) {
    auto x=p[axis];
    if(delta>0 && x>INT64_MAX-delta) return false;
    if(delta<0 && x<INT64_MIN-delta) return false;
    p[axis]+=delta;
    return true;
}
void write(Blob &out,uint64_t n,int bytes) {
    for(int i=0;i<bytes;++i) out.push_back(uint8_t(n>>(8*i)));
}
struct Reader {
    const Blob &data;
    size_t pos{};
    uint64_t take(int bytes) {
        check(data.size()-pos>=size_t(bytes));
        uint64_t n=0;
        for(int i=0;i<bytes;++i) n|=uint64_t(data[pos++])<<(8*i);
        return n;
    }
};

// Same open-addressed leaf for every width, with no alignment gaps. IDs
// zero and UINT32_MAX represent empty and erased slots respectively.
template<int B> struct Leaf {
    static_assert(endian::native==endian::little);
    struct Row {
        array<uint8_t,3*B> key{};
        array<uint8_t,4> payload{};
        Id id() const {Id i;memcpy(&i,payload.data(),4);return i;}
        void set(Id i) {memcpy(payload.data(),&i,4);}
        Point point(Point base) const {
            for(int d=0;d<3;++d) memcpy(&base[d],key.data()+B*d,B);
            return base;
        }
    };
    static_assert(sizeof(Row)==3*B+4);
    pmr::vector<Row> rows;
    size_t count{},used{};
    explicit Leaf(Meter *meter):rows(meter){}
    static Row pack(Point p) {
        Row r;
        for(int d=0;d<3;++d) memcpy(r.key.data()+B*d,&p[d],B);
        return r;
    }
    size_t locate(const Row &r) const {
        auto mask=rows.size()-1;
        size_t i=Hash{}(r.point({}))&mask;
        while(rows[i].id() && rows[i].key!=r.key) i=(i+1)&mask;
        return i;
    }
    void add(Row r) {
        auto &slot=rows[locate(r)];
        used+=!slot.id();
        slot=r;
        ++count;
    }
    void insert(Point p,Id id) {
        if((used+1)*4>rows.size()*3) {
            pmr::vector<Row> old(rows.get_allocator());
            rows.swap(old);
            rows.resize(max<size_t>(2,(count+1)*4>old.size()*3?old.size()*2:old.size()));
            count=used=0;
            for(auto r:old) if(r.id() && r.id()!=deleted) add(r);
        }
        auto r=pack(p);
        r.set(id);
        add(r);
    }
    Id lookup(Point p) const {
        if(!count) return 0;
        auto id=rows[locate(pack(p))].id();
        return id==deleted?0:id;
    }
    void erase(Point p) {
        auto &r=rows[locate(pack(p))];
        check(r.id() && r.id()!=deleted);
        r.set(deleted);
        --count;
    }
};

template<int B,bool Tree=false> struct Index {
    static constexpr bool flat=B==8;
    using Block=Leaf<B>;
    using Directory=conditional_t<Tree,pmr::map<Point,Block>,pmr::unordered_map<Point,Block,Hash>>;
    Meter &meter;
    conditional_t<flat,Block,Directory> data;
    explicit Index(Meter &m):meter(m),data(&m){}
    void insert(Point p,Id id) {
        if constexpr(flat) data.insert(p,id);
        else data.try_emplace(origin(p,B*8),&meter).first->second.insert(p,id);
    }
    Id lookup(Point p) const {
        if constexpr(flat) return data.lookup(p);
        else {
            auto it=data.find(origin(p,B*8));
            return it==data.end()?0:it->second.lookup(p);
        }
    }
    void erase(Point p) {
        if constexpr(flat) data.erase(p);
        else {
            auto it=data.find(origin(p,B*8));
            check(it!=data.end());
            it->second.erase(p);
            if(!it->second.count) data.erase(it);
        }
    }
    size_t blocks() const {
        if constexpr(flat) return 1;
        else return data.size();
    }
    // Per-block upper bits once, then occupied rows only. No hash layout.
    Blob encode(size_t n) const {
        Blob out;
        out.reserve(5+blocks()*(3*(8-B)+4)+n*(3*B+4));
        write(out,B,1);
        write(out,blocks(),4);
        auto emit=[&](Point base,const Block &block) {
            if constexpr(!flat) for(auto x:base) write(out,uint64_t(x)>>(B*8),8-B);
            write(out,block.count,4);
            for(auto &r:block.rows) if(r.id() && r.id()!=deleted) {
                out.insert(out.end(),r.key.begin(),r.key.end());
                write(out,r.id(),4);
            }
        };
        if constexpr(flat) emit({},data);
        else for(auto &[p,b]:data) emit(p,b);
        return out;
    }
    void decode(const Blob &input) {
        Reader r{input};
        check(r.take(1)==B);
        for(auto i=r.take(4);i;--i) {
            Point base{};
            if constexpr(!flat) for(auto &x:base) x=bit_cast<int64_t>(r.take(8-B)<<(8*B));
            for(auto j=r.take(4);j;--j) {
                Point p=base;
                for(auto &x:p) x=bit_cast<int64_t>(uint64_t(x)|r.take(B));
                auto id=Id(r.take(4));
                check(id && id!=deleted);
                insert(p,id);
            }
        }
        check(r.pos==input.size());
    }
};

constexpr int levels[]={1,3,8,13,16,32,48};
Point moved(Point p) {
    check(offset(p,0,65537));
    return p;
}
template<class Lookup> uint64_t neighbours(const vector<Point> &cells,Lookup lookup) {
    uint64_t sum=0;
    for(auto p:cells) for(int axis=0;axis<3;++axis) for(int dir:{-1,1}) {
        auto q=p;
        if(offset(q,axis,dir)) sum=sum*31+lookup(q);
    }
    return sum;
}
// Probe the lower corners of containing half-open spans. An absent
// corner cell says nothing about occupancy elsewhere within the span.
template<class Lookup> uint64_t spans(const vector<Point> &cells,Lookup lookup,bool reference) {
    uint64_t sum=0;
    for(auto p:cells) for(int level:levels) {
        Point q=p;
        if(reference) for(auto &x:q) x=floorAt(x,level);
        else q=origin(p,level);
        sum=sum*31+lookup(q);
    }
    return sum;
}
struct Fixture {
    string_view name;
    vector<Point> cells;
    vector<Id> order;
    uint64_t neighboursExpected{},spansExpected{},orderedExpected{},randomExpected{};
    explicit Fixture(string_view kind,size_t n):name(kind),cells(n),order(n) {
        mt19937_64 rng(721);
        Point base{};
        size_t cluster=kind=="dense"?n:kind=="clusters"?512:1;
        int side=kind=="dense"?64:8;
        for(size_t i=0;i<n;++i) {
            if(i%cluster==0 && kind!="dense")
                for(auto &x:base) x=int64_t(rng()>>3)-(int64_t{1}<<60);
            size_t j=i%cluster;
            Point p=base;
            for(int axis=2;axis>=0;--axis) {
                p[axis]+=int64_t(j%side)-side/2;
                j/=side;
            }
            cells[i]=p;
        }
        sort(cells.begin(),cells.end());
        iota(order.begin(),order.end(),0);
        shuffle(order.begin(),order.end(),rng);
        map<Point,Id> oracle;
        for(Id i=0;i<n;++i) {
            check(oracle.emplace(cells[i],i+1).second);
            orderedExpected=orderedExpected*31+(i+1);
            randomExpected=randomExpected*31+(order[i]+1);
        }
        auto get=[&](Point p){auto it=oracle.find(p);return it==oracle.end()?0:it->second;};
        for(size_t i=0;i<n;i+=8) check(!get(moved(cells[i])));
        neighboursExpected=neighbours(cells,get);
        spansExpected=spans(cells,get,true);
    }
};
template<class F> double ns(size_t count,F f) {
    auto start=Clock::now();
    f();
    return chrono::duration<double,nano>(Clock::now()-start).count()/count;
}
template<int B,bool Tree=false> void trial(const Fixture &f,int pass) {
    const auto &cells=f.cells;
    auto n=cells.size();
    Meter meter;
    Index<B,Tree> table(meter);
    auto insertion=ns(n,[&] {
        for(auto i:f.order) table.insert(cells[i],i+1);
    });
    auto bytes=meter.live,peak=meter.peak,calls=meter.calls,blocks=table.blocks();
    auto get=[&](Point p){return table.lookup(p);};
    uint64_t a=0,b=0,c=0,d=0;
    auto ordered=ns(n,[&] {for(auto p:cells) a=a*31+get(p);});
    auto random=ns(n,[&] {for(auto i:f.order) b=b*31+get(cells[i]);});
    auto adjacent=ns(6*n,[&] {c=neighbours(cells,get);});
    auto span=ns(size(levels)*n,[&] {d=spans(cells,get,false);});
    check(a==f.orderedExpected && b==f.randomExpected && c==f.neighboursExpected && d==f.spansExpected);
    auto moveTime=ns((n+7)/8,[&] {
        for(Id i=0;i<n;i+=8) {
            table.erase(cells[i]);
            table.insert(moved(cells[i]),i+1);
        }
    });
    auto removal=ns((n+6)/8,[&] {
        for(Id i=1;i<n;i+=8) table.erase(cells[i]);
    });
    size_t remaining=n-(n+6)/8;
    Blob blob;
    auto save=ns(remaining,[&]{blob=table.encode(remaining);});
    check(blob.size()==5+table.blocks()*(3*(8-B)+4)+remaining*(3*B+4));
    Meter copy;
    Index<B,Tree> restored(copy);
    auto load=ns(remaining,[&]{restored.decode(blob);});
    for(Id i=0;i<n;++i) {
        auto expected=i%8<2?0:i+1;
        check(table.lookup(cells[i])==expected && restored.lookup(cells[i])==expected);
        if(i%8==0) check(get(moved(cells[i]))==i+1 && restored.lookup(moved(cells[i]))==i+1);
    }
    cout<<f.name<<','<<pass<<','<<n<<','<<(B==8?"flat":Tree?"tree":"hash")<<','<<8*B<<','
        <<3*B<<','<<blocks<<','<<sizeof(table)<<','<<n*3*B<<','<<n*4<<','<<bytes-n*(3*B+4)<<','
        <<bytes<<','<<peak<<','<<calls<<','<<insertion<<','<<ordered<<','<<random<<','<<adjacent<<','<<span<<','
        <<moveTime<<','<<removal<<','<<remaining<<','<<table.blocks()<<','<<meter.live<<','<<meter.peak<<','
        <<blob.size()<<','<<save<<','<<load<<','<<copy.live<<','<<copy.peak<<','<<(a^b^c^d)<<'\n';
}
template<int B> void edges() {
    Meter meter;
    Index<B> table(meter);
    vector<Point> cases;
    for(int64_t x:array<int64_t,10>{INT64_MIN,-65537,-65536,-257,-256,-1,0,1,65536,INT64_MAX}) {
        Point p{x,x,x};
        for(int level=0;level<=48;++level) check(origin(p,level)[0]==floorAt(x,level));
        auto q=p;
        check(offset(q,0,1)==(x!=INT64_MAX));
        check(offset(q,1,-1)==(x!=INT64_MIN));
        cases.push_back(p);
        table.insert(p,Id(cases.size()));
    }
    Index<B> copy(meter);
    copy.decode(table.encode(cases.size()));
    for(Id i=0;i<cases.size();++i) check(copy.lookup(cases[i])==i+1);
}
// Independent static range-count experiment. Skip common prefixes and
// allocate only occupied branches. All layouts use the same signed cells
// and return exact counts inside aligned cubes at the common levels.
struct Hierarchy {
    struct Node {
        Id sample,count,first,children;
        uint16_t label,width;
    };
    int bits;
    pmr::vector<Node> nodes;
    pmr::vector<Point> points;
    Hierarchy(int bits,Meter *m):bits(bits),nodes(m),points(m){}
    int width(Point a,Point b) const {
        uint64_t difference=0;
        for(int d=0;d<3;++d) difference|=uint64_t(a[d])^uint64_t(b[d]);
        return ((64-countl_zero(difference)+bits-1)/bits)*bits;
    }
    uint16_t digit(Point p,int shift) const {
        unsigned label=0;
        for(auto x:p) label=(label<<bits)|unsigned((uint64_t(x)>>shift)&((1u<<bits)-1));
        return uint16_t(label);
    }
    void split(Id index) {
        auto n=nodes[index];
        if(n.count==1) return;
        int w=width(points[n.sample],points[n.sample+n.count-1]);
        check(w>0);
        Id begin=Id(nodes.size());
        for(Id i=n.sample;i<n.sample+n.count;) {
            auto label=digit(points[i],w-bits);
            Id lo=i++;
            while(i<n.sample+n.count && digit(points[i],w-bits)==label) ++i;
            nodes.push_back({lo,i-lo,0,0,label,0});
        }
        Id end=Id(nodes.size());
        nodes[index].first=begin;
        nodes[index].children=end-begin;
        nodes[index].width=uint16_t(w);
        for(Id i=begin;i<end;++i) split(i);
    }
    void build(const vector<Point> &cells) {
        points.assign(cells.begin(),cells.end());
        sort(points.begin(),points.end(),[&](Point a,Point b) {
            int w=width(a,b);
            return w && digit(a,w-bits)<digit(b,w-bits);
        });
        nodes.push_back({0,Id(cells.size()),0,0,0,0});
        split(0);
    }
    Id count(Point p,int level) const {
        auto node=nodes.begin();
        while(node->width>level) {
            auto label=digit(p,node->width-bits);
            auto first=nodes.begin()+node->first,end=first+node->children;
            node=lower_bound(first,end,label,[](const Node &n,uint16_t value){return n.label<value;});
            if(node==end || node->label!=label) return 0;
        }
        // Compare the whole prefix, including all skipped levels.
        return origin(p,level)==origin(points[node->sample],level)?node->count:0;
    }
};
void hierarchyTrials(const Fixture &f,int passes) {
    constexpr int widths[]={1,2,4},common[]={0,4,8,12,16,32,48};
    // Half the probes deliberately cross an octant boundary.
    auto query=[&](size_t i) {
        auto p=f.cells[f.order[i]];
        if(i%2) p[0]=~p[0];
        return p;
    };
    auto n=f.cells.size();
    vector<Id> oracle(n*size(common));
    size_t base=0;
    for(int level:common) {
        map<Point,Id> counts;
        auto key=[&](Point p){for(auto &x:p) x=floorAt(x,level);return p;};
        for(auto p:f.cells) ++counts[key(p)];
        for(size_t i=0;i<n;++i) {
            auto it=counts.find(key(query(i)));
            oracle[base++]=it==counts.end()?0:it->second;
        }
    }
    vector<Id> observed(oracle.size());
    for(int pass=0;pass<passes;++pass) for(int j=0;j<3;++j) {
        int bits=widths[(pass+j)%3];
        Meter meter;
        Hierarchy tree(bits,&meter);
        double build=ns(n,[&]{tree.build(f.cells);});
        double search=ns(oracle.size(),[&] {
            size_t out=0;
            for(int level:common) for(size_t i=0;i<n;++i)
                observed[out++]=tree.count(query(i),level);
        });
        check(observed==oracle);
        cout<<f.name<<','<<pass+1<<','<<n<<','<<bits<<','<<(1<<(bits*3))<<','
            <<tree.nodes.size()<<','<<meter.live<<','<<meter.peak<<','<<build<<','<<search<<'\n';
    }
}
int number(string_view arg,int lo,int hi) {
    int v{};
    auto [end,error]=from_chars(arg.data(),arg.data()+arg.size(),v);
    check(error==errc{} && end==arg.data()+arg.size() && v>=lo && v<=hi);
    return v;
}
}
int main(int argc,char **argv) try {
    bool hierarchy=argc>1 && string_view(argv[1])=="--hierarchy";
    if(hierarchy) {--argc;++argv;}
    check(argc<=3);
    auto n=argc>1?number(argv[1],1024,262144):65536;
    auto passes=argc>2?number(argv[2],1,10):3;
    if(hierarchy) {
        cout<<"layout,pass,records,bits_per_level,fanout,nodes,live_bytes,peak_bytes,build_ns,count_ns\n";
        for(auto layout:{"dense","clusters","scattered"}) hierarchyTrials(Fixture(layout,n),passes);
        return 0;
    }
    edges<8>();edges<6>();edges<4>();edges<2>();edges<1>();
    cout<<"layout,pass,records,directory,bits_per_axis,key_bytes,blocks,object_bytes,key_payload,id_payload,"
          "overhead_bytes,live_bytes,peak_bytes,allocations,insert_ns,ordered_ns,random_ns,neighbour_ns,span_ns,"
          "move_ns,erase_ns,remaining,blocks_after,live_after,peak_after,wire_bytes,encode_ns,decode_ns,"
          "restored_bytes,restore_peak,checksum\n";
    constexpr auto trials=array{&trial<8>,&trial<6>,&trial<4>,&trial<2>,&trial<1>,&trial<2,true>};
    for(auto layout:{"dense","clusters","scattered"}) {
        Fixture f(layout,n);
        for(int p=0;p<passes;++p) for(size_t j=0;j<trials.size();++j)
            trials[(j+p)%trials.size()](f,p+1);
    }
    return 0;
} catch(const std::exception &e) {
    std::cerr<<e.what()<<" (usage: spatial_prefix [--hierarchy] [1024..262144] [1..10])\n";
    return 1;
}
