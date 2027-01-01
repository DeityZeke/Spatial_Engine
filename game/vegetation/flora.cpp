#include "flora.hpp"
#include "facet.hpp"
#include "geology_noise.hpp"
#include "../../examples/sculpt.hpp"
#include <numbers>

namespace clearing::flora {
namespace {
using spatial::Vec;
constexpr double turn=2*std::numbers::pi;
constexpr double spiral=2.39996323; // golden angle between shoots
constexpr Vec up{0,1,0},root{16,0,16};
Vec radial(double angle) {return {std::cos(angle),0,std::sin(angle)};}
Vec unit(Vec v) {return v*(1./::sculpt::norm(v));}

// Model coordinates count 1/64 m cells. Roots start two cells below the
// fitted bed. Each cell keeps the deepest local cut and its pigment.
struct Plant {
    Model &cells;
    unsigned seed;
    std::vector<float> depth=std::vector<float>(cells.size(),1.f);
    double random(){return (spatial::geology_detail::mix(seed+=0x9e3779b9u)>>8)/16777216.;}

    template<class Distance>
    void carve(Vec a,Vec b,double radius,Pigment colour,Distance distance) {
        int lo[3],hi[3];
        for(int i=0;i<3;i++) {
            lo[i]=std::max(0,int(std::floor(std::min(a[i],b[i])-radius-1)));
            hi[i]=std::min(i==1?height:width,int(std::ceil(std::max(a[i],b[i])+radius+1)));
        }
        for(int y=lo[1];y<hi[1];y++)for(int z=lo[2];z<hi[2];z++)for(int x=lo[0];x<hi[0];x++) {
            int i=x+width*(z+width*y);
            Vec p{x+.5,y+.5,z+.5};
            double d=distance(p);
            if(d>.87 || d>=depth[i])continue;
            auto slope=[&](Vec axis){return distance(p+axis)-distance(p-axis);};
            Vec g{slope({.1,0,0}),slope({0,.1,0}),slope({0,0,.1})};
            Vec n=dot(g,g)>1e-10?unit(g):up;
            Cell cut=Cell(facet(n,-d,double(colour)/7.));
            if(cut) {cells[i]=cut;depth[i]=float(d);}
        }
    }
    void stem(Vec a,Vec b,double r,double s,Pigment colour) {
        ::sculpt::Limb limb{a,b,r,s};
        carve(a,b,std::max(r,s),colour,[&](Vec p){return limb.distance(p);});
    }

    // Fold along the midrib, then bow the blade along its length. Broad
    // leaves swell near the middle while grass tapers all the way from
    // the sheath. The two faces meet in a point at the tip.
    void blade(Vec a,Vec b,double spread,double bow,Pigment colour,bool grass=false) {
        double len=::sculpt::norm(b-a);
        Vec along=(b-a)*(1./len),across=unit(cross(up,along)),normal=cross(along,across);
        carve(a,b,spread+std::abs(bow)+.5,colour,[&](Vec p) {
            Vec q=p-a;
            double u=dot(q,along),t=std::clamp(u/len,0.,1.);
            double arch=4*t*(1.-t);
            double r=spread*(grass?(1.-t)*(1.+.78*t):arch);
            double v=std::abs(dot(q,across));
            double h=dot(q,normal)-bow*arch-.21*v;
            return std::max({v-r,std::abs(h)-.29,-u,u-len});
        });
    }

    void tuft(int shoots,double rise,double spread,double reach,bool weeping=false) {
        double start=turn*random();
        for(int i=0;i<shoots;i++) {
            double a=start+i*spiral;
            Vec foot=root+radial(a)*(reach*std::sqrt(random()));
            for(int j=0;j<5;++j) {
                double dir=a+turn*(j+.5*random())/5;
                double h=rise*(.37+.61*random());
                Vec end=foot+radial(dir)*(3.+11.*random());
                if(::sculpt::norm(end-root)>14.7)end=root+unit(end-root)*14.7;
                auto pigment=j==0?shade:j==1?tip:leaf;
                if(weeping && j<3) {
                    // Outer leaves of a tussock fold down over the new growth.
                    Vec knee=foot+(end-foot)*.42+up*(h*.83);
                    blade(foot,knee,spread,1.,j?leaf:shade,true);
                    blade(knee,end+up*(.37*h),spread*.83,2.1,j?tip:straw,true);
                } else blade(foot,end+up*h,spread,1.1+random()*1.7,pigment,true);
            }
        }
    }

    void prairie(Kind kind) {
        const bool tall=kind==tallgrass;
        tuft(tall?10:12,tall?39:kind==tussock?25:15,kind==tussock?1.05:.79,kind==tussock?5.:10.,kind==tussock);
        // Leaning stems and paired grains stand clear of the shorter blades.
        double start=turn*random();
        for(int i=0;i<(tall?6:kind==shortgrass?1:3);++i) {
            Vec out=radial(start+i*spiral);
            Vec foot=root+out*(8*random());
            double h=(tall?56:kind==tussock?32:18)*(.78+.22*random());
            Vec head=foot+up*h+out*(1.6+random()*3.);
            stem(foot,head,.48,.27,straw);
            for(int j=0;j<7;++j) {
                Vec q=head-up*(j*(tall?1.17:.63));
                Vec dir=radial(start+spiral*j);
                stem(q,q+dir*(.25+j*.21)+up*(tall?2.9:1.36),.43,.19,j%3?straw:pale);
            }
        }
    }

    void marsh(Kind kind) {
        tuft(6,kind==sedge?29.:40.,1.18,6.);
        double a=turn*random();
        for(int i=0;i<(kind==cattail?2:4);i++) {
            Vec out=radial(a+i*spiral);
            Vec foot=root+out*(3.+random()*5.);
            Vec axis=up+out*(.022+.087*random());
            double h=(kind==sedge?34.:54.)*(1.-i*.081);
            stem(foot,foot+axis*h,.79,.42,leaf);
            for(int j=0;j<4;j++) {
                Vec q=foot+axis*(h*(.19+j*.13));
                Vec end=q+radial(a+spiral*(j+i))*7.+up*(8.+9.*random());
                blade(q,end,1.29,2.,j%3?leaf:tip,true);
            }
            Vec head=foot+axis*h;
            if(kind==cattail) {
                stem(head-axis*9.,head,1.48,1.27,wood);
                stem(head+axis,head+axis*4.,.59,.34,straw);
            } else {
                // Branching plume. Sedge carries shorter, golden spikelets.
                for(int j=0;j<16;j++) {
                    Vec from=head-axis*(j*.43);
                    Vec to=from+radial(a+spiral*j)*((j+1)*(kind==sedge?.127:.22))+axis*(2.+2.*random());
                    stem(from,to,.3,.6,j%4?straw:pale);
                }
            }
        }
    }

    void fronds() {
        double a=turn*random();
        for(int i=0;i<6;++i) {
            Vec out=radial(a+i*spiral),side=cross(up,out);
            double h=18.+random()*12.;
            auto point=[&](double t){return root+out*(13.35*t*t)+up*(h*t*(2.4-1.56*t));};
            for(int j=0;j<10;j++) {
                double t=.1*j;
                stem(point(t),point(t+.1),.56-.25*t,.52-.25*t,leaf);
            }
            for(int j=0;j<12;j++) {
                double t=.23+.06*j;
                Vec q=point(t);
                Vec reach=(out*.48+side*(j%2?.86:-.86))*(6.8-4.1*t);
                blade(q,q+reach+up*(2.3-t),.92-.34*t,.31,j%3?leaf:tip);
            }
            blade(point(.92),point(1.)+out+up,1.03,.38,tip);
        }
    }

    void rosettes(int shoots,int blades,double rise) {
        double a=random()*turn;
        for(int i=0;i<shoots;++i) {
            Vec foot=root+radial(a+spiral*i)*(10.*std::sqrt(random()));
            Vec top=foot+up*(rise*(.38+.62*random()))+radial(i*spiral)*1.4;
            stem(foot,top,.49,.35,shade);
            for(int j=0;j<blades;j++)
                blade(top,top+radial(turn*j/blades+i*spiral)*4.1+up,blades==3?1.92:1.,-.46,i%3?leaf:tip);
        }
    }

    void flowers(Kind kind) {
        if(kind==lupine)rosettes(8,6,16.);
        else tuft(5,14.,1.05,8.);
        double a=turn*random();
        for(int i=0;i<3;i++) {
            Vec out=radial(a+i*turn/3.);
            Vec foot=root+out*6.;
            Vec blossom=foot+out*2.5+up*((kind==daisy?32.:40.)-i*4.+random()*5.);
            stem(foot,blossom,.65,.48,leaf);
            for(int j=1;j<=4;j++) {
                Vec p=foot+(blossom-foot)*(.18*j);
                blade(p,p+radial(j*spiral+a)*6.+up*5.,1.42,.46,j%2?leaf:tip);
            }
            if(kind==daisy) {
                for(int j=0;j<9;j++) {
                    Vec direction=radial(a+j*turn/9.);
                    Vec end=blossom+direction*5.8+up*(.71+2.7*dot(out,direction));
                    blade(blossom,end,1.14,-.74,petal);
                }
                stem(blossom,blossom+up*.84,1.78,1.4,pollen);
            } else {
                stem(blossom,blossom+up*16.,.49,.26,tip);
                for(int j=0;j<24;j++) {
                    double u=j/24.;
                    Vec from=blossom+up*(16.*u);
                    Vec to=from+radial(a+j*spiral)*(3.4-2.5*u)+up*1.8;
                    stem(from,to,.69,1.23-u*.62,j>20?pale:petal);
                }
            }
        }
    }

    void bush() {
        double a=turn*random();
        for(int i=0;i<6;i++) {
            Vec out=radial(a+i*spiral),side=cross(up,out);
            Vec fork=root+out*4.+up*(7.+random()*6.);
            stem(root,fork,1.17,.76,wood);
            for(int j=-1;j<=1;j++) {
                Vec b=fork+out*4.5+side*(j*4.)+up*(8.+random()*11.);
                stem(fork,b,.79,.31,wood);
                for(int k=0;k<7;k++) {
                    Vec q=fork+(b-fork)*(.11+.14*k);
                    Vec dir=radial(a+i+j+k*spiral);
                    blade(q,q+dir*4.7+up*(1.+random()*2.),1.37,.52,(k+j)%3?leaf:tip);
                }
                if(!j)stem(b-up,b+out,.83,1.,pollen);
            }
        }
    }

    void fallen() {
        double a=random()*turn;
        Vec out=radial(a),fork=root+up*3.1;
        stem(fork-out*14.,fork,1.13,.91,wood);
        stem(fork,fork+radial(a+.23)*13.+up,.92,.5,wood);
        stem(fork,fork+radial(a-.86)*8.+up*2.,.72,.39,wood);
        for(int i=0;i<17;i++) {
            Vec middle=root+up*2.43+radial(i*spiral+a)*(9.8*std::sqrt(random()));
            double azimuth=turn*random();
            Vec half=radial(azimuth)*(2.7+random()*1.27);
            blade(middle-half,middle+half+up*.6,1.76,.71,i%5==0?leaf:i%2?straw:wood);
        }
    }

    void pads(bool bloom) {
        double a=random()*turn;
        Vec centre=root+up*2.48;
        // Notched, slightly cupped pads with a raised outer rim.
        for(int i=0;i<3;i++) {
            Vec out=radial(a+i*turn/3.);
            Vec mid=centre+out*8.;
            double r=7.36-i*.87;
            carve(mid,mid,r,i?leaf:tip,[&](Vec p) {
                Vec q=p-mid;
                double s=std::sqrt(q.x*q.x+q.z*q.z);
                double notch=-.28*dot(q,out)-std::abs(dot(q,cross(up,out)));
                return std::max({s-r,notch,std::abs(q.y-.67*s*s/(r*r))-.34});
            });
        }
        if(!bloom)return;
        for(int i=0;i<15;i++) {
            Vec end=centre+radial(a+i*spiral)*(6.-.32*i)+up*(1.8+.28*i);
            blade(centre,end,1.36,-.62,i<8?pale:petal);
        }
        stem(centre,centre+up*3.3,1.1,1.55,pollen);
    }
};
} // namespace

Model sculpt(Kind kind,unsigned variant) {
    Model model{};
    Plant plant{model,193u*kind+7993u*variant+71u};
    switch(kind) {
    case shortgrass:case tallgrass:case tussock:plant.prairie(kind);break;
    case sedge:case reed:case cattail:plant.marsh(kind);break;
    case fern:plant.fronds();break;
    case clover:plant.rosettes(14,3,11.);break;
    case daisy:case lupine:plant.flowers(kind);break;
    case scrub:plant.bush();break;
    case litter:plant.fallen();break;
    case lily:plant.pads(variant%2);break;
    default:throw std::invalid_argument("Unknown plant kind");
    }
    // A plane tangent to a curved tip can leave a tiny, floating sliver
    // in a diagonal neighbour. Drop isolated cells above the substrate.
    for(int i=3*width*width;i<int(model.size());i++)if(model[i]) {
        int x=i%width,z=i/width%width;
        if(model[i-width*width] || (i+width*width<int(model.size()) && model[i+width*width]) ||
           (x>0 && model[i-1]) || (x+1<width && model[i+1]) ||
           (z>0 && model[i-width]) || (z+1<width && model[i+width]))continue;
        model[i]=0;
    }
    return model;
}
} // namespace clearing::flora
