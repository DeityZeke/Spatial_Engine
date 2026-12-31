#include "forest.hpp"
#include <cstdio>
using namespace clearing::forest;
int main(){
    Library specimens(true);
    std::printf("Library words %zu\n",specimens.words.size());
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
                if(i>=reed && (word>>30)!=1)return 3;
                if((word>>(i<reed?18:21))&255u)++leaves;else ++wood;
                if(i<reed?word>>26:word&(1u<<29))++shaped;
            }
        }
        if(wood!=s.wood || leaves!=s.leaves || shaped!=s.shaped)return 4;
    }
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
