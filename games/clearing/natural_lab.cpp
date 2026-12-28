#include "natural_lab.hpp"
#include <numbers>

namespace clearing {
NaturalLab::View NaturalLab::view(unsigned i) const {
    if(auto *log=beam()) {
        auto p=log->motion().centre(DriftLog::id);
        View poses[]{
            {p,-.23,-.50,3.85,"Follow"},
            {{29,2.,12},-.12,-.32,6.45,"Reach"},
            {p,0,-1.38,3.62,"Plan"},
            {{27.5,2.,12},-.43,-.48,3.95,"Screen"},
            {{21,1.9,12},0,-.32,22.6,"Basin"}
        };
        return poses[i%std::size(poses)];
    }
    if(tail()) {
        constexpr View poses[]{
            {{35.1,1.9,12},-.23,-.50,11.9,"Junction"},
            {{21,1.85,12},0,-.29,22.6,"Reach"},
            {{6.4,1.96,12},-.43,-.51,7.7,"Inlet"},
            {{36,2.15,12},-.16,-.27,7.25,"Gate"},
            {{38.2,1.88,12},-.32,-.89,7.9,"Basin"}
        };
        return poses[i%std::size(poses)];
    }
    if(auto *t=tank()) {
        // Overview and profile keep a fixed datum. The detail cameras
        // follow the deck and meniscus even after a complete drain.
        const auto &w=t->rig;
        const View poses[]{
            {{0,1.31,0},-.28,-.31,7.25,"Tank"},
            {{0,1.50,0},0,0,6.9,"Profile"},
            {{0,w.bottom()+.46,0},.48,-.51,4.1,"Deck"},
            {{-2.35,std::clamp(w.level(),.65,2.35),-2.06},-.145,0,2.75,"Gauge"},
            {{0,1.46,0},0,-1.42,6.2,"Plan"}
        };
        return poses[i%std::size(poses)];
    }
    if(reach()) {
        constexpr View poses[]{
            {{18,1.75,12},-.11,-.54,20.4,"Flume"},
            {{18,1.75,12},0,-.20,18.9,"Profile"},
            {{6.4,1.96,12},-.43,-.51,7.7,"Inlet"},
            {{27,2.19,12},.46,-.46,6.4,"Gate"},
            {{31.4,1.86,12},-.56,-.65,7.7,"Tail"}
        };
        return poses[i%std::size(poses)];
    }
    // The camera looks towards +Z at yaw zero. The main cut runs west
    // to east. The falls view looks back up the lip from the lower lake.
    constexpr View poses[]{
        {{18,4.8,11.8},-.41,-.90,25.3,"Valley"},
        {{18,4.8,12},0,-1.42,27.7,"Map"},
        {{23.2,3.7,11.5},-1.09,-.50,8.8,"Falls"},
        {{15.9,6.9,9.4},-.43,-1.07,9.3,"Dam"},
        {{12.4,6.1,15.6},-2.89,-.91,15.8,"Bypass"}
    };
    return poses[i%std::size(poses)];
}

NaturalLab NaturalLab::restore(records::View bytes) {
    auto tag=records::Reader{bytes}.get();
    if(tag==0x31474f4c) return NaturalLab(DriftLog::restore(bytes));
    if(tag==0x314c4154) return NaturalLab(Tailwater::restore(bytes));
    if(tag==0x31544c46) return NaturalLab(FloatTank::restore(bytes));
    if(tag==0x31484352) return NaturalLab(Reach::restore(bytes));
    return NaturalLab(Valley::restore(bytes));
}
void NaturalLab::reset() {
    if(beam()) {*this=NaturalLab(DriftLog{});return;}
    *this=tail()?NaturalLab(Tailwater{}):tank()?NaturalLab(FloatTank{}):reach()?NaturalLab(Reach{}):NaturalLab{};
}
void NaturalLab::advance() {
    if(auto *t=std::get_if<FloatTank>(&experiment)) return t->advance();
    if(beam() || reach() || tail()) {
        static_assert(Tailwater::length==Reach::length && Tailwater::width==Reach::width);
        if(beam()) {
            if(beam()->finished()) return;
            std::get<DriftLog>(experiment).advance();
        } else if(tail()) std::get<Tailwater>(experiment).advance();
        else std::get<Reach>(experiment).advance();
        const auto &channel=beam()?beam()->water().channel():tail()?tail()->water.channel():reach()->water;
        // Animate glints with the integrated local velocity. A changing
        // current must not retroactively change the travelled distance.
        for(unsigned i=0;i<drift.size();++i) {
            double x=drift[i]+channel.velocity(i)*OpenChannel::dt;
            drift[i]=x-std::floor(x);
        }
    } else std::get<Valley>(experiment).advance();
}
unsigned NaturalLab::terrainKey() const {
    if(beam()) return 21;
    if(auto *t=tail()) return 19u+t->closed();
    if(tank()) return 18;
    if(auto *r=reach()) return 16u+r->closed();
    const auto &valley=body();
    return valley.dammed()+2*valley.diverted()+4*valley.excavated()+8*valley.raised();
}
const char *NaturalLab::key(int k) {
    if(k=='9') {
        *this=beam()?NaturalLab{}:NaturalLab(DriftLog{});
        return beam()?"Timber in the current":"Valley   /   D raises the dam";
    }
    if(k=='8') {
        *this=tail()?NaturalLab{}:NaturalLab(Tailwater{});
        return tail()?"Warm basin feeds the reach":"Valley   /   D raises the dam";
    }
    if(k=='7') {
        *this=tank()?NaturalLab{}:NaturalLab(FloatTank{});
        return tank()?"Float tank   /   D dips the timber":"Valley   /   D raises the dam";
    }
    if(k=='6') {
        *this=reach()?NaturalLab{}:NaturalLab(Reach{});
        return reach()?"Channel   /   D closes the gate":"Valley   /   D raises the dam";
    }
    if(k=='F') {
        flow=!flow;
        if(beam()) return flow?"Current and contact forces":"Forces hidden";
        if(tank()) return flow?"Lift in mint   /   Weight in gold":"Forces hidden";
        return flow?(reach() || tail()?"Last flow   /   Gold downstream   Coral upstream":"Flow arrows and water ledger"):"Water surface";
    }
    try {
        if(beam() && (k=='R' || k=='K')) drift.fill(0);
        auto message=std::visit([&](auto &scene){return scene.key(k);},experiment);
        return message && *message?message:nullptr;
    } catch(const std::invalid_argument &) {
        return "Edit outside supported range";
    }
}

namespace {
constexpr int width=Valley::width,depth=Valley::depth;
constexpr double tau=2*std::numbers::pi;
Vec centre(unsigned tile,double y) {return {tile%width+.5,y,tile/width+.5};}
Vec polar(double a,double r) {return {std::cos(a)*r,0,std::sin(a)*r};}

// Fixed cell seeds keep decorative banks and tree silhouettes in place
// across a terrain edit. No sample here is used for simulation.
double noise(int x,int z,int lane) {
    unsigned n=unsigned(x)*0x81615247u+unsigned(z)*0x351a76edu+unsigned(lane)*0x65c91babu;
    n=(n^(n>>16))*0x7feb352du;
    n=(n^(n>>15))*0x846ca68bu;
    return (n^(n>>16))*(1./4294967296.);
}
struct Surface {
    Scene s;
    bool grid;
    explicit Surface(Style style=Style::mesh):grid(style==Style::grid) {}
    Vec point(Vec p) const {
        // Binary-aligned relief for the grid client. A faceted shell in
        // both games, the numerical terrain is still the sampled bed.
        if(grid) p={std::round(p.x*128)/128,std::round(p.y*128)/128,std::round(p.z*128)/128};
        return NaturalLab::project(p);
    }
    void triangle(Vec p,Vec q,Vec r,unsigned colour) {
        p=point(p);q=point(q);r=point(r);
        auto n=cross(q-p,r-p);
        if(dot(n,n)>1e-17)
            s.items.push_back({scenery,Triangle{p,q,r},colour});
    }
    void quad(Vec a,Vec b,Vec c,Vec d,unsigned colour) {
        triangle(a,b,c,colour);
        triangle(a,c,d,colour);
    }
    void log(Vec a,Vec d,Vec u,Vec v,unsigned tone,unsigned end=0x03c48c4e) {
        for(int i=0;i<8;++i) {
            auto side=[&](int j){return a+u*std::cos(tau*j/8)+v*std::sin(tau*j/8);};
            auto p=side(i),q=side(i+1);
            quad(p,q,q+d,p+d,tone);
            triangle(a+d,p+d,q+d,end);
            triangle(a,p,q,end);
        }
    }
    void pine(Vec p,double h,double seed) {
        // Whorled branches taper in three offset fans around a leaning stem.
        double lean=(seed-.5)*.15;
        auto at=[&](double y){return p+Vec{lean*y*h,y*h,0};};
        int sides=grid?7:9;
        for(int i=0;i<sides;++i) {
            auto edge=[&](int j,double r){return polar(tau*j/sides+seed,h*r);};
            quad(at(-.18)+edge(i,.041),at(-.18)+edge(i+1,.041),
                 at(.53)+edge(i+1,.015),at(.53)+edge(i,.015),0x03633b29);
            for(int tier=0;tier<3;++tier) {
                auto needle=[&](int j){
                    double u=std::sin((j%sides)*3.87+seed*9+tier);
                    return at(.19+tier*.206+.046*u)+edge(j,.243-.047*tier+.022*u);
                };
                auto a=needle(i),b=needle(i+1);
                unsigned green[]{0x02245440,0x022d704c,0x02458651};
                unsigned gold[]{0x0284441e,0x02b76d20,0x02db9c38};
                triangle(a,b,at(.605+.20*tier),(seed>.85?gold:green)[tier]);
            }
        }
    }
    void rock(Vec p,double r,double seed) {
        // A broad broken toe and a tilted, narrower crown.
        auto pointAt=[&](int i,bool top){
            double t=tau*i/6;
            auto u=polar(t+seed*5+(top?.24:0.),r*(top?.69:1.));
            return p+Vec{u.x,r*(top?.63+.15*std::sin(t):-.35),u.z*(.6+seed*.5)};
        };
        for(int i=0;i<6;++i) {
            auto a=pointAt(i,true),b=pointAt(i+1,true);
            quad(pointAt(i,false),pointAt(i+1,false),b,a,seed<.6?0x08646664:0x0876756a);
            triangle(a,b,p+Vec{0,r*.82,0},seed<.6?0x08979786:0x08aaa091);
        }
    }
};

// The centre of each terrace stays at its accepted elevation. Inset
// shoulders give the exposed banks an irregular sloped profile. Distant
// rings are an unplayable backdrop beyond the closed simulation boundary.
constexpr int skirt=4;
double ground(const NaturalWater &w,int x,int z) {
    int i=std::clamp(x,0,width-1),j=std::clamp(z,0,depth-1);
    double h=w.floor(j*width+i);
    double edge=std::max(std::abs(i-x),std::abs(j-z));
    if(edge==0) return h;
    double ridge=std::max(0.,edge-2);
    return h+edge*(.06+.20*std::sin(.44*x+.22*z)+.15*std::cos(.3*x-.55*z))+
        ridge*(2.35+1.25*std::sin(.78*x+.2*z)+1.5*noise(x,z,9));
}
double location(int i,int n) {
    return i<0?i*5.-(i==-skirt?20.:0.):i>=n?n+(i-n)*5.+(i==n+skirt-1?20.:0.):i+.5;
}
bool channel(const NaturalWater &w,int x,int z) {
    double bed=ground(w,x,z);
    auto raised=[&](int i,int k) {return ground(w,i,k)>bed+.46;};
    return (raised(x+1,z) && raised(x-1,z)) || (raised(x,z-1) && raised(x,z+1));
}
Vec patch(const NaturalWater &w,int x,int z) {
    // Alternating samples straddle the centre of every square, with
    // shared vertices between each flat top, bank and diagonal saddle.
    int i=(x+2*skirt)/2-skirt,j=(z+2*skirt)/2-skirt;
    double y=ground(w,i,j);
    bool trough=channel(w,i,j);
    auto offset=[&](int u,int lane){
        int sign=(u%2)==0?-1:1;
        // Keep the lip exactly under free jets. A steep face recedes
        // towards its toe, away from the outgoing stream.
        double neighbour=lane==11?ground(w,i+sign,j):ground(w,i,j+sign);
        if(i>=0 && i<width && j>=0 && j<depth && y-neighbour>.75) return sign*.496;
        return sign*((trough?.31:.08)+.112*noise(x,z,lane));
    };
    return {location(i,width)+offset(x,11),y,location(j,depth)+offset(z,12)};
}
unsigned grass(int x,int z) {
    constexpr unsigned shades[]{0x01446b3b,0x01567e42,0x01688642,0x01769246};
    double cluster=std::sin(.32*x+.87*z)+std::cos(x*.45-z*.21);
    return shades[std::clamp(int(1.7+cluster*.72+.45*noise(x,z,6)),0,3)];
}
#include "reach_scene.inl"
#include "tank_scene.inl"
}

Scene NaturalLab::terrain(Style style) const {
    if(auto *b=beam()) return flume(b->water().channel(),false,style,true,true);
    if(auto *t=tank()) return tankWalls(*t,style);
    if(auto *t=tail()) return flume(t->water.channel(),t->closed(),style,true);
    if(auto *r=reach()) return flume(r->water,r->closed(),style,false);
    Surface b(style);
    const auto &valley=body();
    const auto &w=valley.water;
    b.s.items.reserve(13500);
    for(int z=-2*skirt;z<2*(depth+skirt)-1;++z) for(int x=-2*skirt;x<2*(width+skirt)-1;++x) {
        auto a=patch(w,x,z),p=patch(w,x+1,z),q=patch(w,x+1,z+1),r=patch(w,x,z+1);
        double lo=std::min({a.y,p.y,q.y,r.y}),hi=std::max({a.y,p.y,q.y,r.y});
        bool edge=x<0 || z<0 || x>=2*width || z>=2*depth;
        bool stone=hi-lo>(edge?2.:.87);
        bool bed=!edge && (channel(w,x/2,z/2) || (x>=46 && hi<1.1));
        bool wall=valley.dammed() && x/2==int(Valley::dam%width) && z/2==int(Valley::dam/width);
        auto hue=wall?0x036f4329u:stone?(noise(x,z,5)<.5?0x0869655cu:0x087b7a6eu):
                 bed?0x089c8668u:grass(x/2,z/2);
        if(std::abs(a.y-q.y)<std::abs(p.y-r.y)) b.quad(a,p,q,r,hue);
        else b.quad(p,q,r,a,hue);
    }
    if(valley.dammed()) {
        auto c=centre(Valley::dam,w.floor(Valley::dam));
        // Horizontal timber courses and iron-banded uprights identify
        // the lifted bed at the dam. These details carry no extra water.
        for(int j=0;j<11;++j)
            b.log(c+Vec{.28,-.07-.22*j,-.73},{0,0,1.46},{.14,0,0},{0,.12,0},j%2?0x03985b30:0x03834f28);
        for(double side:{-.5,.5}) {
            b.log(c+Vec{.44,-2.51,side},{0,2.62,0},{.085,0,0},{0,0,.085},0x03543527);
            for(double y:{-.11,-.91}) b.log(c+Vec{.44,y,side},{0,.06,0},{.09,0,0},{0,0,.09},0x083d3f45);
        }
    }
    return std::move(b.s);
}

Scene NaturalLab::woodland(Style style) const {
    if(tank()) return tankBanks(style);
    if(reach() || tail() || beam()) return flumeBanks(style,tail() || beam());
    Surface b(style);
    const auto &w=body().water;
    b.s.items.reserve(7500);
    for(int z=-skirt;z<depth+skirt;++z) for(int x=-skirt;x<width+skirt;++x) {
        double y=ground(w,x,z),u=noise(x,z,4),v=noise(x,z,5);
        bool remote=x<0 || z<0 || x>=width || z>=depth;
        Vec p{location(x,width),y,location(z,depth)};
        if(remote) {
            if(u<.18) b.pine(p,2.+2.1*v,v);
            continue;
        }
        bool high=(x<23?y>5.28:y>1.35) && !channel(w,x,z) &&
                  unsigned(z*width+x)!=Valley::dam && unsigned(z*width+x)!=Valley::cut;
        bool margin=z<4 || z>=depth-3 || x<2 || x>=width-2;
        if(!high) continue;
        if(u<(margin?.135:.058) && (margin || x<13 || z>=13)) b.pine(p,1.2+1.8*v,v);
        else if(u>.84) b.rock(p,.21+v*.41,v);
        else if(u<.34) {
            // Small tussocks and wildflowers punctuate the meadow.
            for(int k=0;k<4;++k) {
                auto d=polar(k*1.32+u,.085),base=p+d;
                b.triangle(base,base+d*.8,base+d*.6+Vec{0,.14+.23*v,0},0x026f993e);
            }
            if(v>.68) {
                auto head=p+Vec{0,.30,0};
                for(int j=0;j<5;++j)
                    b.triangle(head,head+polar(j*tau/5,.12)+Vec{0,.08,0},
                               head+polar((j+1)*tau/5,.12)+Vec{0,.08,0},v>.84?0xffc951:0xffefd2);
            }
        }
    }
    return std::move(b.s);
}

namespace {
// Average shared corners only across nearly level water. A cliff edge
// ends at its own level and gets a visible jet only while packets exist.
double corner(const NaturalWater &w,unsigned tile,int x,int z) {
    double h=w.level(tile),sum=h,bed=w.floor(tile);
    int n=1;
    for(int j=z-1;j<=z;++j) for(int i=x-1;i<=x;++i) {
        if(i<0 || j<0 || i>=width || j>=depth) continue;
        unsigned t=j*width+i;
        if(t==tile || w.depth(t)<.001 || std::abs(h-w.level(t))>.55) continue;
        sum+=w.level(t);
        bed=std::max(bed,w.floor(t));
        ++n;
    }
    return std::max(sum/n,bed);
}
void ribbon(Surface &b,Vec p,Vec span,Vec across,unsigned color) {
    b.quad(p-across,p+across,p+span+across,p+span-across,color);
}
void tumble(Surface &b,const Flight &packet,double landing,double time,bool detail) {
    // Only thickness, spread and horizontal interpolation are cosmetic.
    // The crest, occupied fall intervals and heights come from the owner.
    auto origin=centre(packet.from,packet.release);
    auto dir=centre(packet.to,packet.release)-origin;
    auto side=cross({0,1,0},dir);
    double age=packet.age*NaturalWater::dt;
    double t=std::sqrt(2.*packet.drop/SpillField::gravity);
    auto path=[&](double s) {
        auto p=origin+dir*(.495+.54*std::min(s/t,1.));
        p.y=std::max(landing,packet.release-.5*SpillField::gravity*s*s);
        return p;
    };
    auto p=path(age),q=path(age+NaturalWater::dt);
    if(packet.age==0) p.y+=.04;
    double half=std::clamp(.64*std::sqrt(packet.m3/NaturalWater::dt),.04,.45);
    auto radius=[&](double s) {
        return side*(half*(1.-.26*std::sin(std::min(1.,s/t)*tau*.5)+.035*std::sin(s*39)));
    };
    auto rim=radius(age),lower=radius(age+NaturalWater::dt);
    b.quad(p-rim,p+rim,q+lower,q-lower,0x053db6d4);
    if(!detail) return;
    // Two broken lines of sunlit spray on the downhill side.
    for(double sign:{-1.,1.}) {
        auto offset=dir*.024;
        b.quad(p+offset+rim*sign,p+offset+rim*(.82*sign),
               q+offset+lower*(.82*sign),q+offset+lower*sign,0xc1f0f4);
    }
    if(std::sin(time*15-age*19)>.17) {
        auto off=dir*.021+rim*std::sin(time*1.6-age*3.)*.43;
        ribbon(b,p+off,q-p,rim*.115,0x90dae2);
    }
    if(q.y<=landing+.01) {
        for(int i=0;i<12;++i) {
            double phi=tau*i/12;
            auto s=q+polar(phi,.27+.085*std::sin(time*8+i*4.));
            s.y=landing+.040;
            auto v=polar(phi+.5,.145);
            b.triangle(s,s+v,s+v*.3+Vec{0,.21+.15*std::sin(time*14+i),0},0xe9f9fe);
            b.triangle(q+Vec{0,.035,0},s,s+polar(phi+1.75,.19),0xa0e4e3);
        }
    }
}
}

Scene NaturalLab::surface(bool hud) const {
    if(auto *b=beam()) return flumeWater(b->water().channel(),false,drift,hud && flow,&b->water(),b);
    if(auto *t=tank()) return tankFloat(*t,hud && flow);
    if(auto *t=tail()) return flumeWater(t->water.channel(),t->closed(),drift,hud && flow,&t->water);
    if(auto *r=reach()) return flumeWater(r->water,r->closed(),drift,hud && flow,nullptr);
    Surface b;
    const auto &w=body().water;
    b.s.items.reserve(1900);
    for(int z=0;z<depth;++z) for(int x=0;x<width;++x) {
        unsigned i=z*width+x;
        double h=w.depth(i);
        if(h<.001) continue;
        auto at=[&](int u,int v) {
            return Vec{double(u),corner(w,i,u,v)+.006,double(v)};
        };
        unsigned blue=h>.85?0x05025387:h>.34?0x0506799d:0x0524abb0;
        Vec corners[]{at(x,z),at(x+1,z),at(x+1,z+1),at(x,z+1)};
        b.quad(corners[0],corners[1],corners[2],corners[3],blue);
        // Close the exposed water down to the bed. Only the packets
        // below this lip should bridge the air gap to the lower pool.
        auto lip=[&](int u,int v,int side) {
            if(u<0 || u>=width || v<0 || v>=depth) return;
            unsigned j=v*width+u;
            if(w.level(j)>=w.level(i) || (w.depth(j)>=.001 && w.level(i)-w.level(j)<=.55)) return;
            double low=std::max(w.floor(i),w.level(j))-.01;
            auto a=corners[side],d=corners[(side+1)%4];
            b.quad(a,d,{d.x,low,d.z},{a.x,low,a.z},0x056fc6ce);
        };
        lip(x,z-1,0);lip(x+1,z,1);lip(x,z+1,2);lip(x-1,z,3);
    }
    double time=w.seconds();
    std::array<double,width*depth> strongest{};
    if(hud && flow) for(auto &q:w.flows())
        strongest[q.from]=std::max(strongest[q.from],q.m3s);
    for(auto q:w.flows()) {
        if(b.s.items.size()>11480) break;
        if(q.m3s<.0001) continue;
        auto p=centre(q.from,w.level(q.from)),u=centre(q.to,w.level(q.to));
        auto dir=centre(q.to,p.y)-p,side=cross({0,1,0},dir);
        bool ledge=w.floor(q.from)-u.y>.75;
        if(hud && flow) {
            if(q.m3s!=strongest[q.from]) continue;
            strongest[q.from]=0;
            auto start=p+Vec{0,.22,0}-dir*.30;
            auto mid=start+dir*.36;
            ribbon(b,start,dir*.36,side*.052,0xffd666);
            b.triangle(mid-side*.16,mid+side*.16,mid+dir*.26,0xffdc73);
        } else if(q.m3s>.012 && w.flows().size()<800) {
            for(int lane=0;lane<2;++lane) {
                double t=std::fmod(time*(.77+std::min(q.m3s,1.))+noise(q.from,lane,17),1.);
                auto start=p+dir*(t*.68-.36)+side*(lane?.15:-.15);
                start.y+=.039;
                if(!ledge) start.y+=(u.y-p.y)*.5*std::max(0.,t-.38);
                ribbon(b,start,dir*.115,side*.019,0xa5e5e5);
            }
        }
    }
    // Coarsen only the spray in an unusually widespread surge. The
    // packet ledger remains available even if a visual budget is full.
    bool detail=w.flights().size()<400;
    for(auto &packet:w.flights()) {
        if(b.s.items.size()>11480) break;
        if(packet.m3>1e-7) tumble(b,packet,w.level(packet.to),time,detail);
    }
    return std::move(b.s);
}
} // namespace clearing
