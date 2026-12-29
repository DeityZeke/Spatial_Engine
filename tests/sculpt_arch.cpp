#include "../examples/sculpt_arch.hpp"
#include "../examples/sculpt_tree.hpp"
#include "yard.hpp"
#include <bit>
#include <iostream>
#include <source_location>
using namespace clearing::inspection;
using spatial::Vec;

namespace {
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("Arch check failed on line "+std::to_string(at.line()));
}
// Reconstruct the volume from the expanded oriented triangles. Check it
// against the independent analytic volume of the occupied cell profiles.
double volume(const preview::Indexed &mesh) {
    double v=0;
    auto point=[&](size_t i) {
        auto &p=mesh.vertices.at(mesh.indices.at(i)).point;
        return Vec{p[0],p[1],p[2]};
    };
    for(size_t i=0;i<mesh.indices.size();i+=3)
        v+=dot(point(i),cross(point(i+1),point(i+2)));
    return v/6;
}
double fraction(const Words &w,unsigned v) {
    if(!v)return 0;
    if(!(v&fitted)) {
        switch((v>>12)&255) {
        case 0:return 1;
        case 2:return .5;
        // Five tangent planes plus the two box faces form one rounded
        // quarter of a circumscribed 20-gon.
        case 5:return .75+1.25*std::tan(std::numbers::pi/20);
        default:throw std::runtime_error("Missing reference shape");
        }
    }
    // Integrate dot(n,x) <= h over the unit cube by inclusion-exclusion of
    // the translated simplices beyond each far face. Reflect negative axes.
    unsigned base=planes(w,v);
    check(w.at(base)==1);
    auto get=[&]{return double(std::bit_cast<float>(w.at(++base)));};
    double a[3],denom=1;
    int count=0;
    double offset=0;
    for(int j=0;j<3;++j) {
        double x=std::abs(get());
        if(x<1e-8)continue;
        offset+=x/2;
        a[count++]=x;
        denom*=count*x;
    }
    double sum=0,h=offset+get();
    for(unsigned i=0;i<(1u<<count);++i) {
        double x=h;
        for(int j=0;j<count;++j)if(i&(1u<<j))x-=a[j];
        if(x>0)sum+=(std::popcount(i)%2?-1:1)*std::pow(x,count);
    }
    return sum/denom;
}
double volume(const Library &lib,const Damage &d) {
    auto &w=lib.source.words;
    double cells=0;
    for(auto id:lib.full) {
        auto mask=d.find(id);
        auto b=lib.base(id);
        for(int i=0;i<4096;++i)if(mask==d.end() || !(mask->second[i/32]>>(i%32)&1))
            cells+=fraction(w,w[b+i]);
    }
    return cells/(128.*128*128);
}
}

void specimen(bool tree) {
    auto a=tree?clearing::woodcraft::stump():clearing::masonry::arch();
    Library lib(a);
    auto hit=[&](const Damage &d,double x,double y) {
        double range=4;
        return lib.pick(d,{x,y,1},{0,0,-1},range);
    };
    double x=tree?.005:.76, height=tree?1.31:1.994;
    auto pillar=hit({},x,.63),relief=hit({},0,height);
    check(pillar && relief);
    if(tree) {
        auto knot=hit({},.005,1.026);
        check(knot && relief->z-knot->z>.06);
        // Independent all-limb reference for binned occupancy and colour.
        clearing::woodcraft::Candidates every;
        for(auto &l:sculpt::tree_form::stem)every.push_back(&l);
        for(auto &l:sculpt::tree_form::roots)every.push_back(&l);
        auto bins=clearing::woodcraft::candidates();
        for(int j=0;j<288;j+=7)for(int k=-128;k<128;k+=5)for(int i=-128;i<140;i+=7) {
            Vec p{(i+.5)/128,(j+.5)/128,(k+.5)/128};
            auto it=bins.find({i>>4,j>>4,k>>4});
            std::vector<Slope> local,oracle;
            unsigned found=it==bins.end()?0:clearing::woodcraft::material(p,it->second,local);
            check(found==clearing::woodcraft::material(p,every,oracle) && local==oracle);
        }
        size_t curved=a.shaped[0]-a.words[9];
        check(curved>0 && a.words[9]>100000 && a.shaped[0]<a.cells[0]);
        std::cout<<curved<<" rounded cells, "<<a.words[9]<<" fitted slopes\n";
        // Two rays strike different depths of the same sloping voxel.
        clearing::mvx::Block one{};
        one[0]=fitted|1;
        auto custom=clearing::inspection::sculpt({{{0,0,0},one}},{0,0xffcc44},128,{{.6f,0,.8f,0}});
        Library slope(custom);
        for(double u:{.2,.8}) {
            double limit=2;
            auto pick=slope.pick({},Vec{u,.5,2}*(1./128),{0,0,-1},limit);
            check(pick && std::abs(128*pick->z-(.5-.75*(u-.5)))<1e-6);
        }
        bool refused=false;
        try {clearing::inspection::sculpt({{{0,0,0},one}},{0,1},128);}catch(const std::runtime_error &){refused=true;}
        check(refused);
    } else {
        check(!hit({},0,.83) && !hit({},.55,1.22));
        auto groove=hit({},.09,height);
        check(groove && relief->z-groove->z>.02);
    }
    check(a.shaped[0]>0 && a.words[3]==128);
    auto cut=lib.cut({},*pillar,12);
    auto second=lib.cut(cut,*relief,12);
    auto behind=hit(cut,x,.63);
    check(behind && behind->z<pillar->z-.08);
    check(hit(cut,0,height)==relief);
    check(lib.decode(4,lib.encode(4,second))==second);
    auto bad=lib.encode(4,second);
    bad.back()^=1;
    bool rejected=false;
    try {lib.decode(4,bad);}catch(const std::runtime_error &){rejected=true;}
    check(rejected);
    Pages p;
    p.start=unsigned(lib.packed.size());
    p.limit=p.start+yardWords(tree);
    p.mesh(lib,Path::greedy);
    std::vector<unsigned> gpu(p.limit);
    auto verify=[&](const Damage &d){
        for(auto &[addr,words]:p.writes) {
            check(addr>=p.start && addr+words.size()<=p.limit);
            std::copy(words.begin(),words.end(),gpu.begin()+addr);
        }
        p.writes.clear();
        Ranges ranges;
        auto rebuilt=stoveSurface(a,Path::greedy,lib.expand(d),lib.full,ranges);
        double error=volume(rebuilt)-volume(lib,d);
        std::cout<<"Volume delta "<<error<<" m3\n";
        check(std::abs(error)<1e-7);
        std::vector<preview::IndexRange> draw;
        p.draw(4,0,draw);
        // Compare the packed vertex records referenced by every index.
        Stream fresh(rebuilt,0);
        size_t index=0;
        for(auto r:draw)for(unsigned j=0;j<r.count;++j) {
            auto expected=fresh.words.at(index++),actual=gpu.at(r.first+j);
            unsigned n=fresh.words.at(expected)>>31?8:2;
            for(unsigned k=0;k<n;++k)check(gpu.at(actual+k)==fresh.words.at(expected+k));
        }
        check(index==rebuilt.indices.size());
    };
    verify({});
    p.update(lib,Path::greedy,4,cut);
    auto address=p.copies.at(4).volume.first;
    check(std::bit_cast<unsigned>(directoryWord(address))==address);
    if(tree)check(address>(1u<<24));
    static_assert(std::bit_cast<unsigned>(directoryWord(16777217))==16777217);
    check(p.copies.at(4).patches.size()==lib.affected(cut).size());
    verify(cut);
    auto old=p.copies.at(4).patches;
    p.update(lib,Path::greedy,4,second);
    for(auto &[slot,patch]:old) {
        check(p.copies.at(4).patches.at(slot).storage.first==patch.storage.first);
        if(patch.storage.count)check(!p.writes.contains(patch.storage.first));
    }
    verify(second);
    p.update(lib,Path::greedy,4,{});
    verify({});
    std::cout<<a.cells[0]<<" cells, "<<a.shaped[0]<<" shaped, "<<volume(lib,{})<<" m3\n";
}
int main() {
    specimen(false);
    specimen(true);
}
