#include "station_sound.hpp"
#include "woodland_sound.hpp"
#include "living_sites.hpp"
#include <source_location>
#include <iostream>

namespace {
using namespace clearing;
using namespace clearing::shared;
void check(bool value,std::source_location line=std::source_location::current()) {
    if(!value)throw std::runtime_error("audio station check "+std::to_string(line.line()));
}
SoundScene measure(Trial id,const LivingSite &site) {
    Measurement m{site.sample(),1,true,false};
    return stationSound(id,m);
}
void audible(SoundScene sample) {
    WoodlandSound reader;
    std::array<StereoFrame,9600> pcm{};
    reader.fill(pcm,sample);
    check(std::ranges::any_of(pcm,[](auto frame){return frame[0]!=0 || frame[1]!=0;}));
}
}
int main() try {
    using enum Trial;
    LivingSite room(ear);
    for(unsigned i=0;i<120;++i)room.advance(i+1);
    auto before=room.sample();
    auto scene=measure(ear,room);
    check(scene.indoors && scene.fire>0 && scene.firePan!=0);
    audible(scene);
    check(room.sample()==before);
    check(room.key('V'));
    auto reverse=measure(ear,room);
    check(reverse.fire==scene.fire && std::abs(reverse.firePan+scene.firePan)<1.e-5);
    check(room.key('X'));
    auto away=measure(ear,room);
    check(!away.indoors && away.windSpeed>0 && away.fireGain<scene.fireGain);
    check(room.key('F'));
    check(measure(ear,room).fire==0);
    LivingSite jet(jetSound);
    for(unsigned i=0;i<20;++i)jet.advance(i+1);
    auto flow=measure(jetSound,jet);
    check(flow.stream>0 && flow.impactGain>0 && flow.wetImpact);
    audible(flow);
    check(jet.key('V'));
    jet.advance(21);
    check(measure(jetSound,jet).stream==0);
    LivingSite pan(panSound);
    check(pan.sample()[4]>=160.);
    check(pan.key('V'));
    auto splash=measure(panSound,pan);
    check(splash.sizzle>0 && splash.panGain>0);
    audible(splash);
    Measurement held{pan.sample(),1,false,false};
    check(stationSound(panSound,held).sizzle==0);
    for(unsigned i=1;i<=180*60 && !pan.sample()[1];++i)pan.advance(i);
    auto boil=measure(panSound,pan);
    check(boil.bubbles>0 && boil.sizzle==0);
    audible(boil);
} catch(const std::exception &error) {
    std::cerr<<error.what()<<'\n';
    return 1;
}
