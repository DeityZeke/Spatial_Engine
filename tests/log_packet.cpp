#include "terrain.hpp"
#include <bit>
#include <iostream>
#include <source_location>

using namespace clearing;
using namespace clearing::forest;
namespace {
void check(bool ok,std::source_location line=std::source_location::current()) {
    if(!ok)throw std::runtime_error("Log packet check at "+std::to_string(line.line()));
}
// Apply only the transfers sent to the client. Reconstruct the tile set
// by rotating corners individually, independent of Rigid::bounds.
struct Draw {
    LogPacket layer;
    std::vector<Word> device=std::vector<Word>(logEnd-logStart,~0u);
    size_t apply(const Stand &stand,const Harvest &owner) {
        size_t bytes=0;
        for(auto w:layer.update(stand,owner)) {
            check(w.offset>=logStart && w.offset+w.words.size()<=logEnd);
            std::copy(w.words.begin(),w.words.end(),device.begin()+w.offset-logStart);
            bytes+=w.words.size_bytes();
        }
        check(device[0]==owner.logs().size() && layer.update(stand,owner).empty());
        return bytes;
    }
    unsigned audit(const Stand &stand,const Harvest &owner) const {
        auto value=[&](unsigned i){return double(std::bit_cast<float>(device.at(i)));};
        auto point=[&](unsigned i){return Vec{value(i),value(i+1),value(i+2)};};
        std::map<unsigned,std::vector<unsigned>> wanted;
        unsigned i=1;
        for(auto &[key,log]:owner.logs()) {
            auto &tree=stand.trees.at(log.index);
            auto &shape=library().report[tree.species];
            check(device.at(i+4)==stand.instanceWord(log.index));
            check(device.at(i+7)==tree.variation);
            Word tag=device.at(i+6);
            check((tag&255)==tree.species && ((tag>>8)&7)==5 && (tag>>13)==log.low);
            int left=250,right=0,nearZ=250,farZ=0;
            auto tile=[](double a){return std::clamp(int((a+2000)/16),0,249);};
            for(int x:{-shape.halfWidth,shape.halfWidth})for(int z:{-shape.halfWidth,shape.halfWidth})
            for(int y:{int(log.low),shape.top}) {
                Vec local{double(x),double(y)-12.,double(z)};
                auto p=log.pose.point(local*tree.scale);
                auto packed=point(i)+(point(i+8)*x+point(i+11)*(y-12.)+point(i+14)*z)*value(i+3);
                check(length(p-packed)<.00025);
                left=std::min(left,tile(p.x-.015));
                right=std::max(right,tile(p.x+.015));
                nearZ=std::min(nearZ,tile(p.z-.015));
                farZ=std::max(farZ,tile(p.z+.015));
            }
            for(int z=nearZ;z<=farZ;++z)for(int x=left;x<=right;++x)wanted[x+250*z].push_back(i);
            i+=17;
        }
        constexpr unsigned directory=1499265-logStart;
        for(unsigned tile=0;tile<250*250;++tile) {
            auto ref=device.at(directory+tile);
            auto it=wanted.find(tile);
            if(it==wanted.end()){check(!ref);continue;}
            check(ref>=250*250 && device.at(directory+ref)==it->second.size());
            for(auto id:it->second)check(device.at(directory+(++ref))==id);
        }
        return unsigned(wanted.size());
    }
};
}
int main() {
    Terrain t;
    t.populate(true,true,3701,true,Uplands::Recipe::wild,Geology::Layout::riverlands);
    auto stand=t.stand();
    Draw image;
    check(image.apply(*stand,t.timber)==4);
    for(auto kind:{oak,redwood}) {
        auto index=stand->focus[kind];
        check(index>=0);
        for(int j=0;j<4;++j)check(t.chop(unsigned(index),0));
    }
    auto first=image.apply(*stand,t.timber);
    auto initial=image.audit(*stand,t.timber);
    size_t largest=0,updates=0;
    auto falling=[&] {
        for(auto &[id,log]:t.timber.logs())if(!log.settled)return true;
        return false;
    };
    int ticks=0;
    for(;falling() && ticks<1200;++ticks) {
        t.timber.tick(t);
        auto bytes=image.apply(*stand,t.timber);
        largest=std::max(bytes,largest);
        updates+=bytes;
        if(ticks%20==0)image.audit(*stand,t.timber);
    }
    auto final=image.audit(*stand,t.timber);
    check(ticks && ticks<1200 && largest<4096 && t.timber.logs().size()==2);
    image.layer.clear();
    check(image.apply(*stand,t.timber)>250000);
    image.audit(*stand,t.timber);
    while(!t.timber.logs().empty()) {
        check(t.timber.gather(t.timber.logs().begin()->first));
        check(image.apply(*stand,t.timber)>0);
        for(int j=0;falling() && j<1200;++j)t.timber.tick(t);
        check(!falling());
        image.apply(*stand,t.timber);
        if(!t.timber.logs().empty())image.audit(*stand,t.timber);
    }
    check(!image.device[0]);
    std::cout<<"two detached, first "<<first<<" B, "<<ticks<<" changed ticks, "<<updates
             <<" B total in motion, "<<largest<<" B peak, "<<initial<<" -> "<<final<<" tiles\n";
}
