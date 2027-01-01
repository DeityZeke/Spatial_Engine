#include "litter_view.hpp"
#include "leaves.hpp"
#include <bit>
#include <numbers>

namespace clearing {
namespace {
using spatial::Vec;
constexpr int columns=60,rows=34,tiles=columns*rows;
constexpr unsigned stride=7,perTile=64;
static_assert(LitterView::start==1919177);
constexpr double tau=2*std::numbers::pi;
struct Scatter {
    unsigned state;
    double operator()() {
        unsigned h=state+=0x9e3779b9u;
        h=(h^(h>>16))*0x7feb352du;
        h=(h^(h>>15))*0x846ca68bu;
        return ((h^(h>>16))>>8)/16777216.;
    }
};
unsigned real(double x){return std::bit_cast<unsigned>(float(x));}
unsigned pack(Vec unit) {
    auto channel=[](double v){return unsigned(int(std::round(v*127.)))&255u;};
    return channel(unit.x)|(channel(unit.y)<<8)|(channel(unit.z)<<16);
}
struct Rect {
    int x0,x1,y0,y1;
    template<class F> void each(F visit) const {
        for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++)visit(y*columns+x);
    }
};
Vec unit(Vec p,Vec fallback) {
    double r=std::sqrt(dot(p,p));
    return r>1e-8?p*(1./r):fallback;
}
}

std::span<const std::uint32_t> LitterView::update(std::span<const LeafCloud> clouds,Vec eye,
                                                 Vec forward,double seconds) {
    auto retire=[&]() -> std::span<const Word> {
        if(packet.size()==1)return {};
        packet.assign(1,0u);
        return packet;
    };
    if(clouds.empty()){still.clear();return retire();}
    if(!packet.empty() && eye==previousEye && forward==previousForward && still.size()==clouds.size() &&
       std::equal(clouds.begin(),clouds.end(),still.begin(),[](const LeafCloud &c,const Rest &r){
           return c.resting && r==Rest{c.p,c.normal,c.count,c.species,c.seed};
       }))return {};
    still.clear();
    previousEye=eye;
    previousForward=forward;
    // Cull the representative bundles before generating their leaves.
    Vec up{0,1,0},right=unit(cross(up,forward),{1,0,0}),down=cross(right,forward);
    std::vector<const LeafCloud*> nearby;
    for(auto &c:clouds) {
        if(c.resting)still.push_back({c.p,c.normal,c.count,c.species,c.seed});
        Vec p=c.p-eye;
        double z=dot(p,forward);
        if(!c.count || c.species>=forest::reed || dot(p,p)>42*42 || z< -2 ||
           std::abs(dot(right,p))>z+3 || std::abs(dot(down,p))>.56*z+3)continue;
        nearby.push_back(&c);
    }
    // A mixed projection cannot be reused after the moving clouds disappear.
    if(still.size()!=clouds.size())still.clear();
    if(nearby.empty())return retire();
    std::stable_sort(nearby.begin(),nearby.end(),[&](auto a,auto b) {
        return dot(a->p-eye,a->p-eye)<dot(b->p-eye,b->p-eye);
    });
    std::vector<Word> next(1+tiles);
    std::vector<Rect> boxes;
    std::array<unsigned,tiles> counts{};
    unsigned references=0;
    for(auto cloud:nearby) {
        auto &c=*cloud;
        unsigned species=c.species;
        bool needles=species==forest::pine || species==forest::fir || species==forest::redwood;
        Scatter random{c.seed};
        Vec p=c.p-eye;
        double speed=std::hypot(c.velocity.x,c.velocity.z);
        double into=std::atan2(c.velocity.z,c.velocity.x);
        double density=std::min(1.,std::sqrt(c.count/3000.));
        unsigned leaves=std::min(c.count,4u+unsigned(34*density));
        double radius=.18+.53*density;
        Vec normal=c.resting?unit(c.normal,up):up;
        Vec tangent=unit(cross({0,0,1},normal),{1,0,0});
        Vec side=cross(normal,tangent);
        for(unsigned j=0;j<leaves;++j) {
            double yaw=random()*tau,phase=random()*tau;
            double size=(.75+.52*random())*(needles?.145:species==forest::willow?.126:.099);
            double r=std::sqrt(random())*radius;
            double roll=(random()-.5)*.35,tilt=(random()-.5)*.32;
            Vec pos=p+tangent*(r*std::cos(phase))+side*(r*std::sin(phase));
            // Keep the scatter sequence and palette stable through landing.
            double frequency=random(),height=random();
            if(c.resting) {
                pos=pos+normal*(.018+height*.038+.047*(1.-r/radius));
            } else {
                // The cloud already carries world motion. Relative flutter
                // stays bounded about its centre and uses simulation time.
                double cycle=phase+seconds*(2.5+4.*frequency+std::min(speed,8.)*.41);
                pos.y+=radius*(height-.5)+.105*std::sin(cycle);
                pos.x+=.105*std::cos(cycle);
                pos.z+=.09*std::sin(cycle*.77);
                yaw+=into+.73*std::sin(cycle*.61);
                roll+=cycle*.93;
                tilt+=.96*std::cos(cycle);
            }
            unsigned tint=unsigned(256*random());
            double z=dot(pos,forward),bound=1.18*size;
            double distance=std::sqrt(dot(pos,pos));
            if(z<=bound+.12 || distance>=40.)continue;
            // Conservative bounds on the folded sheet, including near
            // perspective. The two planes are intersected in the shader.
            auto axis=[&](double v,double middle,int limit) {
                double a=974.*(v-bound)/(z+(v<bound?-bound:bound));
                double b=974.*(v+bound)/(z+(v> -bound?-bound:bound));
                return std::pair{std::max(0,int(std::floor((a+middle-.1)/32))),
                                std::min(limit-1,int(std::floor((b+middle+.1)/32)))};
            };
            auto [x0,x1]=axis(dot(right,pos),960.,columns);
            auto [y0,y1]=axis(dot(down,pos),540.,rows);
            if(x1<x0 || y1<y0)continue;
            Rect bounds{x0,x1,y0,y1};
            unsigned refs=0;
            bounds.each([&](int i){refs+=counts[i]<perTile;});
            if(!refs || next.size()+stride+references+refs>end-start)continue;
            bounds.each([&](int i){if(counts[i]<perTile)++counts[i];});
            references+=refs;
            boxes.push_back(bounds);
            Vec d=tangent*std::cos(yaw)+side*std::sin(yaw);
            Vec along=d*std::cos(tilt)+normal*std::sin(tilt);
            Vec span=cross(normal,d)*std::cos(roll)+
                     (normal*std::cos(tilt)-d*std::sin(tilt))*std::sin(roll);
            Word style=species|(Word(c.resting)<<3)|(tint<<8);
            next.insert(next.end(),{real(pos.x),real(pos.y),real(pos.z),pack(along),pack(span),real(size),style});
        }
    }
    if(boxes.empty())return retire();
    // One count and 32 px tile ranges, then records and compact references.
    // Capping an overfull tile affects only presentation.
    next[0]=unsigned(boxes.size());
    unsigned cursor=unsigned(next.size());
    for(int i=0;i<tiles;++i) {
        next[1+i]=(cursor<<8)|counts[i];
        cursor+=counts[i];
        counts[i]=0;
    }
    next.resize(cursor);
    for(unsigned k=0;k<boxes.size();++k)boxes[k].each([&](int i){
        if(counts[i]<perTile)next[(next[1+i]>>8)+counts[i]++]=1+tiles+stride*k;
    });
    if(packet==next)return {};
    packet.swap(next);
    return packet;
}
} // namespace clearing
