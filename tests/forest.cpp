#include "forest.hpp"
#include "canopy.hpp"
#include <cstdio>
using namespace clearing::forest;
namespace {
Word fine(const std::vector<Word> &w,size_t base,int i) {
    return (w.at(base+i/2)>>(16*(i&1)))&65535;
}
// Inspect physical cuts and voids in the live secondary payload separately
// from the WQ7 envelope projection. Colour-only changes cannot pass this.
bool relief(const Library &lib) {
    const auto &w=lib.words;
    if(w.size()+libraryOffset>maxWords || w.at(sprayBase)+8*reed*sprayStride!=w.size())return false;
    unsigned cursor=w.at(barkBase);
    for(int kind=0;kind<reed;kind++) {
        unsigned carvedCells=0,incisions=0,fissures=0;
        for(int block=0;block<11200;block++) {
            auto p=w.at(w.at(kind)+block);
            if(!p)continue;
            for(int j=0;j<512;j++) {
                auto v=w.at(p+j);
                if(!carved(v))continue;
                if(w.at(barkBase)+((v>>12)-1)*barkStride!=cursor)return false;
                if(((w.at(cursor)>>18)&255)!=0 || !w.at(cursor))return false;
                unsigned cuts=0,empty=0;
                for(int q=0;q<64;q++) {
                    auto micro=fine(w,cursor+1,q);
                    auto cut=(micro>>8)&31;
                    if(micro && !cut)return false;
                    cuts+=cut && cut!=31;
                    empty+=!micro;
                }
                ++carvedCells;
                if(cuts && empty)++incisions;
                if(!(w.at(cursor)>>26) && empty)++fissures;
                cursor+=barkStride;
            }
        }
        // Birch has shallow lenticels. These may stay in the surface layer.
        if(!incisions || (kind!=birch && !fissures))return false;
        unsigned blades=0,windows=0,layered=0;
        for(int i=0;i<8;i++) {
            auto base=w.at(sprayBase)+(kind*8+i)*sprayStride;
            // Independent vertical columns through every 32^3 stamp.
            for(int q=0;q<1024;q++) {
                unsigned runs=0;
                bool last=false;
                for(int y=0;y<32;y++) {
                    Word v=fine(w,base,q+1024*y);
                    if(v && !((v>>8)&31))return false;
                    if(v>>13)++blades;
                    if(v && !last)++runs;
                    last=v!=0;
                }
                windows+=!runs;
                layered+=runs>1;
            }
            for(int k=0;k<64;k++) {
                int start=8*(k%4)+256*(k/4%4)+8192*(k/16);
                Word plate=w.at(base+16384+k);
                bool leaf=false,match=false;
                for(int j=0;j<512;j++) {
                    auto v=fine(w,base,start+j%8+32*(j/8%8)+1024*(j/64));
                    if(v>>13) {leaf=true;match|=plate==v;}
                }
                if(leaf!=match || (!leaf && plate))return false;
            }
        }
        std::printf("%s bark %u cut-with-gaps %u full-carved %u blade cells %u clear %u layered %u\n",
                    names[kind],carvedCells,incisions,fissures,blades,windows,layered);
        if(!blades || !windows || !layered || blades>8*32768/2)return false;
    }
    return cursor==w.at(sprayBase);
}
// Check sun-space lookup from the receiver, independently of how the
// producer clips each model into its overlapping directory columns.
bool parallelRays() {
    using G=spatial::Geology;
    G g(4000,384,G::defaultSeed,3701,true,G::Layout::riverlands);
    formations::Landscape map(g,true,true,formations::Landscape::Recipe::wild);
    Stand stand(map,g);
    auto packet=stand.publish();
    auto masks=Canopy::build(packet);
    if(masks.size()!=Canopy::words)return false;
    auto scalar=[&](unsigned i){return std::bit_cast<float>(packet[i]);};
    unsigned rays=0,skipped=0;
    for(unsigned n=0;n<stand.trees.size();++n) {
        auto record=stand.instanceWord(n);
        auto &tree=stand.trees[n];
        auto &model=library().report[tree.species];
        double r=tree.scale*std::sqrt(model.radius2);
        for(int d=0;d<8;++d)for(int h=0;h<3;++h) {
            double phase=d*.7853981633974483;
            auto p=tree.p+Vec{std::cos(phase)*r,tree.scale*(.5*h*model.top-12.),std::sin(phase)*r};
            if(std::abs(p.x)>=2000 || std::abs(p.z)>=2000)continue;
            int x=int((p.x+2000)/16),z=int((p.z+2000)/16);
            unsigned tile=x+250*z,head=1+4*tile;
            auto count=packet.at(head+1);
            if(count>32){++skipped;continue;}
            auto first=packet.begin()+packet.at(head);
            auto ref=std::find(first,first+count,record);
            if(ref==first+count)return false;
            float travel=float((n*3+d*7+h)%48);
            float rx=float(p.x)+travel*.8f+2000-16*x;
            float rz=float(p.z)-travel*.317f+2000-16*z;
            float ry=float(p.y)-travel*.51f-scalar(head+2);
            int u=std::clamp(int(8*(rz+rx*.317f/.8f)/(16+16*.317f/.8f)),0,7);
            int v=std::clamp(int(8*(ry+rx*.51f/.8f)/(scalar(head+3)-scalar(head+2)+16*.51f/.8f)),0,7);
            if(!(masks.at(16*tile+u)&masks.at(16*tile+8+v)&(1u<<(ref-first))))return false;
            ++rays;
        }
    }
    std::printf("Sun mask checks %u, dense column fallbacks %u\n",rays,skipped);
    return rays>1000000;
}
}
int main(){
    Library specimens(true);
    std::printf("Library words %zu\n",specimens.words.size());
    if(!relief(specimens))return 10;
    if(!parallelRays())return 11;
    for(int i=0;i<types;++i) {
        auto s=specimens.report[i];
        std::printf("%s limbs %d sprays %d wood %d leaves %d shaped %d",names[i],s.limbs,s.sprays,s.wood,s.leaves,s.shaped);
        if(!s.wood || !s.leaves || !s.shaped)return 1;
        for(int k=0;k<3;++k)std::printf(" %.4f",double(s.overlap[k])/s.either[k]);
        std::puts("");
        if(i<reed)for(int k=0;k<3;k++)if(s.overlap[k]*100<s.either[k]*99)return 2;
        int wood=0,leaves=0,shaped=0;
        auto &packed=specimens.words;
        for(int j=0;j<20*20*28;j++){
            auto offset=packed.at(packed.at(i)+j);
            if(!offset)continue;
            for(int k=0;k<512;k++){
                auto word=envelope(packed,i,packed.at(offset+k));
                if(!word)continue;
                int x=j%20*8+k%8-80,z=j/20%20*8+k/8%8-80;
                int y=j/400*8+k/64;
                auto bounds=packed.at(sprayBase+1+i);
                if(y>=int(bounds>>8))return 11;
                for(int a:{x,x+1})for(int b:{z,z+1}) {
                    if(a*a+b*b>s.radius2 || std::max(std::abs(a),std::abs(b))>int(bounds&255))return 12;
                }
                if(i>=reed && (word>>30)!=1)return 3;
                if((word>>(i<reed?18:21))&255u)++leaves;else ++wood;
                if(i<reed?word>>26:word&(1u<<29))++shaped;
            }
        }
        if(wood!=s.wood || leaves!=s.leaves || shaped!=s.shaped)return 4;
    }
    // Compare serial qualification against the complete production batch, including bark offsets.
    if(specimens.words!=library().words)return 5;
    using Map=formations::Landscape;
    for(auto seed:{3701u,717u,9011u}){
        spatial::Geology g(4000,384,spatial::Geology::defaultSeed,seed,true);
        Map map(g,true,true,Map::Recipe::wild);
        Stand stand(map,g);
        std::array<unsigned,types> census{};
        for(auto &t:stand.trees)++census[t.species];
        auto words=stand.publish();
        if(words!=Stand(map,g).publish() || words[0]!=libraryOffset)return 6;
        for(int i=0;i<heather;i++){
            if(!census[i] || stand.focus[i]<0 || stand.trees.at(stand.focus[i]).species!=i)return 7;
        }
        std::vector<bool> seen(stand.trees.size());
        unsigned start=1+tiles*tiles*4;
        for(int j=0;j<tiles*tiles;j++) {
            auto offset=words[1+4*j];
            for(unsigned k=0;k<words[2+4*j];k++){
                unsigned p=words.at(offset+k);
                unsigned t=(p-start)/8;
                if((p-start)%8 || words.at(p+6)!=stand.trees.at(t).species)return 8;
                seen.at(t)=true;
            }
        }
        for(bool b:seen)if(!b)return 9;
        std::printf("%u trees %zu bytes %zu",seed,stand.trees.size(),words.size()*4);
        for(auto n:census)std::printf(" %u",n);
        std::puts("");
    }
}
