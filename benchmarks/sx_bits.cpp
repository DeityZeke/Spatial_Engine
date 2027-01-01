#include "sx_bits.hpp"
#include "geology.hpp"
#include <algorithm>
#include <chrono>
#include <cstring>
#include <iostream>
#include <random>
#include <span>
#include <string>
#include <vector>
#ifdef SX_BITS_GPU
#include "preview.hpp"
#endif
#if defined(__x86_64__) && (defined(__clang__) || defined(__GNUC__))
#define SX_X86
#endif

namespace {
using namespace sx_bits;
using Words=std::vector<Word>;
using Clock=std::chrono::steady_clock;
void check(bool ok) {
    if(!ok)throw std::runtime_error("SX1 mismatch");
}
struct Samples {
    std::vector<double> times;
    void add(double us) {times.push_back(us);}
    void run(auto op) {
        auto start=Clock::now();
        op();
        add(std::chrono::duration<double,std::micro>(Clock::now()-start).count());
    }
    double p(int percentile=50) {
        if(times.empty())return 0;
        std::sort(times.begin(),times.end());
        return times[(percentile*times.size()+99)/100-1];
    }
};
struct Run {
    std::string fixture;
    size_t pages{};
    void emit(std::string method,size_t bytes,size_t result,Samples &measure,
              double prepare=0,double upload=0,double compute=0,double wait=0,size_t copied=0) const {
        std::cout<<fixture<<','<<pages<<','<<method<<','<<bytes<<','<<result<<','
            <<measure.times.size()<<','<<prepare<<','<<measure.p()<<','<<measure.p(95)<<','
            <<upload<<','<<compute<<','<<wait<<','<<copied<<'\n';
    }
};

using Pages=std::vector<Page>;
struct Planes {
    size_t n;
    Words data;
    explicit Planes(size_t count):n(count),data(8*n) {}
    void set(size_t i,const Page &page,Word query) {
        Evidence e(page);
        data[i]=e.coverage.known;
        data[n+i]=e.coverage.possible;
        data[2*n+i]=e.coverage.full;
        for(unsigned p=0;p<4;++p)data[(3+p)*n+i]=e.id[p];
        data[7*n+i]=query;
    }
};
// Query every candidate for material six, retaining all unresolved bits.
static_assert(int(spatial::Rock::limestone)==6);
inline Word one(const Word *a,size_t n) {
    return a[7*n]&(~a[0]|(a[n]&~a[3*n]&a[4*n]&a[5*n]&~a[6*n]));
}
void scalar(const Word *a,Word *b,size_t n) {
#ifdef __clang__
#pragma clang loop vectorize(disable) interleave(disable)
#endif
    for(size_t i=0;i<n;++i)b[i]=one(a+i,n);
}
void automatic(const Word *a,Word *b,size_t n) {
    for(size_t i=0;i<n;++i)b[i]=one(a+i,n);
}
#ifdef SX_X86
// Compiler vectors confined to dispatched functions. memcpy accepts
// arbitrary vector alignment. Keep a scalar tail for partial batches.
template<class V> __attribute__((always_inline)) inline void vectorLoop(const Word *a,Word *b,size_t n) {
    constexpr size_t lanes=sizeof(V)/sizeof(Word);
    size_t i=0;
    for(;i+lanes<=n;i+=lanes) {
        V v[8];
        for(int p:{0,1,3,4,5,6,7})std::memcpy(v+p,a+n*p+i,sizeof(V));
        V matches=v[7]&(~v[0]|(v[1]&~v[3]&v[4]&v[5]&~v[6]));
        std::memcpy(b+i,&matches,sizeof(V));
    }
    for(;i<n;++i)b[i]=one(a+i,n);
}
template<unsigned bytes> using Vec=Word __attribute__((vector_size(bytes)));
__attribute__((target("avx2"))) void avx2(const Word *a,Word *b,size_t n) {
    vectorLoop<Vec<32>>(a,b,n);
}
__attribute__((target("avx512f"))) void wide(const Word *a,Word *b,size_t n) {
    vectorLoop<Vec<64>>(a,b,n);
}
#endif

#ifdef SX_BITS_GPU
void gpuCases(const Run &r,const Planes &planes,const Words &expected,const char *shader) {
    using Vulkan=preview::Vulkan;
    check(planes.n*2<=Vulkan::width*Vulkan::height);
    std::vector<uint32_t> packed(3+planes.data.size()*2);
    auto n=planes.n;
    auto halves=unsigned(n*2);
    packed[0]=halves;
    packed[1]=packed[2]=1;
    static_assert(std::endian::native==std::endian::little);
    Samples staging;
    staging.run([&]{std::memcpy(packed.data()+3,planes.data.data(),planes.data.size()*8);});
    // Keep preview's device identification in stderr for CSV consumers.
    auto open=[&] {
#ifndef ASLW_DIAGNOSTICS
        struct Redirect {
            std::streambuf *original=std::cout.rdbuf(std::cerr.rdbuf());
            ~Redirect(){std::cout.rdbuf(original);}
        } redirect;
#endif
        return Vulkan(shader,nullptr,{},nullptr,packed.size());
    };
    auto gpu=open();
    std::span<const uint32_t> all=packed;
    auto verify=[&](const Word *truth) {
        auto read=gpu.draw({}, {}, {});
        check(std::memcmp(read.data(),truth,n*8)==0);
    };
    auto upload=[&](std::span<const Vulkan::Write> writes){gpu.uploadWords(writes);};
    Vulkan::Write complete{0,all};
    upload({&complete,1});
    verify(expected.data());
    // Invalidate geometry under the same current footprint. A mismatch
    // must propagate every footprint bit including known air.
    packed[2]=2;
    Vulkan::Write header{0,all.first(3)};
    upload({&header,1});
    verify(planes.data.data()+7*n);
    packed[1]=2;
    Words readback(n);
    for(int mode:{0,1,2}) {
        // Replace or retain the projection. In the patch case the first
        // page alternates between known empty and unresolved each frame.
        Samples total,copy,compute,wait;
        size_t bytes=mode==0?all.size_bytes():mode==1?7*8+12:0;
        std::vector<Vulkan::Write> writes;
        if(!mode)writes.push_back(complete);
        if(mode==1)for(unsigned p=0;p<7;++p) {
            unsigned first=3+p*halves;
            writes.push_back({first,all.subspan(first,2)});
        }
        if(mode==1)writes.push_back(header);
        copy.times.reserve(24);
        Words truth=expected;
        for(int repeat=0;repeat<24;++repeat) {
            if(mode==1) {
                for(auto part:writes)if(part.first)packed[part.first]=packed[part.first+1]=0;
                if(repeat%2)packed[3]=packed[4]=~0u;
                packed[1]=packed[2]=unsigned(repeat+3);
                truth[0]=repeat%2?0:planes.data[7*n];
            }
            total.run([&] {
                if(!writes.empty())copy.run([&]{upload(writes);});
                auto out=gpu.draw({}, {}, {});
                std::memcpy(readback.data(),out.data(),n*8);
            });
            auto stats=gpu.retire();
            wait.add(stats.waitMs*1000);
            compute.add(stats.computeMs*1000);
            check(readback==truth);
        }
        r.emit(mode==0?"vk_full":mode==1?"vk_patch":"vk_retained",gpu.allocatedBytes(),
               n*8,total,mode==0?staging.p():0,copy.p(),compute.p(),wait.p(),bytes);
        if(mode==1) {
            packed[1]=packed[2]=27;
            std::memcpy(packed.data()+3,planes.data.data(),planes.data.size()*8);
            upload({&complete,1});
        }
    }
}
#endif

void filter(const Run &r,const Pages &pages,const char *shader) {
    size_t n=pages.size();
    std::mt19937_64 gen(1234);
    Words q(n),truth(n),out(n);
    for(auto &v:q)v=gen();
    auto direct=[&](Words &dst) {
        for(size_t i=0;i<n;++i) {
            Word row{};
            for(int j=0;j<64;++j) {
                Cell m=pages[i][j]&15;
                row|=Word(m==unknown || m==6)<<j;
            }
            dst[i]=row&q[i];
        }
    };
    direct(truth);
    auto trial=[&](const char *name,size_t bytes,auto query,double prepare=0.) {
        Samples s;
        for(int k=0;k<21;++k) {
            s.run([&]{query(out);});
            check(out==truth);
        }
        r.emit(name,bytes,n*8,s,prepare);
    };
    trial("cells",n*72,direct);
    // Four 16-cell chunks per 4^3 page. As in R-C1, compare the low
    // bit of each nibble and preserve the discrete query order.
    Words nibbles(n*4);
    auto packedFilter=[&](Words &dst) {
        constexpr Word step=0x1111111111111111ull;
        auto equal=[](Word delta) {
            delta|=delta>>2;
            return ~(delta|(delta>>1));
        };
        for(size_t i=0;i<n;++i) {
            Word matches=0;
            for(unsigned k=0;k<4;++k) {
                auto v=nibbles[4*i+k];
                Word m=(equal(v^(6*step))|equal(~v))&step;
                m=(m|(m>>3))&0x0303030303030303ull;
                m=(m|(m>>6))&0x000f000f000f000full;
                m=(m|(m>>12))&0x000000ff000000ffull;
                matches|=((m|(m>>24))&65535)<<(16*k);
            }
            dst[i]=matches&q[i];
        }
    };
    Samples pack4;
    for(int rep=0;rep<9;++rep) {
        pack4.run([&] {
            for(size_t i=0;i<n;++i)for(unsigned k=0;k<4;++k) {
                Word v{};
                for(unsigned j=0;j<16;++j)v|=Word(pages[i][16*k+j]&15)<<(4*j);
                nibbles[i*4+k]=v;
            }
        });
        packedFilter(out);
        check(out==truth);
    }
    trial("nibbles",n*40,packedFilter,pack4.p());
    Words dedicated(n);
    Samples prep;
    for(int rep=0;rep<9;++rep) {
        prep.run([&] {
            for(size_t i=0;i<n;++i) {
                Word bits{};
                for(int j=0;j<64;++j) {
                    Cell v=pages[i][j];
                    if(v==unknown || v==6 || v==(partial|6))bits|=Word{1}<<j;
                }
                dedicated[i]=bits;
            }
        });
        for(size_t i=0;i<n;++i)check((dedicated[i]&q[i])==truth[i]);
    }
    trial("single_mask",n*16,[&](Words &dst){
        for(size_t i=0;i<n;++i)dst[i]=dedicated[i]&q[i];
    },prep.p());
    Planes planes(n);
    Samples packing;
    for(int rep=0;rep<9;++rep) {
        packing.run([&] {
            for(size_t i=0;i<n;++i)planes.set(i,pages[i],q[i]);
        });
        scalar(planes.data.data(),out.data(),n);
        check(out==truth);
    }
    auto run=[&](const char *name,void (*fn)(const Word*,Word*,size_t)) {
        trial(name,n*64,[&](Words &dst){fn(planes.data.data(),dst.data(),n);},packing.p());
    };
    run("scalar",scalar);
    run("auto",automatic);
#ifdef SX_X86
    run("sse2",vectorLoop<Vec<16>>);
    if(__builtin_cpu_supports("avx2"))run("avx2",avx2);
    if(__builtin_cpu_supports("avx512f"))run("avx512",wide);
#endif
#ifdef SX_BITS_GPU
    if(shader)gpuCases(r,planes,truth,shader);
#else
    (void)shader;
#endif
}

// A Morton position orders siblings contiguously. Each aligned range of
// edge^3 bits is one actual cube. Preserve this order in the output list.
size_t morton(unsigned x,unsigned y,unsigned z) {
    auto spread=[](unsigned v) {
        size_t out=0;
        for(unsigned k=0;k<8;++k)out|=size_t((v>>k)&1)<<(k*3);
        return out;
    };
    return spread(x)|(spread(y)<<1)|(spread(z)<<2);
}
using List=std::vector<unsigned>;
void enumerate(const Run &r,const std::vector<Cell> &occupied) {
    size_t n=occupied.size();
    List reference,out;
    Words mask(n/64);
    for(size_t i=0;i<n;++i)if(occupied[i]) {
        reference.push_back(unsigned(i));
        mask[i/64]|=Word{1}<<(i%64);
    }
    out.reserve(n);
    auto trial=[&](std::string name,size_t bytes,auto op,double prep=0.) {
        Samples s;
        for(int k=0;k<15;++k) {
            out.clear();
            s.run(op);
            check(out==reference);
        }
        r.emit(name,bytes,out.size()*4,s,prep);
    };
    trial("byte_scan",n,[&]{
        for(size_t i=0;i<n;++i)if(occupied[i])out.push_back(unsigned(i));
    });
    auto visit=[&](size_t i) {
        for(Word w=mask[i];w;w&=w-1)
            out.push_back(unsigned(i*64+std::countr_zero(w)));
    };
    trial("bits4",mask.size()*8,[&]{
        for(size_t i=0;i<mask.size();++i)visit(i);
    });
    // Retain a packed directory, one candidate-present bit per tile.
    for(unsigned edge:{4,8,16,32}) {
        size_t words=edge*edge*edge/64;
        Words directory(mask.size()/words/64);
        check(!directory.empty() && directory.size()*64*words==mask.size());
        Samples prep;
        for(int k=0;k<9;++k) {
            prep.run([&] {
                for(size_t i=0;i<directory.size();++i) {
                    Word top{};
                    for(size_t j=0;j<64;++j) {
                        Word any{};
                        for(size_t m=0;m<words;++m)any|=mask[(64*i+j)*words+m];
                        top|=Word(any!=0)<<j;
                    }
                    directory[i]=top;
                }
            });
            check((std::count(directory.begin(),directory.end(),0)==std::ptrdiff_t(directory.size()))==out.empty());
        }
        trial("summary"+std::to_string(edge),(mask.size()+directory.size())*8,[&]{
            for(size_t i=0;i<directory.size();++i)
                for(Word w=directory[i];w;w&=w-1) {
                    size_t begin=(64*i+std::countr_zero(w))*words;
                    for(size_t j=begin;j<begin+words;++j)visit(j);
                }
        },prep.p());
    }
}

// Count known clear targets adjacent to a known full cell. Exclude every
// unavailable location and all exterior neighbours.
void frontier(const Run &r,const Pages &pages,int side) {
    int tiles=side/4;
    auto coverage=[](const Page &p) {
        Coverage c;
        for(unsigned i=0;i<64;++i) {
            c.known|=Word(p[i]!=unknown)<<i;
            c.possible|=Word(p[i]!=0 && p[i]!=unknown)<<i;
            c.full|=Word(p[i]!=0 && p[i]<unknown)<<i;
        }
        return c;
    };
    std::vector<Coverage> evidence(pages.size());
    auto page=[&](int x,int y,int z){return x+tiles*(y+tiles*z);};
    auto cell=[&](int x,int y,int z)->Cell {
        if(x<0 || y<0 || z<0 || x>=side || y>=side || z>=side)return unknown;
        return pages[page(x/4,y/4,z/4)][index(x%4,y%4,z%4)];
    };
    auto full=[&](int x,int y,int z) {
        auto m=cell(x,y,z);
        return m>0 && m<unknown;
    };
    Words direct(pages.size()),gather(pages.size());
    Samples scan,word,prep;
    for(int trial=0;trial<7;++trial) {
        prep.run([&]{
            std::transform(pages.begin(),pages.end(),evidence.begin(),coverage);
        });
        scan.run([&]{
            std::fill(direct.begin(),direct.end(),0);
            for(int z=0;z<side;++z)for(int y=0;y<side;++y)for(int x=0;x<side;++x)
                if(!cell(x,y,z) && (full(x-1,y,z) || full(x+1,y,z) || full(x,y-1,z) ||
                    full(x,y+1,z) || full(x,y,z-1) || full(x,y,z+1)))
                    direct[page(x/4,y/4,z/4)]|=Word{1}<<index(x%4,y%4,z%4);
        });
        word.run([&]{
            int plane=tiles*tiles;
            for(int z=0;z<tiles;++z)for(int y=0;y<tiles;++y)for(int x=0;x<tiles;++x) {
                int i=page(x,y,z);
                auto c=evidence[i];
                Word clear=c.clear(~Word{});
                gather[i]=clear?clear&neighbours(c.full,{
                    x?evidence[i-1].full:0,x+1<tiles?evidence[i+1].full:0,
                    y?evidence[i-tiles].full:0,y+1<tiles?evidence[i+tiles].full:0,
                    z?evidence[i-plane].full:0,z+1<tiles?evidence[i+plane].full:0
                }):0;
            }
        });
        check(direct==gather);
    }
    r.emit("adjacent_cells",pages.size()*64,direct.size()*8,scan);
    r.emit("adjacent_bits4",pages.size()*sizeof(Coverage),gather.size()*8,word,prep.p());

    // As in the R-C1 8^3 view, each word now covers one 8x8 slice.
    // Compare the same six-neighbour query with a smaller page directory.
    int width=side/8;
    auto slice=[&](int x,int y,int z){return 8*(x+width*y+width*width*(z/8))+z%8;};
    Pages slices(pages.size());
    Words expected(pages.size());
    for(int z=0;z<side;++z)for(int y=0;y<side;++y)for(int x=0;x<side;++x) {
        int j=slice(x/8,y/8,z),b=(x%8)+8*(y%8);
        slices[j][b]=cell(x,y,z);
        Word v=(direct[page(x/4,y/4,z/4)]>>index(x%4,y%4,z%4))&1;
        expected[j]|=v<<b;
    }
    Samples word8,prep8;
    for(int trial=0;trial<7;++trial) {
        prep8.run([&]{
            std::transform(slices.begin(),slices.end(),evidence.begin(),coverage);
        });
        word8.run([&]{
            constexpr Word lo=0x0101010101010101ull,hi=lo<<7;
            for(int k=0;k<width;++k)for(int y=0;y<width;++y)
                for(int x=0;x<width;++x)for(int z=k*8;z<k*8+8;++z) {
                    int i=slice(x,y,z);
                    Word clear=evidence[i].clear(~Word{});
                    if(!clear){gather[i]=0;continue;}
                    Word h=evidence[i].full;
                    Word near=((h&~hi)<<1)|((h&~lo)>>1)|(h<<8)|(h>>8);
                    if(x)near|=(evidence[i-8].full&hi)>>7;
                    if(x+1<width)near|=(evidence[i+8].full&lo)<<7;
                    if(y)near|=evidence[i-8*width].full>>56;
                    if(y+1<width)near|=evidence[i+8*width].full<<56;
                    if(z)near|=evidence[slice(x,y,z-1)].full;
                    if(z+1<side)near|=evidence[slice(x,y,z+1)].full;
                    gather[i]=clear&near;
                }
        });
        check(expected==gather);
    }
    r.emit("adjacent_bits8",slices.size()*sizeof(Coverage),gather.size()*8,word8,prep8.p());
}

[[maybe_unused]] void surface(const char *shader) {
    constexpr unsigned side=128,tiles=side/4;
    std::vector<spatial::Rock> raw(side*side*side);
    spatial::Geology{}.fill(-64,-16,-64,side,side,side,raw);
    Pages pages(raw.size()/64);
    std::vector<Cell> occupied(raw.size());
    for(unsigned z=0;z<side;++z)for(unsigned y=0;y<side;++y)for(unsigned x=0;x<side;++x) {
        auto m=raw[x+side*(y+side*z)];
        check(m!=spatial::Rock::unknown);
        pages[x/4+tiles*(y/4+tiles*(z/4))][index(x%4,y%4,z%4)]=Cell(m);
        occupied[morton(x,y,z)]=m!=spatial::Rock::air;
    }
    Run r{"geology",pages.size()};
    frontier(r,pages,side);
    enumerate(r,occupied);
    filter(r,pages,shader);
    // Replace a subset by bounded or unavailable cells to probe handling
    // of partial and unresolved supports by the same operations.
    std::mt19937 rng(3701);
    for(auto &page:pages)for(auto &cell:page) {
        unsigned k=rng()%16;
        if(!k)cell=unknown;
        else if(k<4 && cell)cell|=partial;
    }
    r.fixture="interrupted";
    frontier(r,pages,side);
    filter(r,pages,shader);
    for(size_t n:{size_t{37},size_t{262144}}) {
        Pages pattern(n);
        for(size_t i=0;i<n;++i)pattern[i]=pages[rng()%pages.size()];
        filter({"shuffled",n},pattern,shader);
    }
    for(unsigned rate:{0,1,50,100}) {
        for(auto &v:occupied)v=rng()%100<rate;
        enumerate({"density"+std::to_string(rate),pages.size()},occupied);
    }
}
}

#ifdef ASLW_DIAGNOSTICS
#include <filesystem>
namespace clearing::ui {
std::string checkMasks(const std::filesystem::path &shader) {
    constexpr unsigned side=32;
    Pages pages(side*side*side/64);
    std::mt19937 gen(3701);
    size_t unresolved=0;
    for(auto &page:pages)for(auto &cell:page) {
        auto k=gen()%8;
        cell=k==7?unknown:Cell(k);
        if(k==7)++unresolved;
        else if(k && (gen()%4)==0)cell|=partial;
    }
    Run r{"mixed",pages.size()};
    frontier(r,pages,side);
    filter(r,pages,shader.string().c_str());
    return "32768 cells    "+std::to_string(unresolved)+" unresolved\nCPU six-neighbour masks agree with cell scans.\nVulkan full, patch and retained filters match.";
}
}
#else
int main(int argc,char **argv) {
    if(argc>2)throw std::invalid_argument("expected optional sx_bits.spv");
#ifndef SX_BITS_GPU
    if(argc>1)throw std::invalid_argument("Vulkan disabled");
#endif
    std::cout<<"fixture,pages4,method,input_B,output_B,reps,prep_us,p50_us,p95_us,upload_us,gpu_us,wait_us,upload_B\n";
    surface(argc==2?argv[1]:nullptr);
}
#endif
