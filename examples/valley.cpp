#include "valley.hpp"

namespace spatial::examples {
using records::valid;
namespace {
constexpr double rho=SettledBasin::density;
Domains valleyTerrain(unsigned flags) {
    constexpr unsigned width=Valley::width,depth=Valley::depth;
    std::array<double,width*depth> bed;
    auto sq=[](double x) {return x*x;};
    for(unsigned z=0;z<depth;++z) for(unsigned x=0;x<width;++x) {
        double upper=sq((x-6.)/4.8)+sq((z-7.)/5.4);
        double lower=sq((x-29.)/5.5)+sq((z-13.)/7.3);
        double slope=std::clamp((x-10.)*.23,0.,3.);
        double hill=.4*std::cos(z*.71+x*.41)+.6*std::sin(x*.32-z*.41);
        double y=x<=22 ? std::max(8.875-slope,9.375-slope+hill) :
                          std::max(2.875,3.625+hill-.0625*(x-23));
        if(upper<1) y=5.25;
        if(lower<1.25) y=1.375;
        if(lower<1) y=.25;
        bed[z*width+x]=std::round(y*16)/16;
    }
    // Only the terrain authoring recipe specifies routes. The solver
    // receives ordinary solid geometry without outlet or lake labels.
    std::vector<unsigned> path;
    unsigned k=0;
    auto main=[&](unsigned x,unsigned z) {
        double y=7.-.125*k;
        path.push_back(z*width+x);
        bed[z*width+x]=y;
        ++k;
    };
    for(unsigned x=11;x<=13;++x) main(x,7);
    for(unsigned z=8;z<=10;++z) main(13,z);
    for(unsigned x=14;x<=17;++x) main(x,10);
    main(17,9);main(17,8);
    for(unsigned x=18;x<=20;++x) main(x,8);
    for(unsigned z=9;z<=11;++z) main(20,z);
    main(21,11);main(22,11);
    bed[Valley::landing]=(flags&8)?2.5:1.;
    bed[Valley::landing+1]=.6875;
    k=0;
    auto branch=[&](unsigned x,unsigned z) {
        path.push_back(z*width+x);
        bed[z*width+x]=6.375-.15625*k;
        ++k;
    };
    for(unsigned z=13;z<=16;++z) branch(7,z);
    for(unsigned x=8;x<=12;++x) branch(x,16);
    branch(12,17);branch(12,18);
    for(unsigned x=13;x<=20;++x) branch(x,18);
    branch(20,17);
    for(unsigned x=21;x<=24;++x) branch(x,17);
    branch(24,16);branch(24,15);
    // Graded banks keep the channel readable. Leave taller material at
    // both sills and around the possible dam, so floodwater can back up.
    for(unsigned i=0;i<bed.size();++i) {
        if(bed[i]<2 || i==Valley::landing || i==Valley::landing+1 ||
           std::find(path.begin(),path.end(),i)!=path.end()) continue;
        double x=i%width,z=i/width;
        if(sq((x-6)/4.8)+sq((z-7)/5.4)<1.6) continue;
        double bank=bed[i];
        double limit=0;
        for(auto j:path) {
            double d=std::hypot(x-j%width,z-j/width);
            if(d>4 || (x>=23 && j%width<23)) continue;
            double y=bed[j]+(j/width<13?.6875:1.0625);
            bank=std::min(bank,y+.625*(d-1));
            if(d==1) limit=std::max(limit,y);
        }
        if(x>=11 && x<=16 && z>=7 && z<=11) limit=std::max(limit,7.875);
        bed[i]=std::round(std::max(limit,bank)*16)/16;
    }
    if(flags&1) bed[Valley::dam]=8.625;
    if(!(flags&2)) bed[Valley::cut]=9.25;
    if(flags&4) for(unsigned j=0;j<7;++j)
        bed[path[j]]=std::min(bed[path[j]],6.375-j*.03125);
    Scene terrain;
    for(unsigned i=0;i<bed.size();++i) {
        double x=i%width,z=i/width;
        terrain.items.push_back({i+1,alignedBox({{x,-1,z},{x+1,bed[i],z+1}}),0});
    }
    Domain land{1,0,{},std::make_shared<const Obstacles>(terrain)};
    return Domains(1,{&land,1});
}
Liquid fresh(double m3) {
    return {m3*rho,m3*rho*WaterPool::specificHeat*12.};
}
}

Valley::Valley():water(width,depth,valleyTerrain(0)) {
    water.pour(source,fresh(195.));
    water.pour(lake,fresh(85.));
    // Warm up through the real route. No stream refill or implicit rain.
    for(unsigned i=0;i<1200;++i) advance();
}
const char *Valley::key(int key) {
    if(key=='A') {water.pour(source,fresh(20));return "Added 20 m3";}
    if(key=='R') {
        auto kg=std::min(20000.,water.storedM3(source)*rho);
        if(kg<20000) return "Need 20 m3 in upper pool";
        water.drain(source,kg);
        return "Removed 20 m3";
    }
    unsigned change=key=='D'?1:key=='B'?2:key=='E'?4:key=='L'?8:0;
    if(!change) return "";
    water.rebase(valleyTerrain(flags^change));
    flags^=change;
    if(change==1) return dammed()?"Dam raised":"Dam removed";
    if(change==2) return diverted()?"Bypass cut":"Bypass filled";
    if(change==4) return excavated()?"Outlet lowered":"Outlet restored";
    return raised()?"Landing raised":"Landing lowered";
}
save::Bytes Valley::checkpoint() const {
    records::Writer w;
    w.put(0x31594c56); // VLY1
    w.put(flags);
    auto state=water.checkpoint();
    w.data.insert(w.data.end(),state.begin(),state.end());
    records::seal(w);
    return std::move(w.data);
}
Valley Valley::restore(records::View bytes) {
    auto r=records::openChecked(bytes);
    valid(r.get()==0x31594c56);
    auto f=r.get();
    valid(f<=15 && r.rest.size()>=12);
    auto payload=records::Reader{r.rest};
    payload.get();
    valid(payload.get()==width && payload.get()==depth);
    return Valley(f,NaturalWater::restore(r.rest,valleyTerrain(f)));
}
} // namespace spatial::examples
