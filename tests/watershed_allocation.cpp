#include "watershed.hpp"
#include <bit>
#include <cstdlib>
#include <iostream>
#include <new>

// Inject only into advance(), isolated from other tests and checkpoint writing.
namespace {
int failAfter=-1;
}
void *operator new(size_t bytes) {
    if(failAfter>=0 && failAfter--==0)throw std::bad_alloc();
    if(auto p=std::malloc(bytes?bytes:1))return p;
    throw std::bad_alloc();
}
void operator delete(void *p) noexcept {std::free(p);}
void operator delete(void *p,size_t) noexcept {std::free(p);}

namespace {
using W=formations::Watershed;
using spatial::records::valid;
bool retry(const W &start,const W &control,bool half) {
    auto original=start.checkpoint(),result=control.checkpoint();
    bool passed=true;
    for(int ordinal=0;;++ordinal) {
        auto trial=start;
        failAfter=ordinal;
        try {
            trial.advance(half);
            failAfter=-1;
            valid(ordinal>0 && trial.checkpoint()==result);
            return passed;
        } catch(const std::bad_alloc &) {
            failAfter=-1;
        }
        auto before=start.inventory(),after=trial.inventory();
        bool intact=trial.checkpoint()==original && trial.resident()==start.resident() &&
                    trial.wetMask()==start.wetMask() && trial.last.edges==start.last.edges;
        trial.advance(half);
        bool matches=trial.checkpoint()==result && trial.wetMask()==control.wetMask();
        passed&=intact && matches;
        std::cout<<half<<','<<start.resident()<<','<<ordinal<<','<<after.kg-before.kg<<','
                 <<after.joules-before.joules<<','<<intact<<','<<matches<<'\n';
    }
}
}
int main() {
    spatial::Geology g(4000,384,3701,3701,true);
    formations::Landscape map(g,true,true,formations::Landscape::Recipe::incised);
    std::cout<<"half,existing_pages,fail_after,delta_kg,delta_J,intact,retry\n";
    bool passed=true;
    for(bool half:{false,true}) {
        W live(map,W::Layout::regions);
        // Use the independent whole layout to locate admission events.
        W control(map);
        live.feeding=control.feeding=true;
        int checked=0;
        for(int i=0;i<9600 && checked<2;++i) {
            for(int j=0;j<5;++j){live.advance(half);control.advance(half);}
            control.advance(half);
            unsigned owners=0;
            for(int k=0;k<W::triangles;++k)if(control.volume(k))owners|=1u<<W::owner(k);
            if(std::popcount(owners)>live.resident()) {
                auto expected=live;
                expected.advance(half);
                valid(expected.checkpoint()==control.checkpoint());
                passed&=retry(live,expected,half);
                ++checked;
            }
            live.advance(half);
        }
        valid(checked==2);
    }
    return passed?0:1;
}
