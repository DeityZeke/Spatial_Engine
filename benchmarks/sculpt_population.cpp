// A headless capacity and latency trial. No Vulkan allocations or draw calls.
#include "allocation_meter.hpp"
#include "../examples/sculpt_arch.hpp"
#include "../examples/sculpt_oak.hpp"
#include "yard.hpp"
#include <array>
#include <chrono>
#include <iostream>
#include <memory>
#include <source_location>
#include <stdexcept>
#include <string_view>

namespace {
using namespace clearing::inspection;
using spatial::Vec;
using Clock=std::chrono::steady_clock;
using Block=clearing::mvx::Block;
using Name=std::string_view;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("Comparison failed on line "+std::to_string(at.line()));
}
struct Run {
    unsigned trial;
    Name fixture;
    unsigned count{},sources{1},edits{},hot{};
    size_t origin=allocation::live;
    size_t before{},calls{};
    Clock::time_point start{};
    void begin() {
        before=allocation::peak=allocation::live;
        calls=allocation::calls;
        start=Clock::now();
    }
    void record(Name phase,size_t units=1,size_t payload=0,uint64_t witness=0) const {
        double us=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
        auto live=allocation::live,extra=allocation::peak-before,allocs=allocation::calls-calls;
        std::cout<<trial<<','<<fixture<<','<<phase<<','<<count<<','<<sources<<','<<edits<<','<<hot<<','
                 <<units<<','<<us<<','<<int64_t(live)-int64_t(origin)<<','<<int64_t(live)-int64_t(before)
                 <<','<<extra<<','<<allocs<<','<<payload<<','<<witness<<'\n';
    }
};
constexpr std::array<Name,4> fixtures{"oak","G2","arch","stove"};
Assets make(Name name,const std::filesystem::path &root) {
    if(name=="oak")return clearing::woodcraft::oldOak();
    if(name=="G2")return clearing::woodcraft::stump();
    if(name=="arch")return clearing::masonry::arch();
    return clearing::inspection::stove(root);
}
// Library::packedCell only uses the compact image. Keep its source object
// alive with an empty words vector until an expanded operation is requested.
// Preserve the original block order so existing placement fingerprints work.
struct Source {
    Assets raw;
    Library lib;
    std::vector<uint16_t> order;
    explicit Source(Assets a):raw(std::move(a)),lib(raw,true) {
        check(lib.slots<=65536);
        order.assign(lib.full.begin(),lib.full.end());
        std::sort(order.begin(),order.end(),[&](auto a,auto b){return lib.base(a)<lib.base(b);});
        lib.packed.shrink_to_fit();
    }
    Source(const Source &)=delete;
    Source &operator=(const Source &)=delete;
    void unload() { Words{}.swap(raw.words); }
    void unpack(unsigned slot,unsigned *out) const {
        for(unsigned i=0;i<4096;++i)out[i]=lib.packedCell(slot,i);
    }
    Words reconstruct() const {
        unsigned next=lib.directory+lib.slots;
        Words w(next+4096*order.size());
        std::copy_n(lib.packed.begin(),next,w.begin());
        for(auto k:order) {
            w[lib.directory+k]=next;
            unpack(k,w.data()+next);
            next+=4096;
        }
        return w;
    }
};

struct Probe {unsigned slot,cell;};
constexpr unsigned localCount=8;
std::vector<Probe> queries(const Source &s,bool hot) {
    uint32_t seed=3701;
    std::vector<Probe> v(262144);
    for(auto &q:v) {
        seed=seed*1664525u+1013904223u;
        q.slot=hot?s.order[(seed>>12)%localCount]:(seed>>12)%s.lib.slots;
        q.cell=seed&4095;
    }
    return v;
}
template<class Read>
uint64_t read(Run r,Name tag,const std::vector<Probe> &probes,Read get) {
    uint64_t sum=0;
    r.begin();
    for(auto q:probes)sum+=get(q);
    r.record(tag,probes.size(),0,sum);
    return sum;
}
void access(Run r,Source &s) {
    auto &lib=s.lib;
    check(s.reconstruct()==s.raw.words);
    uint64_t random,local;
    {
        auto cell=[&](Probe q){auto b=lib.base(q.slot);return b?s.raw.words[b+q.cell]:0;};
        random=read(r,"expanded_random",queries(s,false),cell);
        local=read(r,"expanded_local",queries(s,true),cell);
    }
    r.begin();
    s.unload();
    r.record("packed_only",1,lib.packed.size()*4);
    auto cell=[&](Probe q){return lib.packedCell(q.slot,q.cell);};
    check(random==read(r,"packed_random",queries(s,false),cell));
    check(local==read(r,"packed_local",queries(s,true),cell));
    {
        r.begin();
        std::vector<Block> hot(localCount);
        std::vector<int> slotMap(lib.slots,-1);
        for(unsigned j=0;j<localCount;++j) {
            slotMap[s.order[j]]=int(j);
            s.unpack(s.order[j],hot[j].data());
        }
        r.record("decode_local",localCount,hot.size()*sizeof(Block));
        check(local==read(r,"cache_local",queries(s,true),[&](Probe q){return hot[slotMap[q.slot]][q.cell];}));
    }
    r.begin();
    s.raw.words=s.reconstruct();
    r.record("rehydrate",s.order.size(),s.raw.words.size()*4);
    Library again(s.raw,true);
    check(again.fingerprint==lib.fingerprint && again.packed==lib.packed);
}
struct Placement {
    unsigned id,source;
    Vec at;
    double yaw;
};
std::vector<Placement> place(Run &r) {
    r.begin();
    std::vector<Placement> poses;
    poses.reserve(r.count);
    for(unsigned i=0;i<r.count;++i)
        poses.push_back({i,i%r.sources,{3.*(i%100),0,3.*(i/100)},.1*(i%63)});
    r.record("place",poses.size(),poses.size()*sizeof(Placement));
    r.begin();
    double sum=0;
    for(auto &p:poses) {
        p.at.x+=1;
        p.yaw+=.125;
        sum+=p.at.x+p.yaw;
    }
    r.record("move",poses.size(),0,uint64_t(1000*sum));
    return poses;
}
Vec target(Name name,const Library &lib) {
    double limit=4;
    Vec camera=name=="stove"?Vec{0,.56,2}:name=="arch"?Vec{.76,.63,1}:Vec{.005,.63,1};
    return lib.pick({},camera,{0,0,-1},limit).value();
}
Damage carve(const Library &lib,const Damage &d,Vec p) {
    return lib.source.words[10]?lib.scoop(d,p,12):lib.cut(d,p,12);
}

// Compare the existing direct image with a sparse reader after discarding
// the raw array. Check original and additional facets, including bit order.
void verifyEdit(const Library &lib,const Damage &changes,const Words &image) {
    using std::bit_cast;
    for(auto &[k,m]:changes) {
        auto base=image.at(k);
        if(m.clips.empty()) {
            check((base>>31)==1);
            base&=0x7fffffffu;
            check(image.at(base)==lib.packed.at(lib.directory+k));
            for(unsigned i=0;i<128;++i)check(image.at(base+1+i)==m[i]);
            continue;
        }
        check((base>>30)==1);
        for(unsigned i=0;i<4096;++i) {
            auto value=image.at((base&~carved)+i);
            auto source=m[i/32]>>(i%32)&1?0:lib.packedCell(k,i);
            auto clip=m.clips.find(i);
            if(clip==m.clips.end()) {
                check(value==source);
                continue;
            }
            check(source && isCarved(value) && materialIndex(source)==materialIndex(value));
            auto a=planes(lib.packed,source),b=(value&~carved)>>5;
            auto count=lib.packed.at(a++);
            check(image.at(b++)==count+clip->second.size());
            for(unsigned j=0;j<count*4;++j)check(lib.packed.at(a++)==image.at(b++));
            for(auto &plane:clip->second)for(float v:plane)check(bit_cast<unsigned>(v)==image.at(b++));
        }
    }
}

// Archive geometry records only. Store::save and the stock transaction belong
// to the clients. Never call an expanded operation on the empty raw vector.
void population(Run r,Source &s,unsigned count,unsigned edited) {
    auto &lib=s.lib;
    r.count=count;
    auto poses=place(r);
    if(!edited)return;
    r.begin();
    s.raw.words=s.reconstruct();
    r.record("cold_edit_source",s.order.size(),s.raw.words.size()*4);
    auto front=target(r.fixture,lib);
    const unsigned id0=poses.front().id;
    std::map<unsigned,Words> archive;
    r.begin();
    size_t bytes=0;
    for(unsigned i=0;i<edited;++i) {
        // Author each private cut independently with a repeatable offset.
        Vec d{(int(i%32)-15)*.001,(int(i/32)-15)*.001,0};
        auto damage=carve(lib,{},front+d);
        check(!damage.empty());
        auto id=poses[i].id;
        auto &record=archive[id];
        record=lib.encode(id,damage);
        record.shrink_to_fit();
        bytes+=record.size()*4;
    }
    r.edits=edited;
    r.record("carve_archive",edited,bytes);
    check(!archive.contains(edited) && target(r.fixture,lib)==front);
    r.begin();
    s.unload();
    r.record("edits_cold",edited,bytes);
    r.begin();
    s.raw.words=s.reconstruct();
    r.record("cold_read_source",s.order.size(),s.raw.words.size()*4);
    struct Working {Damage damage;Words overlay;};
    std::map<unsigned,Working> active;
    auto admit=[&](Name tag,unsigned first,unsigned n) {
        r.begin();
        for(unsigned i=0;i<n;++i) {
            auto id=poses.at(first+i).id;
            active[id].damage=lib.decode(id,archive.at(id));
        }
        r.hot=n;
        if(tag=="all_active") {
            r.record("decode_all",n);
            r.begin();
        }
        size_t transferred=0;
        for(auto &[id,a]:active) {
            a.overlay=lib.overlay(a.damage,0);
            transferred+=a.overlay.size()*4;
        }
        r.record(tag,n,transferred);
        // Absolute directory offsets are relative to the same test allocation.
        uint64_t hash=0;
        for(auto &[id,a]:active) {
            check(lib.encode(id,a.damage)==archive.at(id));
            for(auto word:a.overlay)hash=(hash^word)*1099511628211ull;
        }
        return hash;
    };
    auto leave=[&] {
        auto n=active.size();
        r.begin();
        active.clear();
        r.hot=0;
        r.record("evict",n);
    };
    auto n=std::min(9u,edited);
    auto before=admit("near",id0,n);
    leave();
    if(edited>=2*n) {
        admit("far",edited-n,n);
        leave();
    }
    check(before==admit("return",id0,n));
    leave();
    admit("all_active",0,edited);
    r.begin();
    s.unload();
    r.record("release_raw",1);
    for(auto &[id,a]:active)verifyEdit(lib,a.damage,a.overlay);
    r.begin();
    for(auto &[id,a]:active)Words{}.swap(a.overlay);
    r.record("sparse_only",edited);
    leave();
    r.begin();
    archive.clear();
    r.edits=0;
    r.record("release_edits",edited);
}

// A retained revision shares unmodified per-block geometry records. These
// records are CPU-side recipes, not directly traversable GPU overlay words.
using Recipes=std::map<unsigned,std::shared_ptr<const Words>>;
Damage recover(const Library &lib,const Recipes &pages) {
    Damage result;
    for(auto &[k,record]:pages) {
        auto part=lib.decode(4,*record);
        check(part.size()==1 && part.contains(k));
        result.merge(part);
    }
    return result;
}
void history(Run r,const Library &lib) {
    Vec p=target(r.fixture,lib);
    Damage previous;
    Recipes pages;
    Words direct;
    r.count=1;
    for(Vec offset:{Vec{},Vec{},Vec{.03,0,0},Vec{0,.31,0},Vec{.025,.31,0},
                    Vec{0,.64,0},Vec{0,-.27,0},Vec{0,.92,0},Vec{0,1.16,0},Vec{0,0,2}}) {
        ++r.edits;
        bool restore=offset.z>1;
        r.begin();
        auto next=restore?Damage{}:carve(lib,previous,p+offset);
        r.record("brush",next.size());
        r.begin();
        auto changed=difference(previous,next);
        r.record("diff",changed.size());
        if(r.edits==2)check(changed.empty());
        if(changed.empty())continue;
        // Hold the previous read versions until both replacements validate.
        r.begin();
        auto fresh=next.empty()?Words{}:lib.overlay(next,0);
        r.record("full_direct",next.size(),fresh.size()*4);
        r.begin();
        Recipes staged=pages;
        size_t patch=0;
        for(auto &[k,_]:changed) {
            if(next.contains(k)) {
                staged[k]=std::make_shared<const Words>(lib.encode(4,{{k,next.at(k)}}));
                patch+=staged[k]->size()*4;
            } else staged.erase(k);
        }
        r.record("patch_recipes",changed.size(),patch);
        r.begin();
        auto canonical=lib.encode(4,next);
        r.record("whole_recipe",next.size(),canonical.size()*4);
        check(recover(lib,pages)==previous && recover(lib,staged)==next);
        check(lib.decode(4,canonical)==next);
        r.begin();
        direct=std::move(fresh);
        pages=std::move(staged);
        previous=std::move(next);
        r.record("retire_previous",pages.size());
    }
    check(previous.empty() && pages.empty() && direct.empty());
}

void fixture(unsigned trial,Name name,const std::filesystem::path &root) {
    Run r{trial,name};
    r.begin();
    auto a=make(name,root);
    r.record("author",a.chunks[0],a.words.size()*4,a.cells[0]);
    r.begin();
    Source s(std::move(a));
    r.record("pack",s.order.size(),s.lib.packed.size()*4,s.lib.fingerprint);
    access(r,s);
    if(name=="oak")history(r,s.lib);
    s.unload();
    for(unsigned count:{1u,9u,10u,100u,1000u,10000u})
        population(r,s,count,0);
    for(unsigned n:{1u,9u,100u})
        population(r,s,1000,n);
    if(name=="oak")population(r,s,1000,1000);
}

void catalogue(unsigned trial,unsigned count,const std::filesystem::path &root) {
    Run r{trial,"mixed",1000,count};
    auto poses=place(r);
    std::vector<std::shared_ptr<const Source>> catalog;
    size_t bytes=0;
    r.begin();
    for(unsigned i=0;i<count;++i) {
        auto s=std::make_shared<Source>(make(fixtures[i],root));
        s->unload();
        bytes+=s->lib.packed.size()*4;
        catalog.push_back(std::move(s));
    }
    r.record("admit_sources",catalog.size(),bytes);
    auto reader=catalog.front();
    auto sample=[&] {return reader->lib.packedCell(reader->order.front(),1024);};
    unsigned before=sample();
    uint64_t sum=0;
    r.begin();
    for(unsigned k=0;k<128;++k)for(auto &p:poses) {
        auto &s=*catalog[p.source];
        sum+=s.lib.packedCell(s.order[(p.id+k)%s.order.size()],(p.id+31*k)%4096);
    }
    r.record("read_sources",poses.size()*128,0,sum);
    r.begin();
    catalog.clear();
    r.record("reader_held",count,reader->lib.packed.size()*4);
    check(sample()==before);
    r.begin();
    reader.reset();
    r.record("last_release");
}
} // namespace

int main(int argc,char **argv) try {
    if(argc!=2)return 2;
    const std::filesystem::path root=argv[1];
    std::cout<<"trial,fixture,phase,placed,sources,edited,hot,units,us,live_bytes,net_bytes,"
                "peak_extra_bytes,allocations,payload_bytes,witness\n";
    for(unsigned t=1;t<=3;++t) {
        for(auto model:fixtures)fixture(t,model,root);
        for(unsigned n:{1u,2u,4u})catalogue(t,n,root);
    }
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
