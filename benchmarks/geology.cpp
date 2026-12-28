#include "geology.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <numeric>

namespace {
using namespace spatial;
using Clock=std::chrono::steady_clock;
void check(bool ok) {
    if(!ok) throw std::runtime_error("geology benchmark check");
}
struct Times {
    std::vector<double> values;
    template<class Op> void run(Op op) {
        auto before=Clock::now();
        op();
        values.push_back(std::chrono::duration<double,std::micro>(Clock::now()-before).count());
    }
    void emit(const Geology &g,const char *phase,const char *name,size_t units,size_t payload,
              std::uint64_t result) {
        std::sort(values.begin(),values.end());
        auto n=values.size();
        auto pct=[&](size_t p){return values[(n*p+99)/100-1];};
        std::cout<<phase<<','<<name<<','<<g.extent()<<','<<g.depth()<<','<<n<<','<<units<<','
            <<g.count()<<','<<payload<<','<<g.storageBytes()<<','<<g.checkpoint().size()<<','<<result
            <<','<<std::accumulate(values.begin(),values.end(),0.)/n<<','<<pct(95)<<','<<pct(99)<<','
            <<values.back()<<'\n';
    }
};

void extent(int width,int depth) {
    Geology g(width,depth);
    Times cold;
    for(int i=0;i<128;++i) cold.run([&]{g=Geology(width,depth);});
    cold.emit(g,"start","provider",1,0,g.seed());
    // Equal work across extents. The same 256 positions include an
    // approach from the west, a crossing of the scarp and the plateau.
    std::array<Geology::Column,256> columns;
    Times prepare,read,direct;
    std::uint64_t score=0,control=0;
    for(int pass=0;pass<64;++pass) {
        prepare.run([&] {
            for(int i=0;i<256;++i) columns[i]=g.column(i-128,i/2-36);
        });
        read.run([&] {
            for(auto &c:columns) score+=unsigned(g.sample(c,pass+20));
        });
        direct.run([&] {
            for(int i=0;i<256;++i) control+=unsigned(g.sample(i-128,pass+20,i/2-36));
        });
    }
    check(score==control);
    prepare.emit(g,"probe","generate",256,sizeof(columns),score);
    read.emit(g,"probe","retained",256,sizeof(columns),score);
    direct.emit(g,"probe","direct",256,0,control);

    // Traverse every metre along the diagonal in 250 m batches. No
    // generated region cache survives each batch.
    for(bool deep:{false,true}) {
        Times trip;
        size_t sum=0;
        for(int i=-width/2;i<width/2;i+=250)
            trip.run([&] {
                for(int x=i;x<i+250;++x) {
                    if(deep) sum+=unsigned(g.sample(x,-70,x));
                    else sum+=unsigned(g.surface(x,x)+depth);
                }
            });
        trip.emit(g,"journey",deep?"underground":"surface",250,0,sum);
    }
    Times bore;
    size_t sum=0;
    for(int i=0;i<128;++i) {
        auto c=g.column(i-64,i);
        bore.run([&] {
            for(int y=-depth;y<0;++y) sum+=unsigned(g.sample(c,y));
        });
    }
    bore.emit(g,"bore","retained",depth,sizeof(Geology::Column),sum);
}

void window(const char *name,int x,int y,int z,unsigned n) {
    Geology g;
    for(unsigned k=0;k<n;++k)
        check(g.dig(-1600+int(k%1600),-230,-500+int(k/1600)));
    Times volume,compact,indexing,query,pointwise;
    std::vector<Fragment> parts;
    std::vector<Rock> raw(4096);
    size_t indexed=0,hits=0,solid=0;
    for(int repeat=0;repeat<48;++repeat) {
        std::array<Rock,4096> reference;
        pointwise.run([&] {
            for(int k=0;k<16;++k) for(int i=0;i<16;++i) {
                auto c=g.column(x+i,z+k);
                for(int j=0;j<16;++j) reference[i+16*(j+16*k)]=g.sample(c,y+j);
            }
        });
        volume.run([&]{g.fill(x,y,z,16,16,16,raw);});
        check(std::equal(raw.begin(),raw.end(),reference.begin()));
        solid=std::count_if(raw.begin(),raw.end(),Geology::solid);
        compact.run([&]{parts=g.fragments(x,y,z,16,16,16);});
        std::shared_ptr<const Obstacles> index;
        indexing.run([&] {
            Scene scene;
            for(auto [box,kind]:parts)
                gridBox(scene,box,unsigned(scene.items.size()+1),unsigned(kind));
            index=std::make_shared<Obstacles>(scene);
        });
        indexed=index->storageBytes();
        size_t subtotal=0;
        query.run([&] {
            for(int i=0;i<256;++i) {
                Vec p{x+.5+i%16,y+.5+repeat%16,z+.5+i/16};
                subtotal+=index->candidates({p,p}).value();
            }
        });
        size_t expected=0;
        for(int i=0;i<256;++i) expected+=g.solid(raw[i%16+16*(repeat%16)+256*(i/16)]);
        check(subtotal==expected);
        hits+=subtotal;
    }
    pointwise.emit(g,"sample",name,4096,raw.size(),solid);
    volume.emit(g,"cells",name,4096,raw.size(),solid);
    compact.emit(g,"fragments",name,4096,parts.size()*sizeof(Fragment),parts.size());
    indexing.emit(g,"obstacles",name,parts.size(),indexed,solid);
    query.emit(g,"lookup",name,256,indexed,hits);
}
// Materialize and retire separate pages along a fixed route. The logical
// terrain never changes. Hold each complete set until the end of the pass.
void resident(unsigned pages) {
    Geology g;
    Times prepare,lookup,drop;
    std::vector<std::shared_ptr<const Obstacles>> loaded;
    loaded.reserve(pages);
    size_t bytes=0,hits=0;
    for(unsigned trial=0;trial<8;++trial) {
        bytes=0;
        for(unsigned i=0;i<pages;++i) {
            int x=-32+16*int(i%4),z=-512+16*int(i/4);
            prepare.run([&] {
                auto parts=g.fragments(x,45,z,16,16,16);
                Scene scene;
                for(auto [box,kind]:parts)
                    gridBox(scene,box,unsigned(scene.items.size()+1),unsigned(kind));
                loaded.push_back(std::make_shared<Obstacles>(scene));
            });
            bytes+=loaded.back()->storageBytes();
        }
        lookup.run([&] {
            for(unsigned i=0;i<pages;++i) {
                Vec p{-31.5+16*(i%4),53.5,-511.5+16*(i/4)};
                hits+=loaded[i]->candidates({p,p}).value();
            }
        });
        drop.run([&] {loaded.clear();});
    }
    prepare.emit(g,"admit","resident",1,bytes,pages);
    lookup.emit(g,"read","resident",pages,bytes,hits);
    drop.emit(g,"retire","resident",pages,bytes,pages);
}

void edits(unsigned n) {
    Times burst,save,load,replace;
    Geology g;
    std::vector<std::uint8_t> bytes;
    auto edit=[](Geology &owner,unsigned i,bool remove) {
        int x=int((i*673)%3800)-1900,z=int((i*97)%3599)-1800;
        if(remove) check(owner.dig(x,-255,z));
        else check(owner.replace(x,-255,z));
    };
    for(int r=0;r<24;++r) {
        Geology fresh;
        burst.run([&]{for(unsigned i=0;i<n;++i) edit(fresh,i,true);});
        save.run([&]{bytes=fresh.checkpoint();});
        Geology copy;
        load.run([&]{copy=Geology::restore(bytes);});
        check(copy.checkpoint()==bytes && copy.inventory().volume==n);
        replace.run([&]{for(unsigned i=n;i>0;--i) edit(copy,i-1,false);});
        check(!copy.count() && copy.inventory().mass==0);
        g=std::move(fresh);
    }
    auto kg=std::uint64_t(g.inventory().mass);
    burst.emit(g,"excavate","scattered",n,0,kg);
    save.emit(g,"save","scattered",n,bytes.size(),kg);
    load.emit(g,"restore","scattered",n,bytes.size(),kg);
    replace.emit(g,"replace","scattered",n,0,kg);
}

// Local storage comparison only. A tagged 8^3 page holds one constant,
// 512 direct IDs, or a mask with a packed palette and index planes.
// Charge full repacking on every edit. This small candidate has no
// specialized in-place editing or persistent world responsibilities.
using Brick=std::array<std::uint16_t,512>;
struct Page {
    unsigned planes{};
    std::vector<std::uint16_t> words;
    explicit Page(const Brick &b) {
        if(std::all_of(b.begin(),b.end(),[&](auto r){return r==b.front();})) {
            words.push_back(b.front());
            return;
        }
        std::array<std::uint16_t,16> palette{};
        std::array<unsigned char,512> indices{};
        size_t used=0;
        for(size_t i=0;i<512;++i) {
            if(!b[i]) continue;
            size_t code=0;
            while(code<used && palette[code]!=b[i]) ++code;
            if(code==16) {words.assign(b.begin(),b.end());return;}
            if(code==used) palette[used++]=b[i];
            indices[i]=static_cast<unsigned char>(code);
        }
        planes=used<=1?0:used<=2?1:used<=4?2:4;
        size_t start=(1+planes)*32;
        words.resize(start+used);
        std::copy_n(palette.begin(),used,words.begin()+start);
        for(size_t i=0;i<512;++i) if(b[i]) {
            unsigned bit=1u<<(i%16);
            words[i/16]|=bit;
            for(unsigned p=0;p<planes;++p)
                if((indices[i]>>p)&1) words[i/16+32*(1+p)]|=bit;
        }
    }
    std::uint16_t at(size_t i) const {
        if(words.size()==1) return words.front();
        if(words.size()==512) return words[i];
        unsigned bit=1u<<(i%16);
        if(!(words[i/16]&bit)) return 0;
        unsigned index=0;
        for(unsigned p=0;p<planes;++p) if(words[i/16+32*(1+p)]&bit) index|=1u<<p;
        return words[32*(1+planes)+index];
    }
};
void packing(const char *name,Brick b) {
    Geology g;
    Times pack,decode,view,mutate;
    Page page(b);
    size_t bytes=page.words.capacity()*2,score=0,expected=0;
    for(unsigned pass=0;pass<128;++pass) {
        pack.run([&]{page=Page(b);});
        view.run([&] {
            for(unsigned i=0;i<512;++i) expected+=b[(i*91+pass)&511];
        });
        decode.run([&] {
            for(unsigned i=0;i<512;++i) score+=page.at((i*91+pass)&511);
        });
        for(int i=0;i<512;++i) check(page.at(i)==b[i]);
        auto copy=b;
        mutate.run([&] {
            for(unsigned i=0;i<512;++i) copy[i]=page.at(i);
            copy[511]=31;
            page=Page(copy);
        });
        for(int i=0;i<512;++i) check(page.at(i)==copy[i]);
    }
    check(expected==score);
    pack.emit(g,"pack",name,512,bytes,score);
    view.emit(g,"direct16",name,512,sizeof(Brick),score);
    decode.emit(g,"decode",name,512,bytes,score);
    mutate.emit(g,"add_id",name,1,page.words.capacity()*2,score);
}
}

int main() {
    std::cout<<std::setprecision(10)
        <<"phase,case,width_m,depth_m,samples,units,edits,payload_B,owner_B,save_B,result,mean_us,p95_us,p99_us,max_us\n";
    for(int width:{1000,4000,16000,64000}) extent(width,384);
    extent(4000,128);
    extent(4000,1536);
    window("deep",-8,-315,32,0);
    window("sky",-8,520,32,0);
    window("fault",-8,45,46,0);
    window("mouth",-8,62,-8,0);
    window("fault",-8,45,46,1024);
    window("tunnel",-1600,-232,-500,1024);
    for(int n:{1,16,256}) resident(n);
    for(int n:{1,32,512,1024}) edits(n);
    Brick b{};
    packing("air",b);
    b.fill(8);
    packing("stone",b);
    b[0]=0;
    packing("hole",b);
    std::array<Rock,512> seam;
    Geology{}.fill(-4,50,50,8,8,8,seam);
    for(int i=0;i<512;++i) b[i]=unsigned(seam[i]);
    packing("seam",b);
    for(int n:{2,4,16,17}) {
        for(int i=0;i<512;++i) b[i]=1+(i*53+i/17)%n;
        packing(n==2?"two":n==4?"four":n==16?"sixteen":"wide",b);
    }
}
