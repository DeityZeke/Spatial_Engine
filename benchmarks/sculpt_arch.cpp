#include "../examples/sculpt_arch.hpp"
#include "../examples/sculpt_tree.hpp"
#include "yard.hpp"
#include <bit>
#include <chrono>
#include <iostream>

namespace {
using namespace clearing::inspection;
using Clock=std::chrono::steady_clock;
double elapsed(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
void run(int pass,bool tree) {
    auto start=Clock::now();
    auto a=tree ? clearing::woodcraft::stump() : clearing::masonry::arch();
    double author=elapsed(start);
    start=Clock::now();
    Library lib(a);
    double pack=elapsed(start);
    Pages base;
    base.start=unsigned(lib.packed.size());
    base.limit=base.start+yardWords(tree);
    size_t flatCount{},flatBytes{};
    double faces{},greedy{};
    for(int i=0;i<2;++i) {
        if((i+pass)%2) {
            start=Clock::now();
            base.mesh(lib,Path::greedy);
            greedy=elapsed(start);
        } else {
            start=Clock::now();
            Ranges raw;
            auto m=stoveSurface(a,Path::faces,{},lib.full,raw);
            Stream s(m,base.start);
            faces=elapsed(start);
            flatCount=m.indices.size()/3;
            flatBytes=s.words.size()*4;
        }
    }
    base.writes.clear();
    std::vector<preview::IndexRange> original;
    base.draw(4,0,original);
    for(int i=0;i<3;++i) {
        constexpr int radii[]{5,12,20};
        int radius=radii[(i+pass)%3];
        start=Clock::now();
        double limit=4;
        auto point=lib.pick({},{tree?.005:.76,.63,1},{0,0,-1},limit).value();
        auto damage=lib.cut({},point,radius);
        double pickCut=elapsed(start);
        start=Clock::now();
        auto rec=lib.encode(4,damage);
        auto loaded=lib.decode(4,rec);
        double codec=elapsed(start);
        if(loaded!=damage)throw std::logic_error("Mask mismatch");
        double local{},fresh{};
        size_t n{},bytes{},fullIndices{},fullBytes{},activeIndices{},retained{};
        for(int j=0;j<2;++j) {
            if((pass+i+j)%2) {
                start=Clock::now();
                auto p=base;
                p.update(lib,Path::greedy,4,loaded);
                std::vector<preview::IndexRange> draws;
                p.draw(4,0,draws);
                local=elapsed(start);
                for(auto &[_,words]:p.writes)bytes+=4*words.size();
                for(auto r:draws)activeIndices+=r.count;
                n=p.copies.at(4).patches.size();
                retained=p.live();
            } else {
                start=Clock::now();
                Ranges all;
                auto expanded=stoveSurface(a,Path::greedy,lib.expand(loaded),lib.full,all);
                Stream stream(expanded,base.start);
                fresh=elapsed(start);
                fullIndices=expanded.indices.size();
                fullBytes=stream.words.size()*4;
            }
        }
        if(fullIndices!=activeIndices)throw std::logic_error("Index count mismatch");
        unsigned removed=0;
        for(auto &[_,mask]:damage)for(unsigned v:mask)removed+=std::popcount(v);
        std::cout<<(tree?"trunk":"arch")<<','<<pass<<','<<radius<<','<<a.cells[0]<<','<<a.shaped[0]<<','<<a.chunks[0]
            <<','<<a.words.size()*4<<','<<lib.packed.size()*4<<','<<flatCount<<','<<flatBytes
            <<','<<original.at(0).count/3<<','<<base.live()<<','<<author<<','<<pack<<','<<faces<<','<<greedy
            <<','<<removed<<','<<damage.size()<<','<<n<<','<<activeIndices/3<<','<<rec.size()*4
            <<','<<bytes<<','<<retained<<','<<fullBytes<<','<<pickCut<<','<<codec<<','<<local<<','<<fresh<<'\n';
    }
}
}
int main() {
    std::cout<<"subject,pass,radius,cells,shaped,blocks,source_B,packed_B,faces_tri,faces_B,greedy_tri,greedy_B,"
        "author_us,pack_us,faces_us,greedy_us,removed,masks,replacements,cut_tri,edit_B,staged_B,"
        "live_B,fresh_mesh_B,pick_cut_us,codec_us,local_us,fresh_us\n";
    for(int i=0;i<7;i++)for(int j=0;j<2;++j)run(i,(i+j)%2);
}
