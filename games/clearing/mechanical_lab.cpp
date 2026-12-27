#include "mechanical_lab.hpp"
#include <numbers>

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
    // Visible surfaces only. The grid client extrudes a stair-stepped
    // circular perimeter in wheel-local cells before applying the pose.
    void disk(Vec centre,double radius,double width,unsigned color,int segments=48,double angle=0) {
        Vec h{0,0,width*.5};
        auto edge=[&](Vec a,Vec b) {
            if (a==b) return;
            triangle(centre-h,a-h,b-h,color);
            triangle(centre+h,a+h,b+h,color);
            quad(a-h,a+h,b+h,b-h,color);
        };
        if (grid && segments>8) {
            int n=std::max(4,int(std::round(radius*128)));
            for (int q=0;q<4;++q) {
                double t=angle+q*tau/4;
                Vec dx=Vec{std::cos(t),std::sin(t),0}*(radius/n),dy{-dx.y,dx.x,0};
                int x=n, y=0;
                auto next=[&](int i,int j) {
                    edge(centre+dx*x+dy*y,centre+dx*i+dy*j);
                    x=i; y=j;
                };
                for (int i=0;i<n;++i) {
                    int extent=int(std::round(std::sqrt(n*n-(i+.5)*(i+.5))));
                    if (x!=extent) { next(x,i); next(extent,i); }
                }
                next(x,n);
                next(0,n);
            }
        } else {
            auto rim=[&](int i) {
                double t=angle+i*tau/segments;
                return centre+Vec{std::cos(t),std::sin(t),0}*radius;
            };
            for (int i=0;i<segments;++i) edge(rim(i),rim(i+1));
        }
    }
    void mark(Vec c,double t,double start,double end,double half,unsigned color) {
        Vec r{std::cos(t),std::sin(t),0}, h{-r.y*half,r.x*half,0};
        quad(c+r*start-h,c+r*end-h,c+r*end+h,c+r*start+h,color);
    }
    void wheel(Wheel w,double t) {
        Vec centre=rig.frame.point({0,0,w.centre});
        double r=w.radius;
        bool stone=w.material==1;
        disk(centre,r,w.width,stone?0x968878:steel,96,t);
        for (int side:{-1,1}) {
            Vec face=centre+Vec{0,0,side*w.width*.5},dz{0,0,side*.001};
            disk(face+dz,r*.936,.001,stone?0xc6b098:ink,96,t);
            disk(face+dz*2,r*.902,.001,stone?0xb79f89:teal,96,t);
            disk(face+dz*3,r*.735,.001,stone?0x796659:enamel,80,t);
            disk(face+dz*5,.075,.005,ink,48,t);
            disk(face+dz*9,.063,.005,brass,36,t);
            for (int j=0;j<36;++j) {
                double a=t+j*tau/36;
                if (j%3==0) {
                    Vec p=face+Vec{std::cos(a),std::sin(a),0}*(r*.812);
                    disk(p+dz*5,.011,.004,ink,8,t);
                    disk(p+dz*8,.007,.004,silver,6,t);
                } else mark(face+dz*4,a,r*.837,r*.87,.0018,silver);
            }
            mark(face+dz*6,t,.077,r*.757,.012,cream);
            mark(face+dz*10,t,r*.87,r*.97,.012,cream);
            for (double a:{-.13,.13}) mark(face+dz*5,t+a,r*.40,r*.71,.002,brass);
            mark(face+dz*5,t+tau*.5,r*.47,r*.72,.026,red);
        }
    }
};
}

Scene MechanicalLab::scene(Style style,double radians) const {
    Bench b{{},style==Style::grid};
    double t=std::remainder(radians,tau);
    // Plank worktop, graduated rail and bolted pillow blocks.
    // Recessed panelling behind the worktop gives the revolving index
    // a quiet background even at grazing camera angles.
    b.box({-2.56,1.1,0},{.08,2.5,5},0x304654);
    for (int i=-5;i<=4;++i)
        b.box({-2.50,1.1,i*.44},{.05,2.5,.038},ink);
    for(double y:{.08,1.0,1.83}) {
        b.box({-2.46,y,0},{.095,.094,5},0x1d303c);
        b.box({-2.41,y+.039,0},{.012,.009,5},brass);
    }
    b.box({0,1.1,1.86},{6,2.6,.10},ink);
    for(int i=-12;i<=12;++i) {
        b.box({i*.24,1.1,1.80},{.234,2.4,.045},0x293f4b+(i%3+1)*0x020202);
        if(i%4==0) b.box({i*.24,1.12,1.74},{.044,2.3,.065},0x152c36);
    }
    for(double y:{.08,1.0,1.83}) {
        b.box({0,y,1.69},{6,.094,.116},0x1d303c);
        b.box({0,y+.039,1.628},{6,.009,.012},brass);
    }
    b.box({0,-.106,0},{10,.1,10},ink);
    for (int i=-14;i<=14;++i)
        b.box({i*.195,-.053,0},{.192,.076,5},0x714833+(i%3+1)*0x060503);
    b.box({0,-.002,0},{.69,.026,1.12},ink);
    b.box({0,.018,0},{.67,.02,1.10},enamel);
    for (int side:{-1,1}) {
        b.box({side*.306,.03,0},{.025,.006,1.06},brass);
        for(int i=-25;i<=25;++i)
            b.box({side*.306,.034,i*.02},{i%5?.012:.025,.002,.003},ink);
    }
    for (auto p:rig.bearings) {
        double z=p.centre;
        b.box({0,.05,z},{.42,.05,.18},steel);
        b.box({0,.217,z},{.146,.29,.08},enamel);
        b.box({0,.208,z},{.054,.265,.105},teal);
        b.box({0,.355,z},{.20,.04,.112},steel);
        for(int sign:{-1,1}) {
            b.box({sign*.154,.087,z},{.039,.024,.039},ink);
            b.box({sign*.154,.102,z},{.027,.008,.027},silver);
        }
        b.disk({0,.42,z},.09,p.width,teal);
        b.disk({0,.42,z},.069,p.width+.007,ink);
        b.disk({0,.42,z},.053,p.width+.014,brass);
    }
    b.disk(rig.frame.origin,rig.radius,rig.length,silver,32,t);
    for (int sign:{-1,1}) {
        double z=sign*.402;
        unsigned color=sign==1?(enabled?brass:steel):(brake?red:steel);
        b.box({0,.17,z},{.104,.28,.066},ink);
        b.box({0,.29,z},{.12,.06,.08},color);
        b.disk({0,.42,z},.103,.074,ink);
        b.disk({0,.42,z},.098,.083,color);
        b.disk({0,.42,z},.076,.099,enamel);
        Vec tip{0,.42,sign*.481};
        b.mark(tip,t,0,.031,.006,ink);
        for (int j=0;j<8;++j) b.mark({0,.42,sign*.453},j*tau/8,.081,.096,.003,cream);
    }
    for(auto w:shaft.parts()) b.wheel(w,t);
    return std::move(b.out);
}
} // namespace clearing
