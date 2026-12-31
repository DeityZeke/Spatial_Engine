#include "litter_view.hpp"
#include "leaves.hpp"
#include <bit>
#include <chrono>
#include <iostream>
#include <source_location>

using namespace clearing;
using spatial::Vec;
namespace {
using Words=std::span<const std::uint32_t>;
void check(bool ok,std::source_location line=std::source_location::current()) {
    if(!ok)throw std::runtime_error("Litter check line "+std::to_string(line.line()));
}
Vec normal(Vec p){return p*(1./length(p));}

// Reconstruct signed, packed basis vectors independently. Project actual
// folded sheet points, without using the conservative sphere bounds.
void verify(Words packet,Vec forward,bool crowded=false) {
    check(packet.size()<=LitterView::end-LitterView::start && packet[0]);
    unsigned first=2041+7*packet[0];
    check(first<=packet.size());
    std::vector<unsigned> seen(packet[0]);
    for(unsigned tile=1;tile<=2040;tile++) {
        unsigned count=packet[tile]&255;
        check(count<=64 && packet[tile]>>8==first && first+count<=packet.size());
        for(unsigned i=0;i<count;i++) {
            unsigned r=packet[first++];
            check(r>=2041 && (r-2041)%7==0 && (r-2041)/7<packet[0]);
            ++seen[(r-2041)/7];
        }
    }
    check(first==packet.size());
    Vec right=normal(cross({0,1,0},forward)),down=cross(right,forward);
    auto decode=[](unsigned bits) {
        auto lane=[](unsigned n){return double(int((n+128)&255)-128);};
        return normal({lane(bits),lane(bits>>8),lane(bits>>16)});
    };
    for(unsigned i=0;i<packet[0];++i) {
        check(seen[i]>0);
        unsigned k=2041+7*i;
        Vec centre{std::bit_cast<float>(packet[k]),std::bit_cast<float>(packet[k+1]),
                   std::bit_cast<float>(packet[k+2])};
        Vec a=decode(packet[k+3]),b=decode(packet[k+4]);
        check(std::abs(dot(a,b))<.02);
        b=normal(b-a*dot(a,b));
        double scale=std::bit_cast<float>(packet[k+5]);
        check(scale>.05 && scale<.2);
        if(crowded)continue; // an overfull tile deliberately keeps a subset
        for(double u:{-1.,-.5,0.,.5,1.})for(double v:{-.5,0.,.5}) {
            Vec p=centre+(a*u+b*v-cross(a,b)*(.265*std::abs(v)))*scale;
            double pixel=974./dot(p,forward);
            int x=int(std::floor(960+pixel*dot(p,right)));
            int y=int(std::floor(540+pixel*dot(p,down)));
            if(x<0 || x>=1920 || y<0 || y>=1080)continue;
            unsigned range=packet[1+x/32+60*(y/32)];
            auto ids=packet.subspan(range>>8,range&255);
            check(std::find(ids.begin(),ids.end(),k)!=ids.end());
        }
    }
}
}

int main() {
    static_assert(LitterView::start==1919177 && LitterView::end<=2088956);
    using Clock=std::chrono::steady_clock;
    Vec eye{1100,40,-810},forward=normal({.08,-.06,1});
    LitterView view;
    auto empty=view.update({},eye,forward,0);
    check(empty.size()==1 && !empty[0] && view.update({},eye,forward,1).empty());
    std::vector<LeafCloud> clouds;
    for(unsigned k=0;k<8;k++) {
        Vec centre=eye+Vec{(int(k%4)-1.5)*2.65,k<4?-1.75:.85,7.};
        clouds.push_back({centre,{2,-.8,0},1200,k,100+k,true,normal({.25,1,-.2})});
    }
    auto resting=view.update(clouds,eye,forward,0);
    verify(resting,forward);
    auto restingBytes=resting.size_bytes();
    check(view.update(clouds,eye,forward,87).empty());
    clouds.front().normal={0,1,0};
    check(!view.update(clouds,eye,forward,87).empty());
    clouds.back().resting=false;
    check(!view.update(clouds,eye,forward,87).empty());
    check(!view.update(std::span(clouds).first(7),eye,forward,87).empty());
    for(auto &cloud:clouds)cloud.resting=false;
    auto moving=view.update(clouds,eye,forward,87);
    verify(moving,forward);
    std::vector<unsigned> copy(moving.begin(),moving.end());
    check(view.update(clouds,eye,forward,87).empty());
    check(!view.update(clouds,eye,forward,88).empty());
    view.clear();
    auto replay=view.update(clouds,eye,forward,87);
    check(std::equal(copy.begin(),copy.end(),replay.begin(),replay.end()));
    auto hidden=view.update(clouds,eye,forward*(-1),87);
    check(hidden.size()==1 && !hidden[0]);
    check(view.update(clouds,eye+Vec{0,0,-80},forward,87).empty());
    clouds.clear();
    for(unsigned k=0;k<96;k++)
        clouds.push_back({eye+Vec{(int(k%12)-5.)*.68,(int(k/12)-4.)*.65,9.},
                          {3,-.83,1},2500,k%8,120+k,false});
    auto start=Clock::now();
    size_t bytes=0;
    for(int i=0;i<60;i++)bytes+=view.update(clouds,eye,forward,i/60.).size_bytes();
    double active=std::chrono::duration<double,std::micro>(Clock::now()-start).count()/60.;
    for(auto &cloud:clouds)cloud.resting=true;
    verify(view.update(clouds,eye,forward,1),forward,true);
    start=Clock::now();
    for(int i=0;i<600;++i)check(view.update(clouds,eye,forward,i/60.).empty());
    double idle=std::chrono::duration<double,std::micro>(Clock::now()-start).count()/600.;
    for(unsigned k=0;k<1600;k++)
        clouds.push_back({eye+Vec{(int(k%50)-25.)*.49,(int(k/50)-16.)*.4,12.},
                          {3,-.83,1},5500,k%8,750+k,false});
    auto full=view.update(clouds,eye,forward,0);
    verify(full,forward,true);
    std::cout<<"8 species "<<restingBytes<<" B, 96 clouds mean moving "<<active<<" us "
             <<bytes/60<<" B, still "<<idle<<" us 0 B, saturated "<<full[0]
             <<" representatives "<<full.size_bytes()<<" B\n";
}
