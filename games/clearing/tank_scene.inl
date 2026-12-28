// A cutaway across the near bank. The masonry, seams and hardware
// illustrate the tank and assembly. Only their owners set the wet volumes.
namespace tankArt {
constexpr Vec along{1,0,0},across{0,0,1},up{0,1,0};
constexpr unsigned iron=0x082e353d,steel=0x0853656e,brass=0xd9983f,oak=0x1077442a;
constexpr double staffWidth=.36;
double verge(int x,int z) {
    double ridge=std::max({0.,z-2.,std::abs(x)-5.});
    return -.58+.1*std::sin(.82*x+.38*z)+.06*std::sin(2.4*z)+
           ridge*(.43+.23*std::sin(x*.54)+.34*noise(x,z,11));
}
void staff(Surface &b,Vec p) {
    // Ivory eighths and brass metres, with cut numerals beside them.
    course(b,p-Vec{staffWidth*.5,.13,0},along,staffWidth,3.26,.09,iron);
    auto bar=[&](double x,double y,double dx,double dy,unsigned tint) {
        auto a=p+Vec{x,y,-.012};
        b.quad(a,a+along*dx,a+along*dx+up*dy,a+up*dy,tint);
    };
    for(int j=0;j<=24;++j) {
        bool full=j%8==0;
        double w=full?.14:j%4==0?.11:j%2==0?.077:.048;
        bar(.16-w,j*.125-(full?.014:.008),w,full?.028:.016,full?0xffbb39:0xfff6d1);
    }
    constexpr unsigned digit[]{0x3f,0x06,0x5b,0x4f};
    for(int j=0;j<4;++j) for(int segment=0;segment<7;++segment) {
        if((digit[j]&(1u<<segment))==0) continue;
        constexpr int x[]{0,1,1,0,0,0,0},y[]{2,1,0,0,0,1,1};
        bool horizontal=segment%3==0;
        bar(-.14+.086*x[segment],j-.094+.084*y[segment],horizontal?.108:.022,
            horizontal?.022:.084,0xffdc89);
    }
}
} // namespace tankArt

Scene tankBanks(Style style) {
    using namespace tankArt;
    Surface b(style);
    b.s.items.reserve(7200);
    auto bank=[](int x,int z) {
        return Vec{x==-15?-65.:x==15?65.:double(x),verge(x,z),z==-12?-65.:z==15?65.:double(z)};
    };
    for(int z=-12;z<15;++z) for(int x=-15;x<15;++x) {
        b.quad(bank(x,z),bank(x+1,z),bank(x+1,z+1),bank(x,z+1),grass(x,z));
        if(z<-4 || (std::abs(x)<4 && z<3)) continue;
        double t=noise(x,z,17),u=noise(x,z,9);
        auto here=bank(x,z)-up*.08;
        if((z>4 || (std::abs(x)>5 && z>0)) && t<.17)
            b.pine(here,2.+3.5*u,u);
        else if(t>.84) b.rock(here,.32+.6*u,u);
        else if(t<.51 && z<6) {
            for(int i=0;i<7;++i) {
                auto v=polar(i*2.4+t,.15);
                b.triangle(here+v,here+v*1.7,here+v*2.1+up*(.29+.16*u),0x027ca741);
            }
        }
    }
    return std::move(b.s);
}

Scene tankWalls(const FloatTank &t,Style style) {
    using namespace tankArt;
    Surface b(style);
    b.s.items.reserve(5800);
    auto [lo,hi]=t.rig.tank();
    auto span=hi-lo;
    // Recess the mortar. Water never leaks through a decorative joint.
    auto liner=lo-Vec{.16,.10,.16};
    auto edge=along*(span.x+.32),end=across*(span.z+.32);
    b.quad(liner,liner+edge,liner+edge+end,liner+end,0x08484540);
    for(int i=1;i<=12;++i)
        course(b,lo+Vec{span.x*i/12,-.38,0},across,
               span.z,.38,span.x/12,i%2?0x088f8469:0x087b7865);
    auto wall=[&](Vec p,Vec axis,int units) {
        auto side=cross(axis,up),q=p+side*.14;
        b.quad(q,q+axis*units,q+axis*units+up*span.y,q+up*span.y,0x08484540);
        for(int j=0;j<6;++j) for(int k=0;k<units*2;) {
            int n=(k==0 && j%2) || k==units*2-1?1:2;
            unsigned tint[]{0x088c897a,0x0876766c,0x089d9381,0x08797974};
            course(b,p+axis*(.5*k)+up*(.5*j),axis,.5*n-.008,.496,.30,
                   tint[int(4*noise(j,k,2))]);
            k+=n;
        }
        course(b,p+up*span.y-side*.03,axis,units,.105,.36,oak);
        for(int j=0;j<units;++j)
            course(b,p+up*(span.y+.103)-side*.055+axis*j,axis,.99,.095,.41,0x10b8783e);
    };
    wall({lo.x,0,hi.z},along,int(span.x));
    for(double x:{lo.x,hi.x+.30}) wall({x,0,lo.z},across,int(span.z));
    // Timber sill, paired bronze collars, and turned caps.
    course(b,lo-Vec{.32,.38,.34},along,span.x+.64,.35,.35,oak);
    course(b,lo-Vec{.32,.105,.361},along,span.x+.64,.098,.37,steel);
    for(double x:{lo.x-.15,hi.x+.15}) for(double z:{lo.z-.13,hi.z+.15}) {
        auto post=[&](double y,double h,double r,unsigned tone) {
            b.log({x,y,z},up*h,along*r,across*r,tone,tone);
        };
        post(-.43,3.72,.23,0x115c3020);
        for(double y:{-.33,2.83,3.20}) {
            post(y,.145,.254,iron);
            post(y+.13,.045,.266,brass);
        }
        post(3.37,.056,.175,steel);
        post(3.424,.08,.12,brass);
    }
    staff(b,lo+Vec{0,0,-.40});
    return std::move(b.s);
}

namespace tankArt {
void timber(Surface &b,Box wood) {
    auto a=wood.lo,d=wood.hi-a;
    // Bevel the five longitudinal timbers. Two wraps bind the ends.
    constexpr unsigned stave[]{0x10c27636,0x10d8954d,0x10ae5b28,0x10e9a255,0x10bf703b};
    for(unsigned i=0;i<5;++i)
        course(b,a+across*(d.z*i/5),along,d.x,d.y,d.z/5,stave[i]);
    for(double s:{.135,.865}) {
        auto p=a+along*(s*d.x);
        course(b,p-Vec{.081,.01,.018},along,.162,d.y+.036,d.z+.036,iron);
        for(double x:{-.08,.067})
            course(b,p+Vec{x,-.013,-.021},along,.013,d.y+.043,d.z+.042,brass);
        for(double y:{.14,.61}) for(double z:{-.018,d.z+.018})
            b.log(p+Vec{0,y,z},across*(z<0?-.022:.022),along*.043,up*.043,steel,brass);
        for(double z:{.12,d.z-.12})
            b.log(p+Vec{0,d.y+.025,z},up*.016,along*.035,across*.035,iron,brass);
        // Recessed eye with an open centre above the wrap.
        auto c=p+Vec{0,d.y+.03,d.z*.5};
        for(int j=0;j<10;++j) {
            auto radial=[](int i){return Vec{0,std::sin(tau*i/20),std::cos(tau*i/20)};};
            auto u=radial(j),v=radial(j+1);
            b.log(c+u*.135,(v-u)*.135,along*.031,(u+v)*.016,steel,iron);
        }
    }
    // Depth marks travel with the timber, distinct from the fixed staff.
    for(int j=1;j<6;++j) {
        auto p=a+Vec{.119,j*.125,-.004};
        auto tick=along*(j%2?.074:.128);
        b.quad(p,p+tick,p+tick+up*.018,p+up*.018,0xffebae);
    }
}

void plate(Surface &b,Box block) {
    auto a=block.lo,d=block.hi-a;
    course(b,a,along,d.x,d.y,d.z,iron);
    for(double s:{.115,.885}) {
        // Copper maker's marks and recessed screw bosses.
        auto p=a+along*(s*d.x);
        course(b,p+Vec{-.032,.02,-.007},along,.064,.085,d.z+.014,0xcf7838);
        for(double z:{.19,.81})
            b.log(p+Vec{0,d.y-.005,z*d.z},up*.007,along*.035,across*.035,iron,steel);
    }
}

void arrow(Surface &b,Vec anchor,double force,unsigned tint) {
    if(std::abs(force)<1.) return;
    auto end=anchor+up*(force*.000018),side=along*.034;
    auto neck=end-up*std::copysign(std::min(.14,std::abs(force)*.000011),force);
    b.quad(anchor-side,anchor+side,neck+side,neck-side,tint);
    b.triangle(neck-side*3.,neck+side*3.,end,tint);
}
} // namespace tankArt

Scene tankFloat(const FloatTank &t,bool forces) {
    using namespace tankArt;
    Surface b;
    b.s.items.reserve(2000);
    const auto &w=t.rig;
    auto [lo,hi]=w.tank();
    double y=w.level();
    if(y>lo.y) {
        // Material 21 lets the water transmit the profile of submerged
        // parts. The waterline and the gauge both use the accepted level.
        constexpr unsigned pool=0x1509748e;
        Vec a{lo.x,y,lo.z},side{hi.x-lo.x,0,0},deep{0,0,hi.z-lo.z};
        b.quad(a,a+side,a+side+deep,a+deep,pool);
        b.quad(lo,lo+side,a+side,a,pool);
        auto lip=up*std::min(.021,y-lo.y);
        b.quad(a-lip,a+side-lip,a+side,a,0x0b94f0ee);
        for(int i=0;i<42;++i) {
            auto p=a+Vec{.08+5.59*noise(i,1,2),.003,.07+3.82*noise(i,2,2)};
            if(std::abs(p.x)<1.8 && std::abs(p.z)<.84) continue;
            auto v=along*(.055+.19*noise(i,9,4));
            b.triangle(p,p+v,p+v*.39+across*.029,0x0b9cdee0);
        }
    }
    Vec tip{lo.x+staffWidth*.50,y,lo.z-.45};
    b.triangle(tip,tip+Vec{.21,.08,0},tip+Vec{.21,-.08,0},0x0b7bffeb);
    const auto &solid=w.stock().solid();
    for(const auto &f:solid.fragments) {
        auto block=solid.body.pose().bounds(f.support);
        if(f.source==0) timber(b,block);
        else plate(b,block);
    }
    if(forces) {
        // Same force scale, diagram slightly raised at the floor so the
        // downward arrowhead stays visible even at maximum ballast.
        Vec origin{0,std::max(.68,w.bottom()+FloatTank::raft.hi.y*.5),FloatTank::raft.lo.z-.10};
        arrow(b,origin-along*.16,w.liftN(),0x0b92ffe7);
        arrow(b,origin+along*.16,-w.kg()*w.gravity,0x0bffbb3a);
    }
    return std::move(b.s);
}
