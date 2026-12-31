#include "geology.hpp"
#include <algorithm>
#include <queue>
#include <source_location>
#include <string>

using namespace spatial;
namespace {
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok)throw std::runtime_error("territories line "+std::to_string(at.line()));
}
void reject(auto op) {
    try {op();} catch(const std::invalid_argument &) {return;}
    check(false);
}
Geology world(unsigned seed) {return Geology(4000,384,Geology::defaultSeed,seed);}
void plan(const Geology &g) {
    std::array<unsigned,16> count{};
    for(int z=-1990;z<2000;z+=20)for(int x=-1990;x<2000;x+=20) {
        auto t=g.territory(x,z);
        check(t.id<16 && t.name && t.mixing>=0 && t.mixing<=1);
        check(t.warmth>=0 && t.warmth<=1 && t.moisture>=0 && t.moisture<=1);
        check(t.influence>=0 && t.influence<=1);
        check((t.influence>0)==(x< -500 && std::max(std::abs(x+880),std::abs(z-16))>96));
        ++count[t.id];
    }
    for(auto n:count)check(n*400>=900*900 && n*400<=1100*1100);
    for(int z=-1500;z<2000;z+=1000)for(int x=-1500;x<2000;x+=1000)
        check(g.territory(x,z).id==unsigned((x+1500)/1000+4*((z+1500)/1000)));
    reject([&]{g.territory(-2001,10);});
    reject([&]{g.territory(0,2000);});
}
void generate(const Geology &g) {
    Geology prior;
    auto fresh=Geology::restore(g.checkpoint());
    check(fresh.regionSeed()==g.regionSeed() && fresh.checkpoint()==g.checkpoint());
    for(int z=-1999;z<2000;z+=37)for(int x=-1999;x<2000;x+=41) {
        auto c=g.column(x,z);
        auto p=prior.column(x,z);
        check(c.elevation==g.relief(x+.5,z+.5) && c.top==int(std::floor(c.elevation+.5)));
        check(c.top<512 && c.top> -192);
        if(g.territory(x+.5,z+.5).influence==0)
            check(p.elevation==c.elevation && p.upperGap()==c.upperGap() &&
                  g.sample(c,c.top-1)==prior.sample(p,c.top-1) && g.sample(c,12)==prior.sample(p,12));
        // The plain has sufficient cover over the legacy caves. New
        // entrances belong to the carbonate profile much farther south.
        if(x< -680 && z>250 && z<850)
            for(int y=c.top-8;y<c.top;++y)check(Geology::solid(g.sample(c,y)));
        auto d=fresh.column(x,z);
        check(c.elevation==d.elevation && c.upperGap()==d.upperGap());
        check(g.sample(p,30)==Rock::unknown && prior.sample(c,30)==Rock::unknown);
    }
    for(int z=-70;z<112;z+=3)for(int x=-974;x< -786;x+=4) {
        auto a=prior.column(x,z),b=g.column(x,z);
        check(a.elevation==b.elevation && a.upperGap()==b.upperGap());
        for(int y=0;y<180;++y)check(prior.sample(a,y)==g.sample(b,y));
    }
    // Survey exposed clay on the axes of the Old Channel overlook. A
    // complete ring or a change to colour alone must fail this check.
    auto focus=g.westView(3).aim;
    auto probe=[&](int dx,int dz) {
        int clay=0;
        double low=512;
        for(int k=0;k<190;++k) {
            auto c=g.column(int(std::floor(focus.x))+k*dx,int(std::floor(focus.z))+k*dz);
            if(g.sample(c,c.top-1)==Rock::clay) {
                ++clay;
                low=std::min(low,c.elevation);
            }
        }
        return std::pair{clay,low};
    };
    check(!probe(-1,0).first);
    auto [depthSamples,low]=probe(1,0);
    check(depthSamples>10 && low<g.relief(focus.x,focus.z)-2);
    check(probe(0,1).first>2 && probe(0,-1).first>2);
    // Different page boundaries and evaluation orders must agree on
    // material as well as the projection, including both recipe blends.
    for(int x:{-1501,-570,-968})for(int z:{-1130,0,1505}) {
        std::vector<Rock> field(32*192*16),part(8*192*16);
        std::vector<float> heights(32*16);
        g.fill(x,-32,z,32,192,16,field,heights);
        for(int off=24;off>=0;off-=8) {
            fresh.fill(x+off,-32,z,8,192,16,part);
            for(int i=0;i<8;++i)for(int k=0;k<16;++k) {
                auto c=g.column(x+off+i,z+k);
                check(heights[off+i+32*k]==float(c.elevation));
                for(int j=0;j<192;++j) {
                    Rock r=part[i+8*(j+192*k)];
                    check(r==field[off+i+32*(j+192*k)] && r==g.sample(c,j-32));
                }
            }
        }
    }
}
// Flood an independently generated walkable floor. Do not consult the
// curve that authors the gallery or the projected upper gap for the path.
void hall(Geology &g) {
    for(unsigned i=0;i<Geology::westViews;++i) {
        auto p=g.westView(i).eye;
        check(g.sample(int(std::floor(p.x)),int(p.y),int(std::floor(p.z)))==Rock::air);
    }
    auto start=g.westView(6).eye+Vec{12,0,0};
    auto end=g.westView(8).aim;
    constexpr int width=85,length=236;
    int x=int(std::floor(start.x))-width/2,z=int(std::floor(start.z));
    std::vector<int> floor(width*length,-1);
    for(int k=0;k<length;++k)for(int i=0;i<width;++i) {
        auto c=g.column(x+i,z+k);
        for(int y=80;y<=91;++y)if(Geology::solid(g.sample(c,y-1)) &&
                g.sample(c,y)==Rock::air && g.sample(c,y+1)==Rock::air && g.sample(c,y+2)==Rock::air) {
            floor[i+width*k]=y;
            break;
        }
    }
    std::queue<int> q;
    std::vector<bool> visited(width*length);
    auto visit=[&](int n){visited[n]=true;q.push(n);};
    check(floor[width/2]>0);
    visit(width/2);
    while(!q.empty()) {
        int n=q.front();q.pop();
        for(int d:{-1,1,-width,width}) {
            int m=n+d;
            if(m<0 || m>=width*length || std::abs(n%width-m%width)>1)continue;
            if(!visited[m] && std::abs(floor[m]-floor[n])<=1)visit(m);
        }
    }
    int target=int(std::floor(end.x))-x;
    check(target>=0 && target<width && visited[(length-1)*width+target]);
    int covered=0,skylit=0;
    for(int row=97;row<=120;++row)for(int i=0;i<width;++i)if(visited[row*width+i]) {
        auto c=g.column(x+i,z+row);
        bool roof=false;
        for(int y=93;y<c.top;++y)roof|=Geology::solid(g.sample(c,y));
        if(roof)++covered;
        else ++skylit;
    }
    check(covered>400 && skylit>80);
    auto p=g.westView(7).eye;
    int a=int(std::floor(p.x)),b=int(std::floor(p.z)),base=94;
    while(base>0 && g.sample(a,base,b)==Rock::air)--base;
    auto r=g.sample(a,base,b);
    check(r==Rock::limestone && g.dig(a,base,b));
    auto parcel=Geology::inventory(r,1);
    check(g.inventory().mass==parcel.mass && g.inventory().energy==parcel.energy);
    auto restart=Geology::restore(g.checkpoint());
    check(restart.sample(a,base,b)==Rock::air && restart.replace(a,base,b));
    check(restart.sample(a,base,b)==r && !restart.count() && !restart.inventory().mass);
}
}
int main() {
    Geology legacy;
    check(legacy.regionSeed()==0 && Geology::restore(legacy.checkpoint()).checkpoint()==legacy.checkpoint());
    reject([&]{legacy.westView(0);});
    reject([]{Geology(4000,384,12,4);});
    reject([]{Geology(8000,384,3701,4);});
    for(unsigned seed:{3701u,7793u,9187u}) {
        auto g=world(seed);
        plan(g);
        generate(g);
        hall(g);
        records::Writer a;
        a.data=g.checkpoint();
        a.data[4]=5; // First unknown recipe after the Riverlands reader.
        a.data.resize(a.data.size()-4);
        records::seal(a);
        reject([&]{Geology::restore(a.data);});
        Geology natural(4000,384,3701,seed,true);
        check(Geology::restore(natural.checkpoint()).organic());
        hall(natural);
        Geology riverlands(4000,384,3701,seed,true,Geology::Layout::riverlands);
        check(Geology::restore(riverlands.checkpoint()).riverlands());
        hall(riverlands);
        auto camera=natural.westView(7).eye;
        unsigned extra=0;
        for(int z=int(camera.z)+30;z<int(camera.z)+70;++z)
            for(int x=int(camera.x)+17;x<int(camera.x)+64;++x)
                if(natural.sample(x,94,z)==Rock::air && Geology::solid(g.sample(x,94,z))
                   && natural.surface(x,z)>110)++extra;
        check(extra>120);
    }
    for(unsigned seed=1;seed<=64;++seed)for(bool organic:{false,true}) {
        Geology g(4000,384,3701,seed,organic);
        for(unsigned i=0;i<Geology::westViews;++i) {
            auto p=g.westView(i).eye;
            check(g.sample(int(std::floor(p.x)),int(p.y),int(std::floor(p.z)))==Rock::air);
        }
    }
}
