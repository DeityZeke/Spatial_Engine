#include "../examples/terrain_faces.hpp"
#include "../examples/terrain_receipts.hpp"
#include "../games/clearing/mvx_fixture.hpp"
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <source_location>

// Process-local instrumentation for this single-threaded executable.
// Count ordinary C++ heap requests, including directory nodes, slack,
// journal copies and retained readers. Exclude over-aligned allocations,
// the meter header, malloc metadata, runtime caches and stack space.
namespace heap {
struct alignas(std::max_align_t) Header {size_t size;};
inline size_t live{},peak{},calls{};
}
void *operator new(std::size_t n) {
    using namespace heap;
    if(n>SIZE_MAX-sizeof(Header)) throw std::bad_alloc();
    auto h=static_cast<Header *>(std::malloc(sizeof(Header)+n));
    if(!h) throw std::bad_alloc();
    h->size=n;
    live+=n;
    peak=std::max(peak,live);
    ++calls;
    return h+1;
}
void operator delete(void *p) noexcept {
    if(!p) return;
    auto h=static_cast<heap::Header *>(p)-1;
    heap::live-=h->size;
    std::free(h);
}
void operator delete(void *p,std::size_t) noexcept {::operator delete(p);}

namespace {
using namespace terrain_trial;
using Clock=std::chrono::steady_clock;
void check(bool ok,std::source_location s=std::source_location::current()) {
    if(!ok) throw std::runtime_error("storage benchmark line "+std::to_string(s.line()));
}
struct Series {
    std::vector<double> times;
    size_t calls{},peak{};
    std::int64_t delta{};
    void run(auto op) {
        auto initial=heap::live,prior=heap::calls;
        heap::peak=initial;
        auto start=Clock::now();
        op();
        auto end=Clock::now();
        calls=heap::calls-prior;
        peak=heap::peak-initial;
        delta=std::int64_t(heap::live)-std::int64_t(initial);
        times.push_back(std::chrono::duration<double,std::micro>(end-start).count());
    }
    void emit(const char *phase,const char *fixture,const char *kind,size_t units,
              size_t tracked,size_t directory,size_t wire,size_t result) {
        std::sort(times.begin(),times.end());
        auto pct=[&](int p){return times[(times.size()*p+99)/100-1];};
        std::cout<<phase<<','<<fixture<<','<<kind<<','<<units<<','<<times.size()<<','<<tracked
            <<','<<directory<<','<<wire<<','<<calls<<','<<delta<<','<<peak<<','<<result
            <<','<<pct(50)<<','<<pct(95)<<','<<times.back()<<'\n';
    }
};

template<class Page> void brick(const char *fixture,const char *kind,const Cells &raw) {
    constexpr size_t n=32;
    auto cut=occupancy([] {
        Cells c{};
        for(int i=0;i<512;++i) c[i]=i%8<4 || (i*73)%31==0;
        return c;
    }());
    Cells after=raw;
    for(int i=0;i<512;++i) if(cut[i/64]>>(i%64)&1) after[i]=0;
    auto expected=occupied(intersect(occupancy(raw),cut));
    auto rays=rowHits(raw);
    Series build,overlap,carve,trace,mutate,rewrite,retention;
    size_t bytes=sizeof(Page),wire=sizeof(Page);
    for(int pass=0;pass<24;++pass) {
        std::vector<Page> pages;
        build.run([&] {
            pages.reserve(n);
            for(size_t i=0;i<n;++i) pages.emplace_back(raw);
        });
        check(unpack(pages.front())==raw);
        if constexpr(std::is_same_v<Page,Mixed>) {
            bytes=pages.front().bytes();
            auto image=pages.front().save();
            check(unpack(Mixed::load(image))==raw);
            wire=image.size();
        }
        size_t intersections=0,steps=0;
        overlap.run([&] {for(auto &p:pages) intersections+=p.overlap(cut);});
        trace.run([&] {
            for(auto &p:pages) {
                if constexpr(requires {p.mask();}) steps+=rowHits(p.mask());
                else steps+=rowHits(p);
            }
        });
        check(intersections==expected*n && steps==rays*n);
        std::vector<Page> retained;
        retention.run([&]{retained=pages;});
        carve.run([&] {for(auto &p:pages) p.carve(cut);});
        for(auto &p:pages) check(unpack(p)==after);
        auto changed=raw;
        mutate.run([&] {
            for(int j=0;j<16;++j) {
                int i=(pass*91+j*67)%512;
                changed[i]=raw[i]==8?1:8;
                for(auto &p:retained) p.set(i,changed[i]);
            }
        });
        for(auto &p:retained) check(unpack(p)==changed);
        // Rotate material values already represented in this brick.
        rewrite.run([&] {
            for(int j=0;j<64;++j) {
                int i=(pass*91+j*67)%512;
                changed[i]=raw[(i+31)%512];
                for(auto &p:retained) p.set(i,changed[i]);
            }
        });
        for(auto &p:retained) check(unpack(p)==changed);
    }
    auto emit=[&](Series &s,const char *name,size_t result) {
        s.emit(name,fixture,kind,n,n*bytes,0,n*wire,n*result);
    };
    emit(build,"prepare",occupied(occupancy(raw)));
    emit(overlap,"overlap",expected);
    emit(trace,"x_rows",rays);
    emit(carve,"carve",occupied(occupancy(after)));
    emit(mutate,"substitute",16);
    emit(rewrite,"rewrite",64);
    emit(retention,"snapshot",occupied(occupancy(raw)));
}
void pages(const char *name,Cells c) {
    if(*std::max_element(c.begin(),c.end())<16) {
        brick<Nibbles>(name,"u4",c);
        brick<Masked>(name,"u4_mask",c);
    }
    brick<Dense<std::uint8_t>>(name,"u8",c);
    brick<Dense<Id>>(name,"u16",c);
    brick<Mixed>(name,"planes",c);
}

// Conventional indexed, unshared flat-shaded quads in tile coordinates.
// Include a sentinel offset for the end of the last tile in both streams.
struct Vertex {
    std::array<float,3> position;
    unsigned materialNormal;
};
struct Indexed {
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices,offsets;
    void stage(const std::vector<Mesh> &meshes,size_t quads) {
        offsets.reserve(meshes.size()+1);
        vertices.reserve(4*quads);
        indices.reserve(6*quads);
        for(auto &m:meshes) {
            offsets.push_back(unsigned(indices.size()));
            for(auto &slice:m.slices) for(auto q:slice) {
                auto base=unsigned(vertices.size());
                for(int corner=0;corner<4;++corner) {
                    Vertex v{};
                    int axis=q.d()/2;
                    v.position[axis]=float(q.s()+(q.d()%2));
                    v.position[(axis+1)%3]=float(q.u()+((corner&1)?q.w():0));
                    v.position[(axis+2)%3]=float(q.v()+((corner&2)?q.h():0));
                    v.materialNormal=(unsigned(q.id())<<3)|unsigned(q.d());
                    vertices.push_back(v);
                }
                auto a=base+(q.d()%2?1:2),b=base+(q.d()%2?2:1);
                indices.insert(indices.end(),{base,a,b,a,base+3,b});
            }
        }
        offsets.push_back(unsigned(indices.size()));
    }
    void validate(const std::vector<Quad> &stream,const std::vector<unsigned> &starts) const {
        check(indices.size()==6*stream.size() && vertices.size()==4*stream.size());
        check(offsets.size()==starts.size());
        for(size_t i=0;i<starts.size();++i) check(offsets[i]==6*starts[i]);
        for(size_t i=0;i<stream.size();++i) {
            auto q=stream[i];
            int axis=q.d()/2;
            for(size_t t:{6*i,6*i+3}) {
                auto point=[&](size_t j) {
                    auto &v=vertices.at(indices[t+j]);
                    check(v.materialNormal==((unsigned(q.id())<<3)|unsigned(q.d())));
                    check(v.position[axis]==q.s()+q.d()%2);
                    return v.position;
                };
                auto a=point(0),b=point(1),c=point(2);
                int u=(axis+1)%3,v=(axis+2)%3;
                check((b[u]-a[u])*(c[v]-a[v])-(c[u]-a[u])*(b[v]-a[v])==
                      (q.d()%2?1:-1)*q.w()*q.h());
            }
        }
    }
};

void surfaces(const char *fixture,const std::vector<Tile> &tiles,int repeats) {
    size_t expected=0;
    for(auto &t:tiles) for(int i=0;i<512;++i) for(int d=0;d<6;++d) expected+=t.visible(i,d);
    for(auto method:{Method::scalar,Method::masks,Method::runs,Method::greedy}) {
        const char *names[]{"scalar","mask","runs","greedy"};
        Series build,repair,rebuild,upload,indexed;
        size_t bytes=0,quads=0,edits=0;
        auto work=tiles;
        std::vector<std::pair<size_t,int>> cuts;
        for(size_t k=0;k<work.size();++k) {
            for(int i=0;i<512;++i) {
                auto &id=work[k].cells[i];
                if(!id || id==shaped || i%8==0 || i%8==7 || i/8%8==0 || i/8%8==7 || i/64==0 || i/64==7)
                    continue;
                id=0;
                cuts.emplace_back(k,i);
                break;
            }
        }
        edits=cuts.size();
        check(edits!=0);
        for(int pass=0;pass<repeats;++pass) {
            std::vector<Mesh> meshes;
            build.run([&] {
                meshes.resize(tiles.size());
                for(size_t k=0;k<tiles.size();++k) meshes[k].rebuild(tiles[k],method);
            });
            bytes=quads=0;
            for(size_t k=0;k<meshes.size();++k) {
                auto &m=meshes[k];
                bytes+=m.bytes();
                quads+=m.count();
                if(!pass) verify(tiles[k],m);
            }
            if(method==Method::scalar || method==Method::masks) check(quads==expected);
            std::vector<Quad> batch;
            std::vector<unsigned> offsets;
            upload.run([&] {
                batch.reserve(quads);
                offsets.reserve(meshes.size()+1);
                for(auto &m:meshes) {
                    offsets.push_back(unsigned(batch.size()));
                    for(auto &s:m.slices) batch.insert(batch.end(),s.begin(),s.end());
                }
                offsets.push_back(unsigned(batch.size()));
            });
            check(batch.size()==quads);
            size_t area=0;
            for(auto q:batch) area+=q.w()*q.h();
            check(area==expected);
            Indexed expanded;
            indexed.run([&]{expanded.stage(meshes,quads);});
            if(!pass) expanded.validate(batch,offsets);
            // Both edit paths begin with identical copied capacities.
            auto partial=meshes;
            auto copy=meshes;
            repair.run([&] {
                for(auto [k,i]:cuts) partial[k].rebuild(work[k],method,Mesh::affected(i));
            });
            rebuild.run([&] {
                for(auto [k,i]:cuts) copy[k].rebuild(work[k],method);
            });
            for(auto [k,i]:cuts) {
                check(partial[k].count()==copy[k].count());
                if(!pass) {verify(work[k],partial[k]);verify(work[k],copy[k]);}
            }
        }
        auto emit=[&](Series &s,const char *phase,size_t n,size_t result,size_t stride=sizeof(Quad)) {
            auto wire=(tiles.size()+1)*sizeof(unsigned)+quads*stride;
            s.emit(phase,fixture,names[unsigned(method)],n,bytes,tiles.size()*sizeof(Mesh),wire,result);
        };
        emit(build,"surface",tiles.size(),quads);
        emit(upload,"stage",tiles.size(),expected);
        emit(indexed,"indexed",tiles.size(),expected,4*sizeof(Vertex)+6*sizeof(std::uint32_t));
        emit(repair,"repair",edits,edits);
        emit(rebuild,"rebuild",edits,edits);
    }
}

// Read the same bounded assets as wall_bench. Ignore all script content.
std::vector<Tile> asset(bool stove) {
    using namespace clearing::mvx;
    namespace fs=std::filesystem;
    auto root=fs::path(__FILE__).parent_path().parent_path();
    auto path=root/(stove?"examples/Cast_iron_stove.mvx":"docs/research/Microvoxel_Field_Lab_v0.13.html");
    std::ifstream input(path,std::ios::binary|std::ios::ate);
    size_t n=stove?1079179:53065151;
    check(input && input.tellg()==std::streamoff(n));
    Bytes data(n);
    check(bool(input.seekg(0).read(reinterpret_cast<char *>(data.data()),n)));
    if(!stove)
        data=decode(between(View(reinterpret_cast<const char *>(data.data()),n),"const wallSource=\"","\""));
    unsigned chunks=stove?497:1256;
    Reader reader{data};
    reader.header(1,chunks);
    std::map<Key,Block> blocks;
    size_t solids=0;
    for(unsigned i=0;i<chunks;++i) {
        auto p=reader.key();
        auto [it,ok]=blocks.emplace(p,reader.block());
        check(ok);
        for(auto v:it->second) solids+=!!v;
    }
    check(reader.pos==data.size() && solids==(stove?843241u:3623059u));
    std::vector<Tile> tiles;
    tiles.reserve(8*chunks);
    for(auto &[key,block]:blocks) for(int k:{0,8}) for(int j:{0,8}) for(int i:{0,8}) {
        tiles.push_back(Tile::read([&](int x,int y,int z) -> Id {
            x+=i;y+=j;z+=k;
            auto it=&block;
            if((unsigned(x)|unsigned(y)|unsigned(z))>=16) {
                Key q{key[0]+(x>>4),key[1]+(y>>4),key[2]+(z>>4)};
                auto other=blocks.find(q);
                if(other==blocks.end()) return 0;
                it=&other->second;
            }
            auto v=(*it)[(x&15)+16*(y&15)+256*(z&15)];
            return (v>>12)&255?shaped:Id(v&4095);
        }));
    }
    return tiles;
}
using Addresses=std::vector<Point>;
template<class Owner>
save::Bytes transfers(const char *fixture,const char *method,const Addresses &points,int repeats) {
    Series excavate,read,again,snapshot,save,restore,replace,visit,materialize;
    size_t bytes=0,directory=0,after=0,ids=0,mass=0;
    save::Bytes canonical;
    size_t n=points.size();
    for(int pass=0;pass<repeats;++pass) {
        Owner owner;
        excavate.run([&] {for(auto [x,y,z]:points) check(owner.dig(x,y,z));});
        check(owner.count()==n);
        bytes=owner.storageBytes();
        mass=size_t(owner.inventory().mass);
        if constexpr(!std::is_same_v<Owner,Geology>) directory=owner.index().directory();
        auto lookup=[&](Point p)->DomainId {
            if constexpr(std::is_same_v<Owner,Geology>) {
                auto q=owner.parcel(p[0],p[1],p[2]);
                return q?q->highWater():0;
            } else {
                auto q=owner.index().find(p);
                return q?q->id:0;
            }
        };
        ids=0;
        auto scan=[&] {for(auto p:points) ids+=lookup(p);};
        read.run(scan);
        check(ids==n*(n+3)/2);
        ids=0;
        again.run(scan);
        check(ids==n*(n+3)/2);
        if constexpr(!std::is_same_v<Owner,Geology>) {
            size_t score=0;
            visit.run([&] {owner.index().visit([&](Point p,Rock r,DomainId id) {
                score+=id+unsigned(r)+unsigned(p[0]&15)+unsigned(p[1]&15)+unsigned(p[2]&15);
            });});
            check(score>ids);
        }
        for(size_t j=0;j<n;++j) check(lookup(points[j])==j+2);
        auto [x,y,z]=points.front();
        SolidOwner part;
        materialize.run([&]{part=owner.parcel(x,y,z);});
        check(part && part->highWater()==2);
        std::optional<Owner> retained;
        snapshot.run([&]{retained.emplace(owner);});
        save::Bytes image;
        save.run([&]{image=owner.checkpoint();});
        if(!pass) canonical=image;
        else check(canonical==image);
        Owner restored;
        restore.run([&]{restored=Owner::restore(image);});
        check(restored.checkpoint()==image && restored.inventory().mass==owner.inventory().mass &&
              restored.inventory().energy==owner.inventory().energy);
        replace.run([&] {
            for(auto i=points.rbegin();i!=points.rend();++i) check(owner.replace((*i)[0],(*i)[1],(*i)[2]));
        });
        check(owner.count()==0 && owner.inventory().energy==0 && retained->checkpoint()==image);
        after=owner.storageBytes();
    }
    auto emit=[&](Series &s,const char *phase,size_t units,size_t result) {
        s.emit(phase,fixture,method,units,bytes,directory,canonical.size(),result);
    };
    emit(excavate,"dig",n,mass);
    emit(read,"lookup",n,ids);
    emit(again,"repeat",n,ids);
    if constexpr(!std::is_same_v<Owner,Geology>) emit(visit,"visit",n,ids);
    emit(materialize,"parcel",1,2);
    emit(snapshot,"retain",n,mass);
    emit(save,"save",n,mass);
    emit(restore,"restart",n,mass);
    emit(replace,"return",n,after);
    return canonical;
}
void stocks(const char *name,const Addresses &points) {
    auto n=points.size();
    auto repeats=n>8192?3:n>1024?6:12;
    auto expected=transfers<Stock<Direct>>(name,"signed",points,repeats);
    check(transfers<Stock<Prefix>>(name,"prefix",points,repeats)==expected);
    if(n<=Geology::editLimit) check(transfers<Geology>(name,"intact",points,repeats)==expected);
}
Addresses deposit(Rock rock) {
    Geology g;
    Addresses points;
    for(int z=24;z<80;++z) for(int x=-12;x<12;++x) {
        auto c=g.column(x,z);
        int y=rock==Rock::coal?-48:42;
        for(int h=0;h<48;++h) if(g.sample(c,y+h)==rock) {
            points.push_back({x,y+h,z});
            if(rock==Rock::coal) break;
        }
    }
    check(points.size()>512 && points.size()<=8192);
    return points;
}
Addresses coherent(int n) {
    Addresses points;
    for(int i=0;i<n;++i) points.push_back({i/256-64,-256,i%256-128});
    return points;
}
} // namespace

int main() {
    std::cout<<std::setprecision(9)
        <<"phase,case,method,units,samples,tracked_B,directory_B,wire_B,allocations,delta_B,peak_B,result,p50_us,p95_us,max_us\n";
    Geology g;
    pages("sky",window(g,0,512,8));
    pages("deep",window(g,0,-300,8));
    pages("seam",window(g,-4,50,50));
    pages("cave",window(g,-8,62,-8));
    pages("layers",window(g,-24,-24,23));
    auto c=window(g,0,-300,8);
    for(int i:{0,5,14,105,322}) c[i]=0;
    pages("holes",c);
    std::mt19937 rng(3701);
    for(auto &r:c) r=Id(rng()%16);
    pages("rubble",c);
    for(auto &r:c) r=Id(1+rng()%17);
    pages("wide",c);
    for(bool cave:{false,true}) {
        std::vector<Tile> tiles;
        for(int z=0;z<32;z+=8) for(int y=0;y<16;y+=8) for(int x=-16;x<16;x+=8)
            tiles.push_back(tile(g,x,y+(cave?58:44),z+(cave?-16:40)));
        surfaces(cave?"mouth":"fault",tiles,24);
    }
    surfaces("stove",asset(true),5);
    surfaces("wall",asset(false),5);
    stocks("one",{{0,53,54}});
    stocks("copper",deposit(Rock::copper));
    stocks("coal",deposit(Rock::coal));
    Addresses scattered;
    for(int i=0;i<1024;++i) scattered.push_back({(i*673)%3800-1900,-255,(i*97)%3599-1800});
    stocks("dispersed",scattered);
    stocks("slab1k",coherent(1024));
    stocks("slab8k",coherent(8192));
    stocks("slab32k",coherent(32768));
}
