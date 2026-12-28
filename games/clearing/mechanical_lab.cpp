#include "mechanical_lab.hpp"
#include "gear_lab.hpp"
#include "train_lab.hpp"
#include "peg_lab.hpp"
#include "yaw_lab.hpp"
#include "mill_lab.hpp"
#include "block_lab.hpp"
#include "traction_lab.hpp"
#include "impact_lab.hpp"
#include "runout.hpp"
#include "spill_lab.hpp"
#include "pipe_lab.hpp"
#include "lever_lab.hpp"
#include "sluice_lab.hpp"
#include "wheel_lab.hpp"
#include "meshing.hpp"
#include <numbers>
#include <tuple>

namespace clearing {
using namespace mechanics;
namespace {
// Same density examples as the thermal panel trials. The axle runs along Z.
constexpr Mount rig{1,{{0,.42,0}},1,3,.96,.035,7870,{{{2,-.244,.08},{3,.244,.08}}}};
std::vector<Wheel> wheels(unsigned kit) {
    switch (kit) {
    case 0: return {{10,1,0,.050,.25,2600}};
    case 1: return {{11,3,0,.050,.25,7870}};
    case 2: return {{12,3,0,.050,.32,7870}};
    default: return {{13,3,-.105,.050,.25,7870},{14,3,.105,.050,.25,7870}};
    }
}
}

MechanicalLab::MechanicalLab():shaft(rig,wheels(1)) { shaft.set(0,controls()); }

Inputs MechanicalLab::controls() const {
    return {enabled?double(drive):0.,double(brake),double(load),bearing==1?.5:0.,bearing==2?.4:0.};
}
const char *MechanicalLab::wheel() const {
    constexpr const char *names[]{"Stone","Iron","Wide iron","Twin iron"};
    return names[kit];
}
const char *MechanicalLab::support() const {
    constexpr const char *names[]{"Ideal","Dry","Viscous"};
    return names[bearing];
}
bool MechanicalLab::key(int k) {
    if (k>='1' && k<='4') {
        if (read().omega) return false;
        shaft.refit(time(),wheels(k-'1'));
        kit=k-'1';
        return true;
    }
    switch (k) {
    case ' ': enabled=!enabled; break;
    case 'R': drive=-drive; break;
    case 'D': case 'A':
        drive=(drive<0?-1:1)*std::clamp(std::abs(drive)+(k=='A'?-1:1),1,12);
        break;
    case 'B': bearing=(bearing+1)%3; break;
    case 'J': if (brake) --brake; break;
    case 'K': if (brake<20) ++brake; break;
    case 'L': load=(load+1)%7; break;
    case 'X':
        if (!enabled && brake==20) brake=0;
        else { enabled=false; brake=20; }
        break;
    default: return true;
    }
    shaft.set(time(),controls());
    return true;
}

save::Bytes MechanicalLab::checkpoint() const {
    records::Writer w;
    w.put(0x31424c4d); // MLB1
    w.wide(ticks);
    for (auto x:{kit,bearing,unsigned(drive+12),unsigned(enabled),brake,load}) w.put(x);
    auto data=shaft.checkpoint();
    w.data.insert(w.data.end(),data.begin(),data.end());
    w.put(records::checksum(w.data));
    return std::move(w.data);
}
MechanicalLab MechanicalLab::restore(records::View data) {
    records::valid(data.size()>4);
    records::Reader r{data.first(data.size()-4)};
    records::valid(records::Reader{data.last(4)}.get()==records::checksum(r.rest) && r.get()==0x31424c4d);
    MechanicalLab result;
    result.ticks=r.wide();
    result.kit=r.get();
    result.bearing=r.get();
    auto torque=r.get(), on=r.get();
    result.brake=r.get();
    result.load=r.get();
    records::valid(result.ticks<(1ULL<<52) && result.kit<4 && result.bearing<3 && torque<=24 &&
                   torque!=12 && on<=1 && result.brake<=20 && result.load<=6);
    result.drive=int(torque)-12;
    result.enabled=on!=0;
    result.shaft=Assembly::restore(r.rest);
    auto &s=result.shaft.mount();
    auto parts=wheels(result.kit);
    records::valid(s.frame.origin==rig.frame.origin && s.frame.x==rig.frame.x && s.frame.y==rig.frame.y &&
                   s.frame.z==rig.frame.z && s.id==rig.id && s.shaft==rig.shaft && s.material==rig.material &&
                   s.length==rig.length && s.radius==rig.radius && s.density==rig.density &&
                   std::ranges::equal(result.shaft.parts(),parts) && result.shaft.settings()==result.controls());
    for (unsigned i=0;i<2;++i) {
        auto b=s.bearings[i], ref=rig.bearings[i];
        records::valid(b.id==ref.id && b.centre==ref.centre && b.width==ref.width);
    }
    (void)result.read();
    return result;
}

namespace {
constexpr double tau=2*std::numbers::pi;
constexpr unsigned ink=0x192733,steel=0x62798a,silver=0xbacbd0,teal=0x157f82,
                   enamel=0x104e5b,brass=0xe19942,cream=0xffe6a6,red=0xdd492b;
Vec polar(double t,double r,double z=0) {return {std::cos(t)*r,std::sin(t)*r,z};}

// Symmetric cast legs with sloped outer rails, an open arch and proud ribs.
// Local coordinates are relative to the shaft centre at 128 cells/m.
inspection::Surfaces casting() {
    std::map<mvx::Key,mvx::Block> cells;
    auto put=[&](int x,int y,int z,unsigned value) {
        auto chunk=[](int i){return int(std::floor(i/16.));};
        cells[{chunk(x),chunk(y),chunk(z)}][(x&15)+16*(y&15)+256*(z&15)]=value;
    };
    for(int sign:{-1,1}) {
        unsigned slope=inspection::wedge(sign,1),inside=inspection::wedge(-sign,-1);
        // Join continuous 45-degree runs to vertical faces. Each wedge
        // ends exactly at the start of the following row.
        auto outer=[](int y){return 23-std::clamp(y-4,0,8)-std::clamp(y-25,0,7);};
        auto inner=[](int y){return 13-std::clamp(y-4,0,5)-std::clamp(y-22,0,8);};
        for(int row=0;row<44;++row) {
            int hi=row<4?26:outer(row),lo=row<4?0:inner(row+1);
            for(int i=lo;i<hi;++i) {
                unsigned shape=0;
                if(row>=4 && outer(row+1)<hi && i==hi-1) shape=slope;
                else if(row>=4 && inner(row)>lo && i==lo) shape=inside;
                int x=sign==1?i:-1-i;
                bool rib=(row<30 && i<=lo+1) || i>=hi-2;
                int depth=row<4?10:rib?6:5;
                for(int z=-depth;z<depth;++z) {
                    unsigned paint=row<2?1:row<4?2:rib?4:i==lo?3:5;
                    if(row<4 && i>=24 && (z>=8 || z< -8)) continue;
                    put(x,row-50,z,paint|shape);
                }
            }
        }
    }
    auto asset=inspection::sculpt(cells,{0,ink,steel,enamel,0x28898a,0x15646d},128);
    return inspection::sculptSurface(asset);
}

struct Bench {
    Scene out;
    bool grid;
    void box(Vec c,Vec size,unsigned color) {
        out.items.push_back({scenery,Box{c-size*.5,c+size*.5},color});
    }
    void triangle(Vec a,Vec b,Vec c,unsigned color) {
        out.items.push_back({scenery,Triangle{a,b,c},color});
    }
    void quad(Vec a,Vec b,Vec c,Vec d,unsigned color) {
        triangle(a,b,c,color);
        triangle(a,c,d,color);
    }
    void mark(Vec c,double t,double start,double end,double half,unsigned color) {
        Vec r=polar(t,1),h{-r.y*half,r.x*half,0};
        quad(c+r*start-h,c+r*end-h,c+r*end+h,c+r*start+h,color);
    }
    // Turn a cross section around the shaft. Keep the shoulders sharp.
    void band(Vec c,double r0,double z0,double r1,double z1,unsigned color,int n=36,double t=0) {
        for(int i=0;i<n;++i) {
            double a=t+tau*i/n,b=t+tau*(i+1)/n;
            auto p=c+polar(a,r0,z0),q=c+polar(b,r0,z0);
            auto u=c+polar(a,r1,z1),v=c+polar(b,r1,z1);
            if(r0) triangle(p,q,v,color);
            if(r1) triangle(p,v,u,color);
        }
    }
    void disk(Vec c,double r,double width,unsigned color,int n=32,double t=0) {
        double h=width*.5;
        band(c,0,-h,r,-h,color,n,t);
        band(c,r,-h,r,h,color,n,t);
        band(c,r,h,0,h,color,n,t);
    }
    void plate(double x,double y,double z,double w,double h,double depth,double cut,unsigned color) {
        std::array<Vec,8> edge{{{-w+cut,0,-depth},{w-cut,0,-depth},{w,0,-depth+cut},
            {w,0,depth-cut},{w-cut,0,depth},{-w+cut,0,depth},{-w,0,depth-cut},{-w,0,-depth+cut}}};
        Vec bottom{x,y-h,z},top{x,y+h,z};
        for(int i=0;i<8;++i) {
            auto a=edge[i],b=edge[(i+1)%8];
            triangle(bottom,bottom+a,bottom+b,color);
            triangle(top,top+a,top+b,color);
            quad(top+a,top+b,bottom+b,bottom+a,color);
        }
    }
    void bearing(Vec c) {
        static const auto form=casting();
        auto &m=form.mesh;
        for(size_t i=0;i<m.indices.size();i+=3) {
            auto point=[&](size_t j) {
                auto p=m.vertices[m.indices[i+j]].point;
                return c+Vec{p[0],p[1],p[2]};
            };
            triangle(point(0),point(1),point(2),m.vertices[m.indices[i]].color&0xffffff);
        }
        disk(c,.092,.08,teal);
        disk(c,.069,.09,ink);
        disk(c,.053,.096,brass);
        for(int sign:{-1,1}) {
            plate(c.x+sign*.175,.069,c.z,.017,.009,.021,.009,ink);
            plate(c.x+sign*.175,.081,c.z,.012,.005,.014,.005,silver);
        }
    }
    void axle(const Mount &m,double t) {
        auto c=m.frame.origin;
        for(auto p:m.bearings) bearing(c+Vec{0,0,p.centre});
        disk(c,m.radius,m.length,silver,grid?20:36,t);
        for(int s:{-1,1}) mark(c+Vec{0,0,s*(m.length*.5+.001)},t,0,.031,.006,ink);
    }
    void housing(Vec c,unsigned color) {
        // An apron flares from the round housing to its bolted foot.
        plate(c.x,.049,c.z,.109,.019,.053,.018,ink);
        for(int s:{-1,1}) {
            Vec a{c.x+s*.087,.068,c.z-.04},b{c.x+s*.045,.33,c.z-.04};
            Vec back{0,0,.08};
            quad(a,b,b+back,a+back,steel);
            quad({c.x,.068,c.z-.04},a,b,{c.x,.33,c.z-.04},enamel);
            quad({c.x,.068,c.z+.04},a+back,b+back,{c.x,.33,c.z+.04},enamel);
        }
        disk(c,.103,.074,ink);
        disk(c,.098,.083,color);
        disk(c,.076,.099,enamel);
        for(int j=0;j<8;++j) mark(c+Vec{0,0,-.042},j*tau/8,.081,.096,.003,cream);
    }
    void wheel(Wheel w,double t) {
        Vec c=rig.frame.point({0,0,w.centre});
        double r=w.radius,h=w.width*.5;
        int n=grid?48:96;
        bool stone=w.material==1;
        band(c,r,-h+.006,r,h-.006,stone?0x968878:steel,n,t);
        for(int sign:{-1,1}) {
            auto strip=[&](double a,double z,double b,double v,unsigned color) {
                band(c,a,sign*(h+z),b,sign*(h+v),color,n,t);
            };
            strip(r,-.006,r-.006,0,stone?0xc6b098:silver);
            strip(r-.006,0,r*.93,0,ink);
            strip(r*.93,0,r*.76,0,stone?0xb79f89:teal);
            strip(r*.76,0,r*.735,-.006,stone?0x796659:brass);
            strip(r*.735,-.006,.080,-.006,stone?0x796659:enamel);
            strip(.080,-.006,.073,.006,ink);
            strip(.073,.006,.059,.012,brass);
            strip(.059,.012,.035,.012,steel);
            Vec face=c+Vec{0,0,sign*h},dz{0,0,sign*.001};
            for(int j=0;j<36;++j) {
                double a=t+j*tau/36;
                if(j%3==0) {
                    Vec p=face+polar(a,r*.827);
                    disk(p+dz*2,.011,.004,ink,8,t);
                    disk(p+dz*5,.007,.004,silver,6,t);
                } else mark(face+dz,a,r*.837,r*.87,.0018,silver);
            }
            mark(face+dz,t,.077,r*.757,.012,cream);
            mark(face+dz,t,r*.87,r*.97,.012,cream);
            for(double a:{-.13,.13}) mark(face-dz*5,t+a,r*.40,r*.71,.002,brass);
            mark(face-dz*5,t+tau*.5,r*.47,r*.72,.026,red);
        }
    }
    void gear(const Gear &g,const GearShape &form,double t,double slide,bool output,double trim=1) {
        Vec c=g.mount.frame.point({0,0,g.centre+slide});
        double h=g.width*.5;
        double cs=std::cos(t),sn=std::sin(t);
        auto transform=[&](Vec v){return c+Vec{cs*v.x-sn*v.y,sn*v.x+cs*v.y,0};};
        unsigned edge=output?0xcb8433:steel,face=output?0xf6b957:silver;
        Vec dz{0,0,h};
        // Bevel both sides of every tooth, keeping its centre section
        // on the physical outline. Join the two rings by angle, sharing
        // the exact rim vertices used by the web and window walls.
        double step=tau/6,half=(step-form.windowAngle)*.5;
        auto rimAngle=[&](size_t i) {
            int j=int(i%16);
            return (i/16)*step+(j<4?-half+j*half*.5:half+(j-4)*form.windowAngle/12);
        };
        size_t n=form.outline.size();
        auto point=[&](size_t i){return form.outline[i%n];};
        auto angle=[&](size_t i) {
            auto p=point(i);
            double u=std::atan2(p.y,p.x);
            return u+tau*std::round((double(i)/n*tau-u)/tau);
        };
        auto inward=[](Vec v){return Vec{-v.y,v.x,0}*(1/length(v));};
        auto inset=[&](size_t i) {
            auto p=point(i);
            auto u=inward(p-point(i+n-1)),v=inward(point(i+1)-p);
            return transform(p+(u+v)*(.0018*trim/(1+dot(u,v))));
        };
        for(size_t i=0;i<n;++i) {
            Vec a=transform(point(i)),b=transform(point(i+1));
            Vec h0{0,0,h-.002};
            quad(a-h0,b-h0,b+h0,a+h0,edge);
            for(int s:{-1,1}) quad(a+h0*s,b+h0*s,inset(i+1)+dz*s,inset(i)+dz*s,output?cream:0xdceaed);
        }
        for(size_t i=0,j=0;i<n || j<96;) {
            auto outer=inset(i),inner=c+polar(t+rimAngle(j),form.rim);
            bool next=j==96 || (i<n && angle(i+1)<rimAngle(j+1));
            auto end=next?inset(++i):c+polar(t+rimAngle(++j),form.rim);
            for(int s:{-1,1}) triangle(outer+dz*s,inner+dz*s,end+dz*s,face);
        }
        // Six real openings. The spokes are bounded by radial faces.
        for(int i=0;i<6;++i) {
            double axis=t+i*step;
            for(int side:{-1,1}) {
                double u=axis+side*half;
                auto inner=c+polar(u,form.hub),outer=c+polar(u,form.rim);
                quad(inner-dz,outer-dz,outer+dz,inner+dz,enamel);
            }
            for(int j=0;j<16;++j) {
                bool spoke=j<4;
                auto l=t+rimAngle(i*16+j),r=t+rimAngle(i*16+j+1);
                auto u=c+polar(l,form.hub),v=c+polar(r,form.hub);
                auto x=c+polar(l,form.rim),y=c+polar(r,form.rim);
                if(!spoke) {
                    quad(x-dz,y-dz,y+dz,x+dz,ink);
                    quad(u-dz,v-dz,v+dz,u+dz,enamel);
                }
                for(int s:{-1,1}) {
                    auto z=dz*s;
                    if(spoke) quad(u+z,v+z,y+z,x+z,teal);
                    quad(u+z,v+z,c+polar(r,g.mount.radius)+z,c+polar(l,g.mount.radius)+z,enamel);
                }
            }
            for(int s:{-1,1}) {
                Vec p=c+Vec{0,0,s*(h+.001)};
                mark(p,axis,form.hub,form.rim,.006*trim,i?enamel:cream);
                disk(p+polar(axis,g.root()*.9,s*.006),.010*trim,.004,ink,8,t);
                disk(p+polar(axis,g.root()*.9,s*.009),.006*trim,.003,silver,6,t);
            }
        }
        for(int s:{-1,1}) {
            auto ring=[&](double x,double u,double y,double v,unsigned color) {
                band(c,x,s*(h+u),y,s*(h+v),color,grid?36:72,t);
            };
            double r=g.root();
            ring(.813*r,0,.84*r,.006,ink);
            ring(.84*r,.006,.96*r,.006,output?brass:teal);
            ring(.96*r,.006,.98*r,0,steel);
            ring(form.hub,0,form.hub*.9,.011,ink);
            ring(form.hub*.9,.011,.046*trim,.011,brass);
            ring(.046*trim,.011,g.mount.radius,.019,steel);
            mark(c+Vec{0,0,s*(h+.008)},t,r*.93,r*1.015,.007*trim,cream);
        }
    }
    void room() {
        // Plank worktop, graduated rail and bolted pillow blocks.
        // Recessed panelling behind the worktop gives the revolving index
        // a quiet background even at grazing camera angles.
        box({2.56,1.1,0},{.08,2.5,5},0x304654);
        box({-2.56,1.1,0},{.08,2.5,5},0x304654);
        for (int i=-5;i<=4;++i)
            box({-2.50,1.1,i*.44},{.05,2.5,.038},ink);
        for(double y:{.08,1.0,1.83}) {
            box({-2.46,y,0},{.095,.094,5},0x1d303c);
            box({-2.41,y+.039,0},{.012,.009,5},brass);
        }
        box({0,1.1,1.86},{6,2.6,.10},ink);
        for(int i=-12;i<=12;++i) {
            box({i*.24,1.1,1.80},{.234,2.4,.045},0x293f4b+(i%3+1)*0x020202);
            if(i%4==0) box({i*.24,1.12,1.74},{.044,2.3,.065},0x152c36);
        }
        for(double y:{.08,1.0,1.83}) {
            box({0,y,1.69},{6,.094,.116},0x1d303c);
            box({0,y+.039,1.628},{6,.009,.012},brass);
        }
        box({0,-.106,0},{10,.1,10},ink);
        for (int i=-14;i<=14;++i)
            box({i*.195,-.053,0},{.192,.076,5},0x714833+(i%3+1)*0x060503);
    }
    void sails(std::span<const mechanics::Panel> boards,Vec origin,double t) {
        Rigid pose=Rigid::rotation({0,0,1},t,origin);
        auto hub=pose.point({0,0,boards.front().centre.z});
        disk(hub-Vec{0,0,.075},.035,.23,silver,32,t);
        disk(hub,.095,.065,ink,40,t);
        disk(hub,.080,.085,teal,40,t);
        disk(hub,.054,.094,brass,32,t);
        disk(hub,.037,.102,steel,8,t);
        for(int side:{-1,1}) {
            for(int i=0;i<8;++i)
                disk(hub+polar(t+tau*i/8,.067,side*.043),.0055,.008,cream,6,t);
            mark(hub+Vec{0,0,side*.052},t,0,.03,.004,ink);
        }
        for(size_t j=0;j<boards.size();++j) {
            auto &p=boards[j];
            Vec c=pose.point(p.centre),a=pose.direction(p.span)*.5,b=pose.direction(p.chord)*.5;
            auto d=cross(a,b);
            auto n=d*(1/length(d));
            Vec h=n*(p.thickness*.5);
            unsigned wood=0xba6a32+unsigned((j*13)%19)*0x020201;
            // Plank edges and a central rib carry the alternating oak faces.
            for(int side:{-1,1}) {
                Vec face=c+h*side;
                quad(face-a-b,face+a-b,face+a+b,face-a+b,wood);
                quad(c+a*side-b-h,c+a*side+b-h,c+a*side+b+h,c+a*side-b+h,0x673a24);
                quad(c+b*side-a-h,c+b*side+a-h,c+b*side+a+h,c+b*side-a+h,0x814925);
                auto strip=[&](double left,double right,double height,unsigned paint) {
                    Vec f=face+n*(height*side);
                    quad(f+a*left-b,f+a*right-b,f+a*right+b,f+a*left+b,paint);
                };
                strip(-.96,-.88,.0004,0xe0a264);
                strip(.59,.62,.0004,0x98592e);
                if(j%6==4) {
                    strip(-.53,.65,.0008,teal);
                    strip(.45,.58,.001,cream);
                }
                if(j%6==5) {
                    strip(-1,-.7,.0008,cream);
                    strip(.47,1,.0008,enamel);
                }
                Vec half=b*(.011/length(b)),rib=face+n*(side*.006);
                quad(rib-a-half,rib+a-half,rib+a+half,rib-a+half,0x623624);
                for(int s:{-1,1}) {
                    quad(face-a+half*s,face+a+half*s,rib+a+half*s,rib-a+half*s,0x41291e);
                    quad(face+a*s-half,face+a*s+half,rib+a*s+half,rib+a*s-half,0x41291e);
                }
                Vec stud=rib+n*(side*.0009);
                quad(stud-a*.14,stud+half*.5,stud+a*.14,stud-half*.5,brass);
            }
            if(j%6==0) {
                Vec root=c-a;
                Vec r=root-hub;
                Vec width=b*(.017/length(b));
                for(int s:{-1,1}) {
                    auto z=n*(s*.012);
                    quad(hub+z-width,root+z-width,root+z+width,hub+z+width,steel);
                    quad(hub+width*s-z,hub+width*s+z,hub+width*s+z+r,hub+width*s-z+r,ink);
                }
            }
        }
    }
    void windScreen(const WindTrial &trial) {
        auto wall=trial.barrier();
        auto c=(wall.lo+wall.hi)*.5,size=wall.hi-wall.lo;
        box(c,size,enamel);
        for(int side:{-1,1}) {
            box(c+Vec{side*(size.x*.5-.014),0,0},{.028,size.y,.063},brass);
            box(c+Vec{0,side*(size.y*.5-.013),0},{size.x,.026,.057},ink);
        }
        for(int i=0;i<12;++i)
            box({c.x,c.y+(i-5.5)*.093,c.z},{size.x-.064,.086,.045},i%2?0x22616d:0x236977);
    }
    void windArrows(const WindTrial &trial,double time) {
        Vec air=trial.ambient();
        if(length(air)<1e-6) return;
        Vec d=air*(1/length(air)),across=cross(d,{0,1,0});
        // Each indicator samples the same upstream geometry as the sails.
        Item wall{1,trial.barrier(),0};
        std::optional<Obstacles> shelter;
        if(trial.screen) shelter.emplace(std::span<const Item>{&wall,1},std::span<const Box>{});
        for(int i=0;i<8;++i) {
            Vec p=Vec{0,.60,.60}+Vec{0,(i/2-1.5)*.214,0}+across*(i%2?.226:-.226);
            double local=length(exposedWind(air,p,shelter?&*shelter:nullptr));
            double phase=std::fmod(time*local*.075+i*.37,1.);
            double fraction=local/length(air);
            Vec c=p-d*(.208-phase*.126);
            auto h=Vec{0,.007,0},w=across*.007;
            for(auto edge:{h,w}) {
                Vec tail=c-d*(.092*fraction);
                quad(c-edge,c+edge,tail+edge,tail-edge,0x9ae5da);
                triangle(c-edge*2.7,c+edge*2.7,c+d*.034,cream);
            }
        }
    }
    void enclosedRoom() {
        room();
        // The head can face any wall. Close the open side of the bench.
        box({0,1.7,-2.54},{5.2,3.5,.08},0x293f4b);
        for(int i=-5;i<=5;++i)
            box({i*.46,1.45,-2.46},{.045,3,.065},ink);
        for(double y:{.08,1.,1.83}) {
            box({0,y,-2.40},{5,.094,.116},ink);
            box({0,y+.039,-2.34},{5,.009,.012},brass);
        }
        for(int side:{-1,1})
            box({side*2.56,2.88,0},{.08,1.10,5},0x304654);
        box({0,2.88,1.86},{6,1.06,.10},0x293f4b);
    }
    void wideRoom() {
        // Leave room to orbit the full rig and to follow a moving body at
        // either end of a track. Stretch only the workshop backdrop.
        auto first=out.items.size();
        enclosedRoom();
        for(auto i=first;i<out.items.size();++i) {
            auto &panel=std::get<Box>(out.items[i].shape);
            for(auto p:{&panel.lo,&panel.hi}) {
                p->x*=2.4;
                p->z*=2.55;
                if(p->y>0) p->y*=1.5;
            }
        }
    }
    void place(size_t start,Rigid frame) {
        for(size_t i=start;i<out.items.size();++i) {
            auto &p=std::get<Triangle>(out.items[i].shape);
            p={frame.point(p.a),frame.point(p.b),frame.point(p.c)};
        }
    }
    void tail(std::span<const mechanics::Panel> panels) {
        if(!panels.empty()) {
            double z=panels.front().centre.z;
            if(z) {
                disk({0,0,z*.5},.024,std::abs(z),brass,12);
                disk({0,0,z},.043,.085,ink,12);
            }
            auto strut=out.items.size();
            disk({0,0,.247},.018,.50,teal,12);
            disk({0,0,.503},.028,.016,brass);
            place(strut,Rigid::rotation({1,0,0},-tau/4,{0,0,z}));
            for(auto &p:panels) {
                auto c=p.centre;
                Vec y=p.span*.5,d=p.chord*.5,x{p.thickness*.5,0,0};
                for(int side:{-1,1}) {
                    Vec f=c+x*side;
                    quad(f-y-d,f-y+d,f+y+d,f+y-d,c.y>.40 || c.y<.20?brass:0x1f9290);
                    quad(f-y-d*.84+x*side*.1,f-y-d*.73+x*side*.1,
                           f+y-d*.73+x*side*.1,f+y-d*.84+x*side*.1,cream);
                    auto tip=c+d*side;
                    quad(tip-x-y,tip+x-y,tip+x+y,tip-x+y,ink);
                    auto edge=c+y*side;
                    quad(edge-d-x,edge+d-x,edge+d+x,edge-d+x,enamel);
                }
            }
        }
    }
    void flow(Vec wind,Vec axis,double time) {
        double speed=length(wind);
        auto pointer=[&](Vec centre,Vec d,double r,unsigned paint) {
            auto w=cross({0,1,0},d)*r;
            triangle(centre+d*r*2,centre-d*r+w,centre-d*r-w,paint);
        };
        pointer(axis*.48+Vec{0,.059,0},axis,.046,brass);
        if(speed) {
            Vec d=wind*(1./speed),side=cross({0,1,0},d);
            for(int i=0;i<9;++i) {
                double t=std::fmod(time*.055*speed+i*.23,1.);
                Vec pos=side*((i-4)*.228)-d*(1.24-t*.52)+Vec{0,.58+.14*(i%3),0};
                Vec h{0,.009,0},tail=pos-d*.16;
                quad(tail-h,tail+h,pos+h,pos-h,0x7bdcd0);
                for(auto w:{h*3,side*.026})
                    triangle(pos+d*.058,pos+w,pos-w,cream);
            }
            pointer(d*(-.61)+Vec{0,.064,0},d,.047,0x8bfde2);
        }
    }
    void stoneDisc(Vec foot,const Cylinder &wheel,double t,unsigned outer=0x656368) {
        auto centre=foot+wheel.centre;
        double r=wheel.radius,h=wheel.length*.5;
        band(centre,0,-h,r-.006,-h,0xb2a499,64,t);
        band(centre,r-.006,-h,r,-h+.006,0x978d88,64,t);
        band(centre,r,-h+.006,r,h-.006,0x807975,64,t);
        band(centre,r,h-.006,r-.006,h,0x59565a,64,t);
        band(centre,r-.006,h,0,h,outer,64,t);
        for(int j=0;j<32;++j) {
            auto at=t+j*tau/32;
            auto p=centre+polar(at,r+.0006),z=Vec{0,0,.021};
            auto edge=polar(at+tau*.25,j%8?.002:.006);
            quad(p-edge-z,p+edge-z,p+edge+z,p-edge+z,j%8?0x615950:cream);
        }
    }
    void basin(double bed,const OrbitWheel &wheel) {
        // Turned bowl, with a worn ring at the tread and a raised stone lip.
        band({},.485,.056,.515,.077,ink,80);
        band({},.515,.077,.515,bed+.048,enamel,80);
        band({},.5155,.092,.5155,.102,brass,80);
        band({},.515,bed+.048,.505,bed+.061,0x918273,80);
        band({},.505,bed+.061,.464,bed+.061,0xb7a78c,80);
        band({},.464,bed+.061,.454,bed+.050,0x8e826f,80);
        band({},.454,bed+.050,.446,bed+.008,0x6a5d51,80);
        band({},.446,bed+.008,.432,bed,0x998876,80);
        for(int i=0;i<16;++i) mark({0,0,bed+.0615},tau*i/16,.465,.504,.002,0x6b6057);
        double lo=wheel.orbit-wheel.width/2,hi=wheel.orbit+wheel.width/2;
        band({},.432,bed,hi,bed,0x978878,80);
        band({},hi,bed,lo,bed,0xc6b79c,80);
        band({},lo,bed,.092,bed,0xa19580,80);
        for(double r:{lo,hi})
            band({},r-.002,bed+.0004,r+.002,bed+.0004,0x76685a,80);
        disk({0,0,bed},.098,.021,ink,48);
        band({},.088,bed+.011,.061,bed+.045,teal,48);
        disk({0,0,bed+.045},.065,.018,brass,48);
        disk({0,0,bed+.10},.045,.12,steel);
    }
    void runner(Vec centre,const OrbitWheel &wheel,double sweep) {
        auto first=out.items.size();
        double r=wheel.radius,h=wheel.width/2;
        // The positive face looks away from the post. A single light
        // furrow and the offset brass pin make individual rolls visible.
        stoneDisc({},{{},r,wheel.width,wheel.density},0,0xb4aa99);
        for(int side:{-1,1}) {
            Vec face{0,0,side*(h+.0007)};
            for(int j=0;j<16;++j) {
                auto a=tau*j/16;
                auto at=[&](double d,double offset){return face+polar(a,d)+polar(a+tau/4,offset);};
                quad(at(.056,-.003),at(r-.016,.018),at(r-.016,j?.024:.036),at(.056,j?.003:.009),
                     j?0x464449:cream);
            }
            disk(face,.061,.011,ink,40);
            disk(face+Vec{0,0,side*.008},.052,.012,teal,40);
            for(int j=0;j<6;++j)
                disk(face+polar(tau*j/6,.040,side*.016),.006,.008,j?silver:brass,6);
            disk(face+Vec{0,0,side*.019},.029,.014,brass,24);
        }
        disk({0,0,h+.031},.022,.019,steel,6);
        // Radial axle from the central collar to the inboard bearing.
        disk({0,0,-(wheel.orbit+h)*.5},.022,wheel.orbit-h,silver);
        disk({0,0,.074-wheel.orbit},.034,.042,brass);
        auto pose=wheel.pose(sweep);
        pose.origin=pose.origin+centre;
        place(first,pose);
    }
    void pegDisc(const Spindle &m,double t,int i,bool crossed,bool stone,bool overlay,const Encounter &q) {
        auto &board=m.parts.front();
        auto c=m.origin+board.centre;
        auto turn=[&](Vec p){return m.origin+Vec{p.x*std::cos(t)-p.y*std::sin(t),
                                               p.x*std::sin(t)+p.y*std::cos(t),p.z};};
        double r=board.radius,h=board.length*.5;
        unsigned rim=i?0xb56834:0x8c492b, stain=i?0xd59252:0xb26c3e, trim=i?brass:teal;
        band(c,0,h,r-.005,h,stain,72,t);
        band(c,r-.005,h,r,h-.005,rim,72,t);
        band(c,r,h-.005,r,-h+.005,rim,72,t);
        band(c,r,-h+.005,r-.005,-h,stain,72,t);
        // Grain runs along the boards. Trim each strip at the turned edge.
        auto plank=[&](double y,double z) {
            double x=std::sqrt((r-.005)*(r-.005)-y*y);
            return std::pair{c+polar(t,-x,z)+polar(t+tau*.25,y),
                             c+polar(t,x,z)+polar(t+tau*.25,y)};
        };
        for(int j=-48;j<48;++j) {
            double half=(r-.005)/48;
            auto [a,d]=plank(j*half,-h);
            auto [u,v]=plank((j+1)*half,-h);
            unsigned shade=unsigned((j+48)*37%9+(j+48)/12%2*7);
            quad(a,d,v,u,stain+shade*0x010101);
            if(j%12==0 && j>-48) {
                auto [l,r0]=plank(j*half,-h-.0005);
                auto [l1,r1]=plank(j*half+.0015,-h-.0005);
                quad(l,r0,r1,l1,rim);
            }
        }
        band(c,.152,-h-.001,.155,-h-.001,rim,64,t);
        band(c,.155,-h-.001,.158,-h-.001,trim,64,t);
        disk(c-Vec{0,0,h},.084,.014,ink,48,t);
        disk(c-Vec{0,0,h+.007},.076,.012,trim,48,t);
        disk(c-Vec{0,0,h+.014},.048,.009,steel,32,t);
        for(int j=0;j<6;++j) {
            Vec p=c+polar(t+tau*j/6,.062,-h-.016);
            disk(p,.0075,.009,silver,6,t);
        }
        Vec face=c-Vec{0,0,h+.002};
        mark(face,t,.084,.14,.009,cream);
        triangle(face+polar(t,.152),face+polar(t-.12,.131),face+polar(t+.12,.131),cream);
        for(size_t j=3;j<m.parts.size()-(stone);++j) {
            auto &p=m.parts[j];
            auto o=turn(p.centre);
            double a=p.radius,z=p.length*.5;
            int n=grid?16:24;
            band(o,0,z,a,z,rim,n,t);
            bool highlight=crossed && overlay && q.pushes && q.parts[i]==j;
            band(o,a,z,a,-z+.003,highlight?red:stain,n,t);
            double lip=crossed?a:a-.003;
            band(o,a,-z+.003,lip,-z,highlight?cream:0xffca80,n,t);
            band(o,lip,-z,a*.61,-z,highlight?red:0xe9aa63,n,t);
            band(o,a*.61,-z,a*.51,-z,stain,n,t);
            band(o,a*.51,-z,0,-z,0xffce84,n,t);
            mark(o-Vec{0,0,z+.0005},t+j,-a*.44,a*.44,.002,rim);
        }
    }
    void foundation(double extent,double depth) {
        plate(0,-.002,0,extent,.026,depth,.05,ink);
        plate(0,.018,0,extent-.01,.0115,depth-.01,.05,enamel);
        for(int side:{-1,1}) {
            double x=side*(extent-.039);
            box({x,.03,0},{.025,.006,2*(depth-.05)},brass);
            int count=int((depth-.05)*50);
            for(int i=-count;i<=count;++i)
                box({x,.034,i*.02},{i%5?.012:.025,.002,.003},ink);
        }
    }
};
}

Scene MechanicalLab::scene(Style style,double radians) const {
    Bench b{{},style==Style::grid};
    double t=std::remainder(radians,tau);
    b.room();
    b.foundation(.345,.56);
    b.axle(rig,t);
    b.housing({0,.42,-.402},brake?red:steel);
    b.housing({0,.42,.402},enabled?brass:steel);
    for(auto w:shaft.parts()) b.wheel(w,t);
    return std::move(b.out);
}

Scene GearLab::scene(Style style,const PairState &p,bool overlay) const {
    Bench b{{},style==Style::grid};
    b.room();
    b.foundation(.653,.47);
    auto &a=gears.driver(),&d=contact?contact->driven():gears.driven();
    auto u=gears.settings();
    double x=std::remainder(p.a.radians,tau),y=std::remainder(p.angleB,tau);
    b.axle(a.mount,x);
    b.axle(d.mount,y);
    b.housing({a.mount.frame.origin.x,.42,.345},u.a.drive?brass:steel);
    b.housing({d.mount.frame.origin.x,.42,.345},u.b.brake?red:steel);
    b.gear(a,contact?contact->shapeA():gears.shapeA(),x,0,false);
    b.gear(d,gears.shapeB(),y,p.engaged?0:gears.stroke(),true);
    if(contact && overlay) {
        auto origin=a.mount.frame.origin+Vec{0,0,a.centre-a.width*.5-.014};
        for(unsigned i=0;i<a.teeth;++i) if(contact->config().missingA&(1u<<i))
            b.mark(origin,x+tau*i/a.teeth,a.root()*.84,a.root()*.99,.006,red);
        auto q=contact->last();
        if(q.impulses) {
            auto pos=origin+q.point;
            b.mark(pos,std::atan2(q.normal.y,q.normal.x),-.018,.032,.0016,red);
            b.disk(pos-Vec{0,0,.003},.006,.003,ink,16);
            b.disk(pos-Vec{0,0,.005},.004,.002,cream,16);
        }
    }
    return std::move(b.out);
}

Scene YawLab::scene(Style style,bool overlay) const {
    Bench b{{},style==Style::grid};
    b.enclosedRoom();
    auto &s=rig.accepted();
    auto &g=rig.geometry();
    auto upright=Rigid::rotation({1,0,0},-tau/4);
    auto base=b.out.items.size();
    b.disk({0,0,.017},.68,.055,ink,64);
    b.disk({0,0,.049},.65,.014,teal,64);
    b.band({},.53,.057,.54,.057,brass,64);
    for(int i=0;i<72;++i)
        b.mark({0,0,.057},tau*i/72,.55,i%3?.585:.635,i%3?.004:.009,i%3?steel:cream);
    b.band({},.29,.056,.13,.215,enamel);
    b.disk({0,0,.21},.15,.035,brass);
    b.band({},.13,.226,.084,.80,steel,16);
    b.disk({0,0,.79},.123,.083,ink);
    b.disk({0,0,.845},.128,.031,locked?red:brass);
    b.disk({0,0,.89},.113,.06,enamel);
    if(kit==6) b.disk({0,0,.89},.265,.05,steel);
    b.place(base,upright);
    auto moving=b.out.items.size();
    b.disk({},.115,.29,enamel);
    for(int side:{1,-1}) {
        b.disk({0,0,.145*side},.121,.035,ink);
        b.disk({0,0,.165*side},.099,.022,teal);
        b.disk({0,0,.178*side},.075,.009,brass);
        for(int i=0;i<8;++i)
            b.disk(polar(tau*i/8,.085,.178*side),.008,.012,cream,6);
    }
    if(!g.child.empty()) {
        b.disk({0,0,.208},.035,.065,silver);
        b.sails(g.child,{},s.child.radians);
    }
    b.tail(g.carrier);
    b.place(moving,rig.frame());
    if(overlay) b.flow(air().velocity,rig.frame().z,s.time);
    return std::move(b.out);
}

#include "traction_scene.inl"
#include "stock_scene.inl"
#include "impact_scene.inl"
#include "spill_scene.inl"
#include "pipe_scene.inl"
#include "lever_scene.inl"
#include "sluice_scene.inl"
#include "wheel_scene.inl"

Scene BlockLab::scene(Style style,bool overlay) const {
    Bench b{{},style==Style::grid};
    b.enclosedRoom();
    auto parts=rig.bodies();
    auto floor=parts[samples()];
    // Graduated bench, end stops and a withdrawing bridge.
    b.plate(0,.018,0,1.34,.029,.41,.07,ink);
    b.plate(0,.05,0,1.31,.013,.377,.05,brass);
    b.plate(0,.122,0,1.275,.061,.354,.035,enamel);
    b.plate(0,.189,0,1.27,.011,floor.size.z*.5,.02,rig.track().grip?steel:silver);
    b.box({0,.121,-.355},{2.44,.087,.008},ink);
    for(int i=-58;i<=58;++i) {
        double h=i%5?.024:i%10?.043:.068;
        b.box({i*.02,.158-h*.5,-.361},{i%5?.002:.005,h,.004},i%5?silver:cream);
    }
    for(int sign:{-1,1}) {
        auto stop=parts[samples()+(sign<0?1:2)];
        auto p=stop.centre;
        b.plate(p.x,p.y,0,.04,.60,.22,.017,teal);
        b.plate(p.x,1.41,0,.053,.016,.233,.023,brass);
        b.plate(p.x,.244,0,.061,.044,.255,.022,ink);
        b.box({p.x,.833,-.222},{.049,1.04,.008},ink);
        for(int i=0;i<=40;++i)
            b.box({p.x,.33+i*.025,-.227},{i%4?.014:.036,.003,.003},i%4?steel:brass);
        for(double y:{.244,1.378}) b.disk({p.x,y,y<1?-.258:-.221},.021,.013,silver,8);
    }
    if(shelf()) {
        auto p=parts.back().centre;
        b.plate(0,p.y,p.z,.52,.04,.24,.019,teal);
        b.box(p+Vec{0,0,-.242},{.96,.045,.005},brass);
        for(int s:{-1,1}) {
            b.disk(p+Vec{s*.44,0,-.246},.017,.01,ink,8);
            b.disk({s*.34,p.y,(p.z+1.8)*.5},.03,1.8-p.z,silver,24);
        }
    }
    for(unsigned i=0;i<samples();++i) {
        auto a=parts[i];
        auto p=a.centre,r=a.size*.5;
        bool wood=a.density==600;
        unsigned material=wood?0xb46531:0x847e77;
        double bevel=std::min(.014,r.x*.28);
        b.plate(p.x,p.y,p.z,r.x,r.y,r.z,bevel,material);
        // Shallow material relief, edge straps and a circular maker's mark.
        for(int j=0;j<10;++j) {
            double h=(r.y-.024)/5;
            auto c=p+Vec{0,(j-4.5)*h,-r.z-.0005};
            unsigned tint=material+unsigned((7*j+i)%11)*0x020201;
            b.box(c,{2*(r.x-bevel),h-.001,.002},tint);
            for(double side:{-1.,1.})
                b.box(p+Vec{side*r.x,(j-4.5)*h,0},{.0008,h-.001,2*(r.z-bevel)},tint);
        }
        for(int side:{-1,1}) {
            double y=p.y+side*(r.y-.014);
            b.plate(p.x,y,p.z,r.x+.001,.012,r.z+.003,bevel,wood?0x653522:steel);
            b.plate(p.x,y,p.z,r.x+.002,.003,r.z+.004,bevel,wood?brass:silver);
        }
        double radius=std::min(.046,.68*r.x);
        auto face=p-Vec{0,0,r.z};
        b.disk(face,.99*radius,.013,ink);
        b.disk(face-Vec{0,0,.008},radius*.84,.008,a.fixed?red:i?teal:brass);
        for(int j=0;j<=int(i);++j)
            b.box(face+Vec{(j-.5*i)*radius*.47,0,-.014},{.18*radius,.91*radius,.006},cream);
        if(overlay && selection==i) {
            auto tip=face+Vec{0,r.y-.052,-.021};
            b.triangle(tip,tip+Vec{-.021,.025,0},tip+Vec{.021,.025,0},cream);
            if(a.force.x) {
                double d=a.force.x>0?1:-1;
                auto tail=face+Vec{0,-.067,-.018};
                double span=.065+std::abs(a.force.x)*.00065;
                b.box(tail+Vec{d*span*.5,0,0},{span,.012,.005},brass);
                auto end=tail+Vec{d*span,0,0};
                b.triangle(end+Vec{d*.039,0,0},end+Vec{0,.025,0},end-Vec{0,.025,0},cream);
            }
        }
    }
    if(overlay && rig.track().airDensity) {
        double d=rig.track().wind>0?1:-1;
        // Static direction markers remain readable even on a sleeping trial.
        for(int i=0;i<6;++i) {
            Vec end{d*(i*.34-.76),.84,.35};
            b.box(end-Vec{d*.078,0,0},{.156,.009,.01},0x77e7d6);
            b.triangle(end+Vec{d*.056,0,0},end+Vec{0,.021,0},end-Vec{0,.021,0},cream);
        }
    }
    return std::move(b.out);
}

Scene MillLab::scene(Style style,bool overlay) const {
    Bench b{{},style==Style::grid};
    b.enclosedRoom();
    auto s=rig.accepted();
    auto &input=rig.geometry().front(),&output=rig.geometry().back();
    auto q=rig.last();
    auto head=frame();
    // Keep the dial fixed to the table. The inner shaft and stone below
    // the crossing are drawn with the absolute output angle.
    auto base=b.out.items.size();
    b.disk({0,0,.017},.68,.055,ink,64);
    b.disk({0,0,.049},.65,.014,teal,64);
    b.band({},.53,.057,.54,.057,brass,64);
    for(int i=0;i<72;++i)
        b.mark({0,0,.057},tau*i/72,.55,i%3?.585:.635,i%3?.004:.009,i%3?steel:cream);
    constexpr double bed=.132;
    auto &wheel=*output.wheel;
    b.basin(bed,wheel);
    b.place(base,Rigid::rotation({1,0,0},-tau/4));

    auto vertical=b.out.items.size();
    auto p=output.origin;
    // Sliding gear sleeve. The lower axle stays seated on the track.
    auto hub=p+Vec{0,0,p.y-bed-wheel.radius};
    b.disk(p-Vec{0,0,.085},.035,.67,silver);
    b.disk(hub-Vec{0,0,.048},.044,.18,enamel);
    b.disk(hub-Vec{0,0,.127},.052,.024,controls.brake?red:brass);
    b.disk(hub,.063,.097,teal);
    for(int side:{-1,1}) b.disk(hub+Vec{0,0,side*.05},.068,.018,brass);
    b.runner(hub,wheel,s.angle.z);
    b.pegDisc(output,s.angle.z,1,true,false,overlay,q);
    b.place(vertical,{p-output.orientation.direction(p),output.orientation.x,
                      output.orientation.y,output.orientation.z});

    // Socket around the free upper end of the vertical axle.
    auto socket=b.out.items.size();
    b.disk({0,0,.939},.076,.14,enamel);
    b.disk({0,0,.933},.084,.018,controls.lockCarrier?red:brass);
    b.disk({0,0,.895},.082,.018,ink);
    b.place(socket,Rigid::rotation({1,0,0},-tau/4));

    auto housing=b.out.items.size();
    b.disk({},.108,.29,enamel);
    for(int sign:{-1,1}) {
        b.disk({0,0,sign*.145},.115,.032,ink);
        b.disk({0,0,sign*.163},.103,.015,teal);
        b.disk({0,0,sign*.173},.076,.014,controls.lockInput?red:brass);
        for(int i=0;i<8;++i) b.disk(polar(i*tau/8,.086,sign*.174),.008,.012,cream,6);
    }
    b.tail(rig.support()->panels);
    b.place(housing,head);
    auto rotor=b.out.items.size();
    b.sails(input.panels,input.origin,s.angle.x);
    b.disk(input.origin+Vec{0,0,.2935},.035,.233,silver);
    b.pegDisc(input,s.angle.x,0,true,false,overlay,q);
    head.origin={};
    b.place(rotor,head);
    if(overlay) b.flow(air(),head.z,s.time);
    return std::move(b.out);
}

Scene PegLab::scene(Style style,bool overlay) const {
    Bench b{{},style==Style::grid};
    b.room();
    b.box({0,3.05,1.86},{6,1.3,.10},0x293f4b);
    b.box({0,2.37,1.69},{6,.094,.116},ink);
    if(crossed) {
        b.foundation(.415,1.02);
        // Continue the workshop around the end of the bench in profile.
        b.box({-2.56,1.1,-3.75},{.08,2.5,2.5},0x304654);
        for(int j=6;j<=11;++j)
            b.box({-2.50,1.1,-j*.44},{.05,2.5,.038},ink);
        for(double y:{.08,1.0,1.83}) {
            b.box({-2.46,y,-3.75},{.095,.094,2.5},0x1d303c);
            b.box({-2.41,y+.039,-3.75},{.012,.009,2.5},brass);
        }
        b.box({0,-.053,-3.75},{10,.076,2.5},0x714833);
        b.plate(0,.048,.135,.263,.019,.326,.035,ink);
        b.plate(0,.13,.135,.238,.063,.302,.040,enamel);
        b.plate(0,.202,.135,.255,.009,.32,.026,steel);
        for(int side:{-1,1}) {
            for(double z:{-.135,.11,.39}) b.plate(side*.232,.13,z,.012,.068,.024,.006,teal);
            b.box({side*.09,.036,-.614},{.026,.012,.411},steel);
        }
    } else b.foundation(.60,.47);
    auto state=rig.accepted();
    if(wind) {
        b.sails(rig.geometry().front().panels,rig.geometry().front().origin,state.angle.x);
        if(wind->screen) b.windScreen(*wind);
        if(overlay) b.windArrows(*wind,state.time);
    }
    auto q=rig.last();
    for(int i=0;i<2;++i) {
        auto &m=rig.geometry()[i];
        double t=std::remainder(state.angle[i*2],tau);
        Mount mount{unsigned(i+1),{m.origin},1,3,.84,.035,7870,{{{2,-.0625,.08},{3,.2265625,.08}}}};
        auto first=b.out.items.size();
        if(crossed && i) {
            // Build the upright output in the same local frame as its board.
            Vec foot=m.origin;
            b.disk(foot-Vec{0,0,.191},.035,.458,silver,32,t);
            if(stone()) {
                auto &wheel=m.parts.back();
                b.stoneDisc(foot,wheel,t);
            }
            b.mark(foot-Vec{0,0,.421},t,0,.031,.006,ink);
            b.disk(foot-Vec{0,0,.015},.155,.026,ink,48);
            b.band(foot,.142,-.028,.110,-.052,enamel,48);
            b.band(foot,.110,-.052,.076,-.108,teal,48);
            b.disk(foot-Vec{0,0,.115},.094,.034,controls.brake?red:ink,48);
            b.disk(foot-Vec{0,0,.144},.074,.03,brass,48);
            b.disk(foot-Vec{0,0,.173},.059,.03,steel,48);
            for(int j=0;j<8;++j) b.disk(foot+polar(tau*j/8,.139,-.032),.009,.012,silver,6);
        } else {
            b.axle(mount,t);
            auto housing=b.out.items.size();
            b.housing({m.origin.x,.42,.345},i?(controls.brake?red:steel):(controls.torque.x || wind?brass:steel));
            if(crossed) for(size_t j=housing;j<b.out.items.size();++j) {
                auto &tri=std::get<Triangle>(b.out.items[j].shape);
                tri.a.y+=.18;tri.b.y+=.18;tri.c.y+=.18;
            }
        }
        b.pegDisc(m,t,i,crossed,i && stone(),overlay,q);
        if(crossed && i) for(size_t j=first;j<b.out.items.size();++j) {
            auto &tri=std::get<Triangle>(b.out.items[j].shape);
            for(Vec *p:{&tri.a,&tri.b,&tri.c}) *p=m.at(*p-m.origin);
        }
    }
    if(!crossed && overlay && q.pushes) {
        Vec p{q.point.x,q.point.y,-.412};
        b.mark(p,std::atan2(q.normal.y,q.normal.x),-.026,.026,.002,red);
        b.disk(p-Vec{0,0,.002},.007,.003,ink,16);
        b.disk(p-Vec{0,0,.005},.004,.002,cream,16);
    }
    return std::move(b.out);
}

Scene TrainLab::scene(Style style,bool overlay) const {
    Bench b{{},style==Style::grid};
    b.room();
    b.box({0,3.05,1.86},{6,1.3,.10},0x293f4b);
    b.box({0,2.37,1.69},{6,.094,.116},ink);
    b.foundation(.865,.47);
    auto &rig=train.recipe();
    auto p=train.accepted();
    for(int i=0;i<3;++i) {
        auto &g=rig.gears[i];
        double angle=std::remainder(p.angle[i],tau);
        double slide=i==2 && !p.seated?rig.stroke:0;
        b.axle(g.mount,angle);
        if(i!=1) b.housing({g.mount.frame.origin.x,.42,.345},
            i==0?(controls.drive?brass:steel):(controls.brake?red:steel));
        b.gear(g,train.profile(i),angle,slide,i==1);
        if(!overlay) continue;
        auto origin=g.mount.frame.origin+Vec{0,0,g.centre+slide-g.width*.5-.014};
        for(unsigned j=0;j<g.teeth;++j) if(rig.cut[i]&(1u<<j))
            b.mark(origin,angle+tau*j/g.teeth,g.root()*.84,g.root()*.99,.006,red);
        if(i==2) continue;
        auto q=train.last().mesh[i];
        if(q.impulses) {
            auto pos=origin+q.point;
            b.mark(pos,std::atan2(q.normal.y,q.normal.x),-.018,.032,.0016,red);
            b.disk(pos-Vec{0,0,.003},.006,.003,ink,16);
            b.disk(pos-Vec{0,0,.005},.004,.002,cream,16);
        }
    }
    return std::move(b.out);
}
} // namespace clearing
