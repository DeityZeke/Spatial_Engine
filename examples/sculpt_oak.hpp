#pragma once
#include "sculpt_tree.hpp"

// A second authoring pass over the G2 limb controls. The resulting cells
// own their shape. Sampling the curves is strictly a build-time operation.
namespace clearing::woodcraft {
namespace elder {
using inspection::Slope;
inline double sq(double x) {return x*x;}
inline double smooth(double x) {
    x=std::clamp(x,0.,1.);
    return x*x*(3-2*x);
}
struct Surface {
    double d;
    unsigned color;
};
inline Surface evaluate(Vec p,const Candidates &parts) {
    double first=1,second=1;
    const sculpt::Limb *limb=nullptr;
    for(auto l:parts) {
        double a=l->distance(p);
        if(a<first) {second=first;first=a;limb=l;}
        else second=std::min(a,second);
    }
    if(first>.06)return {1,0};
    double x=p.x,y=p.y,z=p.z;
    double wood=sculpt::join(first,second,blend);
    // Furrows taper and turn at the root collar. The grain bends round
    // the knot rather than crossing the opening in straight rows.
    double u=x-.004-.105*(y-1.026),v=(y-1.026)*.72;
    double eye=std::sqrt(sq(u)+sq(v));
    double front=smooth((z-.09)*10);
    double lip=front*std::exp(-sq((eye-.085)/.025));
    double w=x+.014*std::sin(8*y+5*z)+.045*u*front*std::exp(-sq(eye/.137))*4;
    double ridge=std::sin(41*w+24*z+2*y)*std::sin(15*w-32*z+.7*y);
    double thread=99*w-56*z-6*y+1.6*std::sin(9*y+14*z);
    double flute=.5+.5*std::sin(thread);
    double valley=flute*flute*flute*(.62+.38*std::cos(9*y+17*x));
    double face=wood-.011*ridge+.009*valley-.015*lip;
    // A swept hollow with a rolled entrance and a rounded bottom.
    double hollow=std::sqrt(sq(eye)+sq(std::min(0.,z-.203)))-.065;
    face=-sculpt::join(-face,hollow,.038);
    double cut=y-.11*x+.07*z-2.148;
    if(x<-.68)cut=std::max(cut,.009*std::sin(65*z)+y-1.926);
    if(x>.7)cut=std::max(cut,x+.19*y-1.109);
    // A shallow round-over finishes the bevel at the sawn ends.
    double d=-sculpt::join(-cut,-face,.030);
    d=std::max(d,(cut+face+.011)*.70710678118655);
    unsigned color;
    if(hollow<.012)color=1;
    else if(wood<-.035 || (wood<-.013 && cut>-.014)) {
        // Follow the nearest local axis through the solid. Cutting across
        // it reveals the same growth bands as a pre-existing sawn face.
        Vec ab=limb->b-limb->a;
        Vec radial=p-limb->a-ab*(dot(p-limb->a,ab)/dot(ab,ab));
        double grain=sculpt::norm(radial)+.0018*std::sin(54*z+25*x)+.001*std::cos(73*x-9*y);
        color=std::sin(215*grain+.4*std::sin(80*grain))>.68 ? 6 : 8;
    } else if(y<.28 && ridge+.55*std::sin(12*z-6*x)+.47*std::sin(10*y+15*x)>.62)color=7;
    else if(wood<-.021)color=6;
    else {
        int line=int(std::floor(3*(15*w-4*y+.7*std::sin(6*y)+12*z)+.42*std::sin(thread)));
        unsigned n=(unsigned(line)*0x7feb352dU)^(unsigned(int(7*y+ridge))*0x846ca68bU);
        color=valley>.75?2:unsigned(2+((n^(n>>13))%3)+(ridge>.44));
        if(lip>.7) color=hollow<.022?3:5;
    }
    return {d,color};
}
struct Profiles {
    std::vector<Slope> slopes;
    inspection::Shoulders shoulders;
    unsigned fit(Surface s,const std::array<double,8> &corner) {
        Vec g{};
        double mean=0;
        for(int j=0;j<8;++j) {
            Vec q{(j&1)-.5,(j>>1&1)-.5,(j>>2)-.5};
            g=g+q*corner[j];
            mean+=corner[j]/8;
        }
        double size=sculpt::norm(g)*.5;
        double bound=(std::abs(g.x)+std::abs(g.y)+std::abs(g.z))*.25;
        if(mean>=bound-.001*size)return 0;
        if(mean<=-bound+.001*size)return s.color;
        Vec n=g*(.5/size);
        double h=-mean/size;
        if(slopes.size()>=inspection::fitted>>12)throw std::length_error("Slope budget");
        unsigned i=unsigned(slopes.size());
        slopes.push_back({float(n.x),float(n.y),float(n.z),float(h)});
        // Positive curvature from the difference between the centre and
        // the eight corners. Two side facets roll each convex shoulder.
        // Concave grooves turn across cells, leaving the hollow clear.
        double curvature=8*(mean-s.d)/size;
        if(curvature>.19 && std::abs(h)<.38) {
            Vec t=cross(n,std::abs(n.y)<.9?Vec{0,1,0}:Vec{1,0,0});
            t=t*(1/sculpt::norm(t));
            double k=std::min(.36,curvature);
            slopes.back()[3]=float(h+k/12);
            for(double sign:{-1.,1.}) {
                Vec face=n+t*(sign*.45*k);
                double scale=1/sculpt::norm(face);
                face=face*scale;
                shoulders[i].push_back({float(face.x),float(face.y),float(face.z),
                                        float((h+k/12+.5*.45*.45*k)*scale)});
            }
        }
        return s.color|inspection::fitted|(i<<12);
    }
};
} // namespace elder

inline inspection::Assets oldOak() {
    elder::Profiles shapes;
    std::map<mvx::Key,mvx::Block> blocks;
    for(auto &[k,parts]:candidates()) {
        Vec origin{k[0]/8.,k[1]/8.,k[2]/8.};
        std::array<double,17*17*17> corners;
        corners.fill(2.);
        mvx::Block b{};
        bool used=false;
        for(int i=0;i<4096;++i) {
            int x=i&15,y=i/16&15,z=i/256;
            Vec p=origin+Vec{x+.5,y+.5,z+.5}*pitch;
            auto s=elder::evaluate(p,parts);
            if(s.d>2*pitch)continue;
            if(s.d< -2*pitch)b[i]=s.color;
            else {
                std::array<double,8> q;
                for(int j=0;j<8;++j) {
                    int a=x+(j&1),c=y+(j>>1&1),e=z+(j>>2);
                    auto &d=corners[a+17*(c+17*e)];
                    if(d==2.)d=elder::evaluate(origin+Vec{a*pitch,c*pitch,e*pitch},parts).d;
                    q[j]=d;
                }
                b[i]=shapes.fit(s,q);
            }
            used|=b[i]!=0;
        }
        if(used)blocks.emplace(k,b);
    }
    return inspection::sculpt(blocks,{0,0x472713,0x704025,0x80492b,0x8f5631,
                           0xa46a3e,0xb27642,0x686a2b,0xd9a96d},128,shapes.slopes,shapes.shoulders);
}
} // namespace clearing::woodcraft
