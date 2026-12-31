#include "address_prefix.hpp"
#include "landscape.hpp"
#include <chrono>
#include <iostream>
#include <numeric>
#include <random>
#include <unordered_map>
#include <memory_resource>
#include <string_view>

namespace {
using namespace spatial;
using namespace spatial::prefix;
using namespace std;
using L=formations::Landscape;
using Clock=chrono::steady_clock;
using Records=vector<Point>;
constexpr unsigned N=256*256;
void check(bool ok) { if(!ok)throw runtime_error("address oracle mismatch"); }
template<class F> double timeNs(size_t count,F f) {
    auto t=Clock::now();
    f();
    return chrono::duration<double,nano>(Clock::now()-t).count()/count;
}
template<class T> size_t bytes(const vector<T> &v){return v.capacity()*sizeof(T);}
Records fixture(string_view name) {
    Records v(N);
    if (name=="incised") {
        L land(Geology(4000,384,3701,3701,true),true,true,L::Recipe::incised);
        for(unsigned i=0;i<N;++i) {
            int x=i%256,z=i/256;
            v[i]={(L::x0+L::pitch*x)*1024,land.station(x,z).elevation*64,(L::z0+L::pitch*z)*1024};
        }
    } else {
        mt19937_64 rng(761);
        for (unsigned i=0;i<N;++i) {
            auto p=i%64;
            if(name=="scatter" || (name=="mixed" && (i/64)%4==0))
                for(auto &x:v[i]) x=unrank(rng());
            else
                v[i]={Cell(i/64)*1024+(p&3),Cell(p/4%4),Cell(p/16)};
        }
    }
    return v;
}
// All layouts address stable slots. Only the array order, not a sorted key,
// supplies record identity. Relocate one slot per group of eight blocks, then restore.
Point moved(Point p) {
    p[1]=unrank(rank(p[1])^(Word{1}<<16));
    return p;
}
struct Flat {
    Records v;
    void build(const Records &r){v=r;}
    Point at(unsigned i)const{return v[i];}
    void change(unsigned i,Point p){v[i]=p;}
    size_t storage()const{return sizeof(*this)+bytes(v);}
};
template<bool direction,bool bitplanes=false> struct Columns {
    array<vector<Word>,3> v;
    vector<conditional_t<bitplanes,Word,uint8_t>> signs;
    void build(const Records &r) {
        for(auto &col:v)col.resize(N);
        if constexpr(direction)signs.resize(bitplanes?3*N/64:N);
        for(unsigned i=0;i<N;++i)change(i,r[i]);
    }
    Point at(unsigned i)const {
        Point p{};
        for(int a=0;a<3;++a) {
            if constexpr(direction){
                bool negative=bitplanes ? bool((signs[i/64*3+a]>>(i%64))&1) : bool(signs[i]&(1<<a));
                p[a]=DirectedCell{negative,v[a][i]}.decode();
            }else p[a]=unrank(v[a][i]);
        }
        return p;
    }
    void change(unsigned i,Point p){
        if constexpr(direction && !bitplanes)signs[i]=0;
        for(int a=0;a<3;++a){
            if constexpr(direction){
                auto x=directed(p[a]);
                v[a][i]=x.magnitude;
                if constexpr(bitplanes){
                    Word &w=signs[i/64*3+a],bit=Word{1}<<(i%64);
                    w=x.negative ? w|bit : w&~bit;
                }else signs[i]|=x.negative<<a;
            }else v[a][i]=rank(p[a]);
        }
    }
    size_t storage()const{return sizeof(*this)+bytes(v[0])+bytes(v[1])+bytes(v[2])+bytes(signs);}
};
struct Stations {
    vector<int16_t> elevation;
    void build(const Records &r) {
        elevation.resize(N);
        for(unsigned i=0;i<N;++i)change(i,r[i]);
    }
    Point at(unsigned i)const {
        return {Cell(L::x0+L::pitch*(i%256))*1024,elevation[i]*64,Cell(L::z0+L::pitch*(i/256))*1024};
    }
    void change(unsigned i,Point p){
        check(p[1]%64==0 && p[1]/64>=INT16_MIN && p[1]/64<=INT16_MAX);
        elevation[i]=int16_t(p[1]/64);
        check(at(i)==p);
    }
    size_t storage()const{return sizeof(*this)+bytes(elevation);}
};

// Exactly 64 slots per block means that a b-bit column needs b words.
// Packing never wraps at the sign seam. A dispersed block falls back
// to explicit 64-bit components as needed.
struct Block {
    array<Word,3> base;
    Levels width;
    vector<Word> data;
    void put(unsigned i,Point p) {
        unsigned start=0;
        for(unsigned a=0;a<3;++a) {
            auto b=width[a],k=start+i*b/64,s=i*b%64;
            Word local=rank(p[a])^base[a];
            check(!(local&~mask(b)));
            if(!b)continue;
            data[k]|=local<<s;
            if(s+b>64)data[k+1]|=local>>(64-s);
            start+=b;
        }
    }
    Point at(unsigned i)const {
        Point p;
        unsigned start=0;
        for(unsigned a=0;a<3;++a){
            auto b=width[a],k=start+i*b/64,s=i*b%64;
            if(!b){
                p[a]=unrank(base[a]);
                continue;
            }
            auto v=data[k]>>s;
            if(s+b>64)v|=data[k+1]<<(64-s);
            p[a]=unrank(base[a]|(v&mask(b)));
            start+=b;
        }
        return p;
    }
    void build(const Point *p,unsigned minimum) {
        array<Word,3> diff{};
        for(unsigned j=1;j<64;++j)
            for(unsigned a=0;a<3;++a) diff[a]|=rank(p[0][a])^rank(p[j][a]);
        unsigned words=0;
        for(unsigned a=0;a<3;++a) {
            width[a]=max(minimum,unsigned(bit_width(diff[a])));
            base[a]=split(p[0][a],width[a]).base;
            words+=width[a];
        }
        vector<Word>(words).swap(data);
        for(unsigned j=0;j<64;++j)put(j,p[j]);
    }
};
struct Packed {
    unsigned minimum;
    bool retain;
    vector<Block> blocks;
    void build(const Records &r){
        blocks.resize(N/64);
        for(unsigned i=0;i<N;i+=64)blocks[i/64].build(r.data()+i,minimum);
    }
    Point at(unsigned i)const{return blocks[i/64].at(i%64);}
    void change(unsigned i,Point p) {
        Block &b=blocks[i/64];
        if(retain) {
            bool fits=true;
            for(unsigned a=0;a<3;++a) fits&=split(p[a],b.width[a]).base==b.base[a];
            if(fits) {
                unsigned start=0;
                for(unsigned a=0;a<3;++a) {
                    auto w=b.width[a],k=start+i%64*w/64,s=i%64*w%64;
                    if(!w)continue;
                    b.data[k]&=~(mask(w)<<s);
                    if(s+w>64)b.data[k+1]&=~(mask(w)>>(64-s));
                    start+=w;
                }
                b.put(i%64,p);
                return;
            }
        }
        array<Point,64> temp;
        for(unsigned j=0;j<64;++j)temp[j]=b.at(j);
        temp[i%64]=p;
        b.build(temp.data(),minimum);
    }
    size_t storage()const {
        size_t n=sizeof(*this)+bytes(blocks);
        for(auto &block:blocks)n+=bytes(block.data);
        return n;
    }
};
void storage(string_view name,const Records &r,span<const unsigned> order,int pass) {
    vector<unsigned> changes;
    vector<bool> changed(N);
    for(unsigned j=0;j<N/512;++j){
        unsigned i=(8*j+j%8)*64+j%64;
        changed[i]=true;
        changes.push_back(i);
    }
    auto run=[&](string_view kind,auto table,unsigned width=64) {
        auto build=timeNs(N,[&]{table.build(r);});
        auto initial=table.storage();
        for(unsigned i=0;i<N;++i)check(table.at(i)==r[i]);
        Word hash=0;
        auto consume=[&](unsigned i){
            auto p=table.at(i);
            hash+=rank(p[0])^rotl(rank(p[1]),17)^rotl(rank(p[2]),41);
        };
        auto scan=timeNs(N,[&]{for(unsigned i=0;i<N;++i)consume(i);});
        auto random=timeNs(N,[&]{for(auto i:order)consume(i);});
        auto phase=[&](bool restore) {
            double ns=timeNs(changes.size(),[&]{
                for(unsigned i:changes)table.change(i,restore?r[i]:moved(r[i]));
            });
            for(unsigned i=0;i<N;++i)check(table.at(i)==(!restore && changed[i] ? moved(r[i]):r[i]));
            return ns;
        };
        double move=phase(false);
        auto after=table.storage();
        double back=phase(true);
        cout<<name<<','<<pass<<','<<kind<<','<<width<<','<<initial<<','<<build<<','<<scan<<','<<random
            <<','<<move<<','<<after<<','<<back<<','<<table.storage()<<','<<hash<<'\n';
    };
    run("flat",Flat{});
    run("columns",Columns<false>{});
    run("directions",Columns<true>{});
    run("signplanes",Columns<true,true>{});
    if(name=="incised")run("station",Stations{},16);
    for(unsigned min:{0,4,8,12,16,20,24,28,32,36,48,64})run("repack",Packed{min,false,{}},min);
    run("retain",Packed{0,true,{}},0);
}

// Spatial key comparisons count points, never occupied volume.
// Interleave groups of 8 bits across a high-word-first 192-bit key.
constexpr auto spread=[] {
    array<Word,256> t{};
    for (unsigned n=0;n<256;++n)
        for(unsigned i=0;i<8;++i)t[n]|=Word((n>>i)&1)<<(3*i);
    return t;
}();
using Key=array<Word,3>;
Word digit(Word x,Word y,Word z,unsigned b) {
    return spread[(x>>b)&255] | spread[(y>>b)&255]<<1 | spread[(z>>b)&255]<<2;
}
Key key(Point p) {
    Key k{};
    for(unsigned i=0;i<8;++i) {
        Word next=digit(rank(p[0]),rank(p[1]),rank(p[2]),i*8);
        unsigned w=2-i*24/64,b=i*24%64;
        k[w]|=next<<b;
        if(b>40)k[w-1]|=next>>(64-b);
    }
    return k;
}
// Bounded non-negative coordinates only. Reject any narrowing.
Word local(Point p) {
    constexpr Word limit=1<<21;
    check(Word(p[0])<limit && Word(p[1])<limit && Word(p[2])<limit);
    return digit(p[0],p[1],p[2],0) | digit(p[0],p[1],p[2],8)<<24 |
        digit(p[0],p[1],p[2],16)<<48;
}
template<class T,T(*encode)(Point)>struct Sorted {
    vector<T> keys;
    void build(span<const Point> r){
        keys.resize(r.size());
        transform(r.begin(),r.end(),keys.begin(),encode);
        sort(keys.begin(),keys.end());
    }
    void update(span<const Point>,span<const Point> r){build(r);}
    size_t count(Point p,unsigned b)const {
        auto q=origin(p,{b,b,b});
        auto first=lower_bound(keys.begin(),keys.end(),encode(q));
        // Aligned ranks have b zero low bits. Even the full root ends
        // at UINT64_MAX, with no signed addition or exclusive endpoint.
        for(auto &x:q)x=unrank(rank(x)+mask(b));
        return upper_bound(first,keys.end(),encode(q))-first;
    }
    size_t storage()const{return sizeof(*this)+bytes(keys);}
};
struct Meter final : pmr::memory_resource {
    size_t live{};
    void *do_allocate(size_t n,size_t a)override{
        void *p=pmr::new_delete_resource()->allocate(n,a);
        live+=n;
        return p;
    }
    void do_deallocate(void *p,size_t n,size_t a)override{
        live-=n;
        pmr::new_delete_resource()->deallocate(p,n,a);
    }
    bool do_is_equal(const memory_resource &r)const noexcept override{return &r==this;}
};
struct Hash {
    size_t operator()(Point p)const{
        // Mix odd multiples before combining axes, including aligned
        // coordinates that would all land in the same low-bit bucket.
        auto mix=[](Word v){v*=0x9e3779b97f4a7c15ULL;return v^(v>>32);};
        return mix(p[0])^rotl(mix(p[1]),11)^rotl(mix(p[2]),23);
    }
};
// Sparse directories sample a bounded section of the address hierarchy.
// No node is needed above the 20-bit roots or below the 8-bit leaves.
template<unsigned Step>struct Counts {
    using Level=pmr::unordered_map<Point,unsigned,Hash>;
    Meter meter;
    vector<Level> levels;
    void build(span<const Point> r){
        levels.reserve(12/Step+1);
        for(unsigned b=8;b<=20;b+=Step){
            auto &index=levels.emplace_back(&meter);
            for(auto p:r)++index[origin(p,{b,b,b})];
        }
    }
    void update(span<const Point> old,span<const Point> r){
        for(unsigned i=0;i<N;++i){
            auto sizes=common(old[i],r[i]);
            auto end=*max_element(sizes.begin(),sizes.end());
            for(unsigned b=8;b<=20 && b<end;b+=Step){
                auto &m=levels[(b-8)/Step];
                auto pos=m.find(origin(old[i],{b,b,b}));
                check(pos!=m.end());
                if(!--pos->second)m.erase(pos);
                ++m[origin(r[i],{b,b,b})];
            }
        }
    }
    size_t count(Point p,unsigned b)const{
        auto &m=levels[(b-8)/Step];
        auto pos=m.find(origin(p,{b,b,b}));
        return pos==m.end()?0:pos->second;
    }
    size_t storage()const{return sizeof(*this)+bytes(levels)+meter.live;}
};
struct Query{Point p;unsigned bits;};
vector<size_t> oracle(const Records &r,const vector<Query>&queries) {
    // Independent floor division and tuple counts for populated ranges.
    map<pair<Point,unsigned>,size_t> m;
    auto group=[](Point p,unsigned b){
        Cell size=Cell{1}<<b;
        for(auto &x:p)x=x/size-(x%size<0);
        return pair{p,b};
    };
    for(unsigned b:{8,12,16,20})for(auto p:r)++m[group(p,b)];
    vector<size_t> output;
    for(auto q:queries)output.push_back(m[group(q.p,q.bits)]);
    return output;
}
void indexes(string_view name,const Records &r,span<const unsigned> order) {
    auto next=r;
    for(unsigned i=0;i<N;i+=8)next[i]=moved(next[i]);
    vector<Query> queries;
    for(unsigned j=0;j<N;++j){
        auto p=r[order[j]];
        if(j%3==0)p[2]=unrank(rank(p[2])^0x80000);
        if(j%3==1)p=moved(p);
        queries.push_back({p,8+4*(j%4)});
    }
    auto original=oracle(r,queries),changed=oracle(next,queries);
    for(int pass=1;pass<=3;++pass){
        auto run=[&]<typename Index>(string_view kind) {
            Index idx;
            auto build=timeNs(N,[&]{idx.build(r);});
            if constexpr(is_same_v<Index,Sorted<Key,key>>) {
                check(idx.count({INT64_MIN,0,INT64_MAX},64)==r.size());
                bool rejected=false;
                try {idx.count({},65);} catch(const invalid_argument &) {rejected=true;}
                check(rejected);
            }
            size_t initial=idx.storage();
            vector<size_t> observed(N);
            auto probe=[&](const vector<size_t> &expected){
                auto cost=timeNs(N,[&]{
                    for(unsigned i=0;i<N;++i)
                        observed[i]=idx.count(queries[i].p,queries[i].bits);
                });
                check(expected==observed);
                return cost;
            };
            auto first=probe(original);
            auto change=timeNs(N/8,[&]{idx.update(r,next);});
            auto second=probe(changed);
            cout<<name<<','<<pass<<','<<kind<<','<<initial<<','<<build<<','<<first<<','<<change<<','
                <<idx.storage()<<','<<second<<','<<accumulate(observed.begin(),observed.end(),Word{})<<'\n';
        };
        run.template operator()<Sorted<Key,key>>("morton192");
        if(name=="incised"||name=="cluster")run.template operator()<Sorted<Word,local>>("morton63");
        run.template operator()<Counts<1>>("radix8");
        run.template operator()<Counts<2>>("radix64");
        run.template operator()<Counts<4>>("radix4096");
    }
}

// Quarter turns keep all boxes axis aligned and exactly representable,
// so the rebuilt control answers the same exact geometry question.
void frameRuns() {
    constexpr int count=64, poses=48;
    Scene crate;
    for(int i=0;i<count*count;++i){
        Vec a{(i%count)*.25,0,(i/count)*.25};
        crate.items.push_back({unsigned(i+1),Box{a,a+Vec{.125,.25,.125}},1});
    }
    constexpr array<Vec,4> turns{{{1,0,0},{0,0,-1},{-1,0,0},{0,0,1}}};
    vector<Rigid> frames;
    for(int i=0;i<poses;++i)
        frames.push_back({{double(i),0,double(-i)},turns[i%4],{0,1,0},turns[(i+3)%4]});
    for(int rays:{16,512})for(int pass=1;pass<=3;++pass)for(bool keep:{false,true}){
        const auto t=Clock::now();
        ObstacleField field;
        if(keep){
            field.place(make_shared<Obstacles>(crate),{},1);
            field.prepareMotion();
        }
        auto us=[](auto from){return chrono::duration<double,micro>(Clock::now()-from).count();};
        double setup=us(t),move=0,query=0;
        for(auto f:frames){
            auto s=Clock::now();
            if(keep)field.relocate(1,f);
            else {
                Scene world=crate;
                for(auto &item:world.items){
                    auto &b=get<Box>(item.shape);
                    auto a=f.point(b.lo),c=f.point(b.hi);
                    b={{min(a.x,c.x),a.y,min(a.z,c.z)},{max(a.x,c.x),c.y,max(a.z,c.z)}};
                }
                field={};
                field.place(make_shared<Obstacles>(world),{},1);
            }
            move+=us(s);
            s=Clock::now();
            for(int j=0;j<rays;++j){
                unsigned id=j*157%(count*count);
                auto hit=field.first(f.point({(id%count)*.25+.0625,1,(id/count)*.25+.0625}),{0,-1,0},2);
                check(hit.complete && hit.closestKnown && hit.closestKnown->id==id+1 && hit.closestKnown->metres==.75);
            }
            query+=us(s);
        }
        cout<<pass<<','<<rays<<','<<(keep?"retain":"rebuild")<<','<<setup<<','<<move/poses<<','
            <<query/poses<<','<<(move+query+setup)/poses<<'\n';
    }
}
}
int main(int argc,char **argv) try {
    string_view mode=argc==2?argv[1]:"";
    if(mode=="frames"){
        cout<<"pass,rays,approach,setup_us,move_us,query_us,amortized_us\n";
        frameRuns();
        return 0;
    }
    if(mode=="storage")
        cout<<"layout,pass,format,min_width,bytes,build_ns,scan_ns,random_ns,move_ns,moved_bytes,return_ns,final_bytes,checksum\n";
    else if(mode=="index")
        cout<<"layout,pass,index,bytes,build_ns,query_ns,change_ns,updated_bytes,updated_query_ns,checksum\n";
    else throw invalid_argument("usage: sx_address_bench storage|index|frames");
    vector<unsigned> order(N);
    iota(order.begin(),order.end(),0);
    shuffle(order.begin(),order.end(),mt19937_64(17));
    for(auto name:{"cluster","incised","mixed","scatter"}){
        auto v=fixture(name);
        if(mode=="storage")for(int i=1;i<=3;++i)storage(name,v,order,i);
        else indexes(name,v,order);
    }
} catch(const exception &e){cerr<<e.what()<<'\n';return 1;}
