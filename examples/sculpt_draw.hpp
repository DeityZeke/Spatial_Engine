#pragma once
#include "sculpt.hpp"
#include <filesystem>
#include <fstream>
#include <string>

// Offline geometry inspection. Orthographic depth and normals come from
// the same oriented triangles consumed by the solid integral.
namespace sculpt::plate {
inline Vec normalized(Vec v) {
    double n=norm(v);
    return n? v*(1/n):Vec{};
}
struct Pixel {
    float z=-100,nx{},ny{},nz{};
};
struct Image {
    int side;
    std::vector<Pixel> pixels;
    Vec centre,eye,right,up;
    double scale;
    Image(int resolution,Vec focus,Vec towards,double width)
        :side(resolution),pixels(side*side),centre(focus),eye(normalized(towards)),
         right(normalized(cross({0,1,0},eye))),up(cross(eye,right)),scale(side/width){}
    Vec project(Vec p) const {
        Vec d=p-centre;
        return {dot(d,right)*scale+side*.5,side*.5-dot(d,up)*scale,dot(d,eye)};
    }
    Vec at(int x,int y,double z) const {
        return centre+eye*z+right*((x+.5-side*.5)/scale)+up*((side*.5-y-.5)/scale);
    }
    float depth(int x,int y) const {
        return x>=0 && y>=0 && x<side && y<side?pixels[x+y*side].z:-100;
    }
    void draw(Triangle t) {
        Vec a=project(t.a),b=project(t.b),c=project(t.c),u=b-a,v=c-a;
        double det=u.x*v.y-v.x*u.y;
        if(det>=-1e-14)return;
        int x0=std::max(0,int(std::ceil(std::min({a.x,b.x,c.x})-.5)));
        int x1=std::min(side-1,int(std::floor(std::max({a.x,b.x,c.x})-.5)));
        int y0=std::max(0,int(std::ceil(std::min({a.y,b.y,c.y})-.5)));
        int y1=std::min(side-1,int(std::floor(std::max({a.y,b.y,c.y})-.5)));
        if(x1<x0 || y1<y0)return;
        auto n=normalized(cross(t.b-t.a,t.c-t.a));
        for(int y=y0;y<=y1;y++) for(int x=x0;x<=x1;x++) {
            double i=((x+.5-a.x)*v.y-(y+.5-a.y)*v.x)/det;
            double j=((y+.5-a.y)*u.x-(x+.5-a.x)*u.y)/det;
            if(i< -1e-9 || j< -1e-9 || i+j>1+1e-9)continue;
            double z=a.z+u.z*i+v.z*j;
            auto &p=pixels[y*side+x];
            if(z>p.z)p={float(z),float(n.x),float(n.y),float(n.z)};
        }
    }
};
inline double grain(Vec p,double size) {
    auto h=[&](double n){return unsigned(int(std::floor(n*size)));};
    unsigned v=h(p.x)*0x93ac894du ^ h(p.y)*0x581b4d29u ^ h(p.z)*0x45779ee9u;
    v^=v>>13;v*=0xe7c1bbbdu;v^=v>>15;
    return double(v&255)/255.-.5;
}
inline Vec pigment(Sample model,Vec p,Vec n) {
    auto form=model.form;
    auto [x,y,z]=p;
    double tint=1.+.112*grain(p,92)+.092*grain(p,37)+.078*grain(p,12);
    double patch=(std::sin(x*7.+y*3.-z*9.)+std::sin(y*13.-z*4.+x*3.))*.5;
    if(model.cut && norm(p-model.centre())<.192) {
        constexpr Vec fresh[]{{152,147,140},{193,132,77},{226,188,147},{157,113,84}};
        return fresh[unsigned(form)]*tint;
    }
    if(form==Form::trunk) {
        Vec q{x+.017*std::sin(6*y)-.1*y,.15*y,z+.026*std::cos(7*y)};
        double dark=grain(q,54)*.37+grain(q,22)*.33+grain(q,9)*.22;
        Vec wood={140,84,47};
        if(n.y>.82 && y>1.99)wood={223,177,117};
        else if(y<.42 && n.y+patch*.25>.7)wood={102,106,42};
        return wood*(tint+dark);
    }
    if(form==Form::arch) {
        double course=y<1.173 ? std::floor((y-.175)/.183):std::round(11/pi*std::atan2(x,y-1.176));
        auto stone=Vec{203,167,122};
        if((y>1.082 && y<1.18) || y<.167)stone={181,142,105};
        if(y>1.6 && course==0)stone={228,186,124};
        return stone*(tint+.25*grain({course,0,x>0?1.:0.},1)+.037*patch);
    }
    double seam=y-.16*x+.027*patch;
    auto color=Vec{142,146,151};
    if(form==Form::hill) {
        color={170,121,88};
        if(x>.456 && x<.898 && z>.272 && y<.392)color={173,128,95};
        else if((x<-.15 && x>-.9 && z>.17 && z<.74 && y>.3) ||
           (std::abs(x-.38*z)<.345 && y>.49 && n.y<.84))color={130,132,127};
        else if(n.y>.78 && y>.195+.066*patch)color=Vec{144,155,68}*(1+.16*patch);
        else if(n.y>.41 && y>.43)color={184,154,118};
        else if(seam<.25)color={111,102,97};
    } else if(n.y>.4 && patch+grain(p,43)>.18)color={128,137,73};
    else if(n.y>.33)color={165,159,145};
    return color*(tint+.06*patch+.04*grain({0,seam,0},34));
}
inline double visibility(const Image &light,Vec p,Vec n) {
    auto q=light.project(p+n*.004);
    int x=int(std::floor(q.x)),y=int(std::floor(q.y));
    double sum=0;
    for(int i=-2;i<=2;i++)for(int j=-2;j<=2;j++)
        sum+=light.depth(x+i,y+j)<q.z+.008;
    return sum/25;
}
enum class Mode { warm, clay, outline, paint };
inline void save(const Image &cam,const Image &light,Sample model,Mode mode,const std::filesystem::path &path) {
    std::ofstream out(path,std::ios::binary);
    out.exceptions(std::ios::failbit|std::ios::badbit);
    out<<"P6\n"<<cam.side<<" "<<cam.side<<"\n255\n";
    for(int y=0;y<cam.side;y++)for(int x=0;x<cam.side;x++) {
        auto a=cam.pixels[x+y*cam.side];
        Vec base=cam.at(x,y,0),n{a.nx,a.ny,a.nz};
        bool ground=a.z< -10;
        Vec p=base+cam.eye*(ground?-base.y/cam.eye.y:a.z);
        if(ground)n={0,1,0};
        Vec color;
        if(mode==Mode::outline)color=ground?Vec{238,229,205}:Vec{38,45,52};
        else {
            bool clay=mode==Mode::clay;
            color=ground?Vec{116,124,120}*(.995+.042*grain(p,67)+.041*grain(p,18)):
                  clay?Vec{200,193,180}:pigment(model,p,n);
            if(mode!=Mode::paint) {
                double occ=0;
                // Local screen-space concavity, kept separate from sun visibility.
                double current=ground?dot(p-cam.centre,cam.eye):a.z;
                for(int i=0;i<12;i++) {
                    double rad=cam.scale*(.009+.008*i);
                    int dx=int(std::round(rad*std::cos(i*2.4))),dy=int(std::round(rad*std::sin(i*2.4)));
                    double dz=cam.depth(x+dx,y+dy)-current;
                    if(std::abs(dz)>.24)continue;
                    Vec delta=cam.right*(dx/cam.scale)-cam.up*(dy/cam.scale)+cam.eye*dz;
                    occ+=std::clamp(dot(n,delta)/(norm(delta)+.001)-.12,0.,1.);
                }
                double sky=std::clamp(.405+.207*n.y-.042*occ,.18,.7);
                double sun=visibility(light,p,n)*std::max(0.,dot(n,light.eye));
                if(clay)color=color*(sky+.58*sun);
                else color={color.x*(sky*.92+.78*sun),color.y*(sky+.63*sun),color.z*(sky*1.19+.43*sun)};
                double far=ground?std::clamp((norm(p-Vec{0,0,0})-.95)*.56,0.,1.):0.;
                color=color*(1.-far*.54)+Vec{59,76,92}*(far*.54);
            }
        }
        for(int k=0;k<3;k++)out.put(char(std::clamp(color[k],0.,255.)));
    }
}
inline void render(const std::filesystem::path &folder,Sample specimen,int count,bool boxes) {
    unsigned i=unsigned(specimen.form);
    const double height[]{.55,1.05,1.08,.52};
    bool close=!boxes && !specimen.cut && count==128;
    double width=i==0?2.48:2.78;
    Vec camera{i==3?-.36:i==1?-.3:.38,i==3?.68:.31,1};
    Vec focus{0,height[i],0};
    Image light(1152,focus,{-.62,.91,.46},3.44);
    Image normal(896,focus,camera,width);
    Image detail(close?672:1,specimen.centre(),{-.28,.23,1},.984);
    Image side(close?416:1,focus,{1,.64,-.238},width+.18);
    sweep(specimen,count,boxes,[&](Triangle t) {
        light.draw(t);normal.draw(t);
        if(close) {detail.draw(t);side.draw(t);}
    });
    auto write=[&](const Image &cam,const char *name,Mode mode=Mode::warm){
        save(cam,light,specimen,mode,folder/(std::string(names[i])+"-"+name+".ppm"));
    };
    write(normal,boxes?"cube":specimen.cut?"cut":count==128?"full":"coarse");
    if(close) {
        write(detail,"near");write(side,"side");
        write(normal,"clay",Mode::clay);write(normal,"outline",Mode::outline);write(normal,"paint",Mode::paint);
    }
}
// Top-down plan of the existing two-facet patches, with a contour at
// the first spill. The fill is a static capacity diagnostic.
inline void dish(const std::filesystem::path &folder,Dish d) {
    std::ofstream out(folder/(d.cut?"dish-cut.ppm":"dish-full.ppm"),std::ios::binary);
    out.exceptions(std::ios::failbit|std::ios::badbit);
    constexpr int side=464;
    out<<"P6\n"<<side<<" "<<side<<"\n255\n";
    for(int j=0;j<side;j++)for(int i=0;i<side;i++) {
        int x=i*2/side-1,z=j*2/side-1;
        double u=(i+.5)*2/side-1-x,v=(j+.5)*2/side-1-z;
        auto cap=d.patch(x,z);
        double h=cap.elevation(u,v),depth=d.spill()-h;
        auto [a,b,c]=cap.facets(x,z)[int(u<v)];
        auto n=normalized(cross(b-a,c-a));
        Vec color=Vec{208,168,116}*(.74+.2*n.x+.1*n.z);
        if(depth>0)color=Vec{103,193,188}*(1.-.58*depth);
        if(std::abs(depth)<.006 && n.y<.999)color={250,241,213};
        if(std::abs(u-v)<.004 || u<.004 || v<.004)color=color*.55;
        for(int k=0;k<3;k++)out.put(char(color[k]));
    }
}
} // namespace sculpt::plate
