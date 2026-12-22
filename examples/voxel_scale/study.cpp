// Offline visual study in metres. No production engine or graphics API dependency.
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace {
using std::abs;
using std::max;
using std::min;
using std::sqrt;
using Color = std::uint32_t;
struct V {
    double x,y,z;
    V operator+(V p) const {return {x+p.x,y+p.y,z+p.z};}
    V operator-(V p) const {return {x-p.x,y-p.y,z-p.z};}
    V operator*(double s) const {return {x*s,y*s,z*s};}
    V operator*(V p) const {return {x*p.x,y*p.y,z*p.z};}
};
double dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
V unit(V a){return a*(1/sqrt(dot(a,a)));}
V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
double sq(double a){return a*a;}
double radius(double x,double z){return sqrt(x*x+z*z);}
V rgb(Color c){return {double(c>>16),double((c>>8)&255),double(c&255)};}
struct Hit {Color c{}; V point{},normal{}; double distance{};};

// The fixed study volume is 3 x 1.5 x 2 m. Empty 8³ blocks skip straight to
// their exit face. All occupied cells store an opaque colour, zero means air.
class Scene {
    using Block=std::array<Color,512>;
    int scale, nx,ny,nz;
    std::vector<int> directory;
    std::vector<Block> blocks;
    int offset(int x,int y,int z) const {
        return ((z/8)*(ny/8)+y/8)*(nx/8)+x/8;
    }
    static int local(int x,int y,int z){return (z%8)*64+(y%8)*8+x%8;}
public:
    explicit Scene(int n):scale(n), nx(3*n),ny(3*n/2),nz(2*n),
        directory((nx/8)*(ny/8)*(nz/8),-1){}
    template<typename Function>
    void paint(V low,V high,Function sample){
        auto begin=[&](double a){return max(0,int(std::ceil(a*scale-.5)));};
        for(int z=begin(low.z);z<min(nz,begin(high.z));++z)
        for(int y=begin(low.y);y<min(ny,begin(high.y));++y)
        for(int x=begin(low.x);x<min(nx,begin(high.x));++x){
            Color c=sample(V{(x+.5)/scale,(y+.5)/scale,(z+.5)/scale});
            if(!c) continue;
            int& id=directory[offset(x,y,z)];
            if(id<0){id=int(blocks.size()); blocks.emplace_back();}
            blocks[id][local(x,y,z)]=c;
        }
    }
    void box(V a,V b,Color c){paint(a,b,[=](V){return c;});}
    void ellipsoid(V o,V r,Color c){
        paint(o-r,o+r,[=](V p){
            V q=p-o;
            return sq(q.x/r.x)+sq(q.y/r.y)+sq(q.z/r.z)<=1?c:0;
        });
    }
    void rod(V a,V b,double r,Color c){
        V lo{min(a.x,b.x)-r,min(a.y,b.y)-r,min(a.z,b.z)-r};
        V hi{max(a.x,b.x)+r,max(a.y,b.y)+r,max(a.z,b.z)+r};
        V axis=b-a;
        paint(lo,hi,[=](V p){
            V v=p-a;
            V d=v-axis*std::clamp(dot(v,axis)/dot(axis,axis),0.,1.);
            return dot(d,d)<=r*r?c:0;
        });
    }
    Hit trace(V origin,V dir,double limit=10) const {
        double t=0;
        V normal{};
        auto enter=[&](double p,double d,double end,V face){
            if(d==0) return p>=0 && p<end;
            double a=-p/d,b=(end-p)/d;
            if(a>b) std::swap(a,b);
            if(a>t){t=a;normal=face*(d<0?1:-1);}
            limit=min(limit,b);
            return t<limit;
        };
        if(!enter(origin.x,dir.x,3,{1,0,0}) || !enter(origin.y,dir.y,1.5,{0,1,0})
            || !enter(origin.z,dir.z,2,{0,0,1})) return {};
        V start=origin*scale, delta=dir*scale;
        auto next=[](int i,int step,double d,double p){
            if(d==0) return 1e30;
            return ((i/step+(d>0))*step-p)/d;
        };
        // Probe just inside the forward cell, including on tied crossings.
        while(t<limit){
            V q=start+delta*(t+1e-9);
            if(q.x<0||q.y<0||q.z<0||q.x>=nx||q.y>=ny||q.z>=nz) break;
            int x=int(q.x), y=int(q.y), z=int(q.z);
            int id=directory[offset(x,y,z)], step=id<0?8:1;
            if(id>=0){
                Color c=blocks[id][local(x,y,z)];
                if(c) return {c,origin+dir*t,normal,t};
            }
            double a=next(x,step,delta.x,start.x),b=next(y,step,delta.y,start.y),
                   c=next(z,step,delta.z,start.z);
            double boundary=min(a,min(b,c));
            if(boundary<=t) throw std::runtime_error("ray failed to advance");
            t=boundary;
            if(t==a) normal={dir.x>0?-1.:1.,0,0};
            else if(t==b) normal={0,dir.y>0?-1.:1.,0};
            else normal={0,0,dir.z>0?-1.:1.};
        }
        return {};
    }
};

constexpr Color iron=0x344451, brass=0xe99d49, glow=0xffda79;
constexpr double pi=3.141592653589793;

void bucket(Scene& s){
    V o{1.23,.125,1.14};
    s.paint(o-V{.25,0,.25},o+V{.25,.4,.25},[=](V p)->Color{
        V q=p-o;
        double r=radius(q.x,q.z), rim=.172+.112*q.y;
        double a=(std::atan2(q.z,q.x)+pi)*10/pi;
        if(r>rim+.007) return 0;
        if(r>=rim-.024 || q.y<.025){
            if(q.y>.39 && r>=rim-.022) return brass;
            if(abs(q.y-.073)<.021||abs(q.y-.323)<.021) return iron;
            if(r>rim) return 0;
            if(a-int(a)<.049) return 0x61392b;
            constexpr Color oak[]={0xaf5e34,0xcd8042,0xae6138,0xd88b4e,0xbf713b};
            return oak[int(a)%5];
        }
        if(q.y>.272) return 0;
        return r>.177?0x58b7b6:0x267c89;
    });
    for(int i=0;i<20;i++){
        double a=pi*(i+.5)/10;
        for(double h:{.073,.323}) {
            double r=.18+.112*h;
            s.ellipsoid(o+V{r*std::cos(a),h,r*std::sin(a)},{.008,.008,.008},brass);
        }
    }
    // A 9 mm wire and a 32 mm hand grip are deliberate resolution probes.
    for(int i=0;i<64;i++){
        auto arc=[=](int k){double a=pi*k/64;return o+V{.225*std::cos(a),.329+.31*std::sin(a),0};};
        s.rod(arc(i),arc(i+1),.0045,iron);
    }
    for(int side:{-1,1})
        s.ellipsoid(o+V{side*.223,.329,0},{.014,.021,.021},brass);
    s.rod(o+V{-.068,.636,0},o+V{.068,.636,0},.016,0x633328);
}

void lamp(Scene& s){
    V o{1.865,.43,.995};
    s.paint(o-V{.145,0,.145},o+V{.145,.39,.145},[=](V p)->Color{
        V v=p-o;
        double y=v.y,r=radius(v.x,v.z);
        if(y<.049 && r<.117-y*.22) return y<.012?iron:brass;
        if(y<.074 && r<.095) return iron;
        if(y>.266 && y<.284 && r<.122) return brass;
        if(y>.282 && y<.352 && r<.116-(y-.282)*1.17) return 0x245455;
        if(y>.348 && y<.378 && r<.047) return y>.366?brass:iron;
        if(y>.068 && y<=.266 && r<.081+.012*std::sin((y-.07)*16)){
            if(abs(y-.107)<.004||abs(y-.232)<.004) return brass;
            return y<.112||y>.227?0xff9c32:glow;
        }
        return 0;
    });
    for(int i=0;i<8;i++){
        double a=pi*i/4;
        V p=o+V{.095*std::cos(a),0,.095*std::sin(a)};
        s.rod(p+V{0,.035,0},p+V{0,.27,0},.006,iron);
    }
    for(int i=0;i<48;i++){
        auto loop=[=](int j){double a=pi*j/24;return o+V{.044*std::cos(a),.42+.045*std::sin(a),0};};
        s.rod(loop(i),loop(i+1),.005,brass);
    }
}

struct Random {
    unsigned seed;
    double operator()(){seed=1664525u*seed+1013904223u;return (seed>>8)/16777216.;}
};
void garden(Scene& s){
    Random random{4678};
    // Stone path, shaded joints, timber siding and a leaded window.
    s.box({0,0,0},{3,.079,2},0x354332);
    constexpr Color stone[]={0x887f70,0x837a72,0x81776e,0x766e69,0x918679};
    for(int i=0;i<8;++i) for(int j=0;j<8;++j){
        double x=i*.47-(j%2)*.21,z=j*.27;
        s.box({x,.07,z},{x+.463,.125,z+.26},stone[(i+3*j)%5]);
    }
    for(int i=0;i<10;i++){
        double h=.12+i*.15;
        s.box({0,h,.11},{3,h+.146,.215},i%2?0x38605a:0x325a56);
        s.box({0,h,.215},{3,h+.013,.222},0x43716a);
    }
    for(double x:{.33,1.015,2.013,2.66}){
        s.box({x,.1,.12},{x+.13,1.5,.30},0x774632);
        s.box({x,.14,.3},{x+.13,.22,.316},iron);
    }
    s.box({1.11,.51,.22},{2.05,1.42,.265},0x432f29);
    s.box({1.17,.58,.255},{1.98,1.36,.278},0x9accce);
    for(int i=0;i<5;i++){
        double x=1.17+.20*i,y=.58+.194*i;
        s.box({x,.57,.26},{x+.019,1.37,.291},0x472f29);
        s.box({1.15,y,.26},{2,y+.019,.291},0x472f29);
    }
    s.box({1.06,.486,.24},{2.11,.552,.405},0xb37348);
    // Stump with growth rings and bark.
    s.paint({1.6,.12,.73},{2.13,.43,1.26},[](V p)->Color{
        double x=p.x-1.865,z=p.z-.995,a=std::atan2(z,x),r=radius(x,z);
        if(r>.236+.009*std::sin(14*a)+.014*std::sin(9*a)) return 0;
        if(r>.211||p.y<.40) return std::sin(21*a)>.24?0x653825:0x824828;
        return int(r*88)%3?0xe5ab69:0xc48748;
    });
    for(int row=0;row<3;row++) for(int i=0;i<3-row;i++){
        V o{.265+.26*i+.13*row,.252+.218*row,.57};
        double len=.45+.15*random();
        s.paint(o-V{.13,.13,0},o+V{.13,.13,len},[=](V p)->Color{
            V q=p-o;
            double r=radius(q.x,q.y);
            if(r>.127) return 0;
            if(r>.11||q.z<len-.025) return int(std::atan2(q.x,q.y)*10)%2?0x583325:0x734530;
            return int(r*94)%3?0xd69a55:0xb87938;
        });
    }
    for(V pos: {V{.78,.125,1.32},V{1.97,.125,1.34},V{2.28,.125,.9},V{.92,.125,.64},
                V{.19,.125,1.36},V{.31,.125,1.04},
                V{1.57,.125,.56},V{.36,.125,1.29},V{2.46,.125,1.39},V{1.62,.125,1.45}}){
        for(int i=0;i<82;i++){
            V a=pos+V{random()*.30-.15,0,random()*.24-.12};
            V b=a+V{random()*.13-.065,.04+.16*random(),random()*.10-.05};
            s.rod(a,b,.003+random()*.006,i%3==0?0x8da438:i%3==1?0x567735:0x3e6534);
            if(i%13==0) s.ellipsoid(b,{.015,.012,.015},i%2?0xffcb42:0xffedb1);
        }
    }
    for(V a:{V{1.765,.125,1.355},V{1.89,.125,1.435},V{.85,.125,1.44}}){
        double r=a.x>1.8?.05:.077;
        V cap=a+V{0,r*1.58,0};
        s.rod(a,cap,r*.29,0xffdc9d);
        s.ellipsoid(cap,{r,.58*r,r},0xd74926);
        for(int j=0;j<7;++j){
            double k=j*2*pi/7;
            s.ellipsoid(cap+V{.68*r*std::cos(k),.4*r,.68*r*std::sin(k)},{.009,.007,.009},0xffe2ac);
        }
    }
    bucket(s);
    lamp(s);
}

V shade(const Scene& scene,V eye,V dir,Random& random){
    Hit h=scene.trace(eye,dir);
    if(!h.c) return {146,183,185};
    V p=h.point+h.normal*.000001, n=h.normal;
    V light=unit({-.58,1,.54});
    double sun=max(0.,dot(n,light));
    if(sun>0&&scene.trace(p,light).c) sun=0;
    double ao=0;
    for(int i=0;i<3;i++){
        V r{random()-.5,random()-.5,random()-.5};
        if(dot(n,r)<0) r=r*(-1);
        Hit block=scene.trace(p,unit(r+n*.08),.11);
        if(block.c) ao+=1-block.distance/.11;
    }
    V sky=V{.56,.64,.72}*((1-.175*ao)*(.81+.25*n.y+.08*n.z));
    V lamp=V{1.865,.60,.995}-p;
    double amber=max(0.,dot(n,unit(lamp)))*.023/(dot(lamp,lamp)+.015);
    V color=rgb(h.c)*(sky+V{.71,.565,.35}*sun+V{1,.48,.14}*amber);
    if(h.c==glow||h.c==0xff9c32) color=rgb(h.c);
    if(h.c==brass||h.c==iron||h.c==0x267c89)
        color=color+V{48,53,61}*sq(1-abs(dot(n,dir)));
    return color;
}

struct Camera{const char* label; V eye,aim; double width;};
constexpr Camera views[]={
    {"yard",{2.00,1.26,3.20},{1.47,.455,1.08},1.97},
    {"bucket",{1.55,.94,1.94},{1.23,.552,1.14},.78},
    {"lantern",{2.19,.825,1.64},{1.865,.669,.995},.77}
};
void render(const Scene& s,const Camera& camera,int mm,int w,int samples){
    int h=w*2/3;
    V forward=unit(camera.aim-camera.eye),right=unit(cross(forward,{0,1,0})),up=cross(right,forward);
    double spread=camera.width/w/sqrt(dot(camera.aim-camera.eye,camera.aim-camera.eye));
    std::vector<unsigned char> pixels(w*h*3);
    std::atomic<int> next{};
    auto work=[&](){
        for(int j=next++;j<h;j=next++){
            Random random{unsigned(j+1)*925373u};
            for(int i=0;i<w;i++){
                V sum{};
                for(int y=0;y<samples;y++) for(int x=0;x<samples;x++){
                    V ray=forward+right*((i+(x+.5)/samples-w*.5)*spread)
                                  +up*((h*.5-j-(y+.5)/samples)*spread);
                    sum=sum+shade(s,camera.eye,unit(ray),random);
                }
                int idx=3*(j*w+i);
                for(double c:{sum.x,sum.y,sum.z})
                    pixels[idx++]=static_cast<unsigned char>(std::clamp(c/(samples*samples)+.5,0.,255.));
            }
        }
    };
    {
        std::vector<std::jthread> pool;
        for(unsigned i=0;i<std::clamp(std::thread::hardware_concurrency(),1u,16u);i++)
            pool.emplace_back(work);
    }
    std::string file=std::string(camera.label)+"-"+std::to_string(mm)+".ppm";
    std::ofstream stream(file,std::ios::binary);
    stream.exceptions(std::ios::failbit|std::ios::badbit);
    stream<<"P6\n"<<w<<" "<<h<<"\n255\n";
    stream.write(reinterpret_cast<const char*>(pixels.data()),pixels.size());
    std::cout<<file<<std::endl;
}
}
int main(int argc,char** argv){
    bool quick=argc==2&&std::string(argv[1])=="--quick";
    for(int label:{16,8,4,2}){
        Scene world(1024/label);
        garden(world);
        for(const auto& camera:views) render(world,camera,label,quick?600:1200,quick?1:3);
    }
}
