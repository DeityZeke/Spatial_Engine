#include "shared_world.hpp"
#include <chrono>
#include <iostream>

int main() try {
    using namespace clearing;
    Terrain t;
    shared::populate(t,3701);
    const auto stand=t.stand();
    unsigned start=0;
    auto shake=[&] {
        while(start<stand->trees.size()) {
            auto i=start++;
            if(stand->trees[i].species==forest::oak && t.timber.shed(t,i))return;
        }
        throw std::runtime_error("missing tree");
    };
    for(unsigned i=0;i<64;++i)shake();
    for(unsigned i=0;i<2400 && t.timber.foliage.flying();++i)t.advance();
    if(t.timber.foliage.flying())throw std::runtime_error("litter still moving");
    LocalFields reference,retained;
    WorldImage::Settled cursor;
    WorldImage::refresh(reference,t,false,true);
    WorldImage::refresh(retained,t,false,true,false,&cursor);
    if(!cursor.size())return 2;
    shake();
    using Clock=std::chrono::steady_clock;
    std::cout<<"step,settled_prefix,groups,pages,full_us,retained_us\n";
    for(unsigned i=0;i<90;++i) {
        t.advance();
        if(i%3!=2)continue;
        auto time=[&](bool reuse) {
            auto startTime=Clock::now();
            WorldImage::refresh(reuse?retained:reference,t,false,true,false,reuse?&cursor:nullptr);
            return std::chrono::duration<double,std::micro>(Clock::now()-startTime).count();
        };
        double full,incremental;
        if(i%2){full=time(false);incremental=time(true);}
        else{incremental=time(true);full=time(false);}
        if(reference.pages.size()!=retained.pages.size() || reference.clock!=retained.clock)return 3;
        for(auto &[key,page]:reference.pages)if(*retained.pages.at(key)!=*page)return 4;
        std::cout<<i+1<<','<<cursor.size()<<','<<t.timber.foliage.clouds().size()<<','
                 <<reference.pages.size()<<','<<full<<','<<incremental<<'\n';
    }
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
