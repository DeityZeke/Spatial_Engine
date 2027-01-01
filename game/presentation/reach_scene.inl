// A flume with the camera-facing wall cut away. Its two impermeable sides
// remain at z = 11 and 13. Masonry, posts and gauges are a visual guide.
constexpr double endX=Reach::length;
constexpr double front=12.-Reach::width/2,back=12.+Reach::width/2;

double hillside(int x,int z) {
    // The low side camera looks across negative z. Continue the meadow
    // under its entire path and keep the ridge behind the flume.
    double rim=std::max({0.,z-18.,std::abs(x-18.)-20.});
    double meadow=.19+.09*std::sin(.54*x+.34*z)+.09*std::cos(.35*z);
    if(z>=int(back)) meadow+=std::clamp(.95*(z-back),0.,2.6);
    return meadow+rim*(.31+.17*std::sin(.43*x+.26*z)+.22*noise(x,z,37));
}
Scene flumeBanks(Style style,bool basin) {
    Surface b(style);
    b.s.items.reserve(11000);
    // Keep foreground low for the profile camera. Taller trees frame each end.
    for(int z=0;z<=31;++z) for(int x=-11;x<=47;++x) {
        if(basin && x>=34 && x<=45 && z>=8 && z<=16) continue;
        if(z<front+2 && z>front-2 && x>=-1 && x<=endX+1) continue;
        double u=noise(x,z,1),v=noise(x,z,6);
        Vec p{double(x),hillside(x,z)-.06,double(z)};
        if((z>16 || (z>=11 && (x<-2 || x>endX+2))) && u<.104)
            b.pine(p,1.9+v*3,v);
        else if(u>.91 && (z>back || z<front-2))
            b.rock(p,.23+(z>back?.64:.34)*v,v);
        else if(u<.23 && z>=3 && z<=18) {
            for(unsigned j=0;j<4;++j) {
                auto d=polar(j*1.6+v,.12);
                b.triangle(p+d,p+d*1.95,p+d*.58+Vec{0,.27+.22*v,0},0x027f9e3e);
            }
            if(v>.66) {
                auto c=p+Vec{0,.38,0};
                for(int i=0;i<5;++i)
                    b.triangle(c,c+polar(i*tau/5,.13)+Vec{0,.08,0},
                               c+polar((i+1)*tau/5,.13)+Vec{0,.08,0},v>.87?0xffbd30:0xffffdf);
            }
        }
    }
    return std::move(b.s);
}

// Extrude a chamfered section along either bank or across a channel end.
void course(Surface &b,Vec p,Vec axis,double extent,double h,double d,unsigned tone) {
    auto side=cross(axis,{0,1,0});
    double c=std::min({.064,h*.3,d*.3});
    Vec profile[]{side*c,side*(d-c),side*d+Vec{0,c,0},side*d+Vec{0,h-c,0},
                  side*(d-c)+Vec{0,h,0},side*c+Vec{0,h,0},{0,h-c,0},{0,c,0}};
    Vec span=axis*extent;
    for(int i=0;i<8;++i) {
        auto a=p+profile[i],q=p+profile[(i+1)%8];
        b.quad(a,q,q+span,a+span,tone);
        if(i>=1 && i<7) {
            b.triangle(p+profile[0],a,q,tone);
            b.triangle(p+span+profile[0],a+span,q+span,tone);
        }
    }
}

Scene flume(const OpenChannel &water,bool closed,Style style,bool basin,bool log=false) {
    const double gateX=basin?endX:Reach::gate;
    Surface b(style);
    b.s.items.reserve(12000);
    // Outer rows stretch to the viewing horizon. The physical bed comes
    // from the same one-metre sections used by the channel solver.
    auto land=[&](int x,int z) {
        double h=hillside(x,z);
        if(basin && x>=35 && x<=43 && z>=10 && z<=14) h=std::min(h,.55);
        return Vec{x==-13?-70.:x==49?105.:double(x),h,z==-2?-55.:z==33?90.:double(z)};
    };
    for(int z=-2;z<33;++z) for(int x=-13;x<49;++x)
        b.quad(land(x,z),land(x+1,z),land(x+1,z+1),land(x,z+1),grass(x,z));
    for(unsigned i=0;i<Reach::length;++i) {
        double x=i,y=water.floor(i);
        b.quad({x,y,front},{x+1,y,front},{x+1,y,back},{x,y,back},0x08716e5d);
    }
    constexpr unsigned iron=0x08373c43,brass=0xcf8b36,oak=0x03572d1d;
    constexpr Vec along{1,0,0},across{0,0,1};
    auto masonry=[&](Vec p,Vec axis,int pieces) {
        // Bond the courses with alternating half stones. Recess the
        // mortar so the gaps between the blocks never show daylight.
        auto side=cross(axis,{0,1,0});
        auto inset=p+side*.09;
        b.quad(inset,inset+axis*(2.*pieces),inset+axis*(2.*pieces)+Vec{0,3.79,0},
               inset+Vec{0,3.79,0},0x08494742);
        for(int row=0;row<4;++row) {
            int i=0;
            while(i<2*pieces) {
                int n=(i==0 && row%2) || i==2*pieces-1?1:2;
                unsigned tone=noise(i,row,2)<.42?0x08898478:0x08787670;
                course(b,p+axis*i+Vec{0,row*.94,0},axis,n-.016,.93,.54,tone);
                i+=n;
            }
        }
        for(int i=0;i<pieces;++i) {
            auto origin=p+axis*(2.*i);
            course(b,origin+Vec{0,3.75,0},axis,1.99,.21,.63,0x08ada08c);
        }
    };
    masonry({0,.04,back},along,18);
    masonry({0,.04,front},across,1);
    if(!basin) masonry({endX+.54,.04,front},across,1);
    else {
        auto [lo,hi]=Tailwater::bounds;
        b.quad(lo,{hi.x,1,lo.z},{hi.x,1,hi.z},{lo.x,1,hi.z},0x08716e5d);
        masonry({lo.x,.04,hi.z},along,3);
        masonry({hi.x+.54,.04,lo.z},across,2);
        // Cutaway at the front of the basin. Close the two shoulders
        // beside the actual two-metre connection, never across its throat.
        for(int k=0;k<4;++k) {
            for(double z:{lo.z,back})
                course(b,{lo.x,.04+.93*k,z},across,1,.92,.38,k%2?0x08756c62:0x08948675);
        }
        for(int i=0;i<3;++i) {
            course(b,{lo.x+2*i,.02,lo.z-.25},along,1.99,.76,.50,0x086e6861);
            course(b,{lo.x+2*i,.78,lo.z-.30},along,1.99,.22,.58,0x08c19e74);
        }
        for(double z:{lo.z,hi.z}) {
            b.log({hi.x+.19,.07,z},{0,3.91,0},{.26,0,0},{0,0,.26},oak);
            for(double y:{.74,3.65,3.94})
                b.log({hi.x+.19,y,z},{0,.12,0},{.28,0,0},{0,0,.28},brass,iron);
        }
        course(b,{hi.x-.23,.76,lo.z-.22},along,.22,3.03,.19,iron);
        for(int i=0;i<12;++i)
            course(b,{hi.x-.23,1.+.25*i,lo.z-.24},along,i%4?.12:.22,.035,.026,i%4?0xffedbd:brass);
    }
    for(int x=0;x<36;x+=2) {
        course(b,{double(x),.02,front-.24},along,1.99,.78,.52,x%4?0x08746b65:0x08695c50);
        course(b,{double(x),.8,front-.31},along,1.99,.2,.58,0x08ad9d86);
    }
    // Graduated black and ivory staffs every quarter metre in depth.
    for(double x:{.27,9.,19.,25.,29.,35.73}) {
        if(log && x>10 && x<35) continue;
        course(b,{x-.082,.71,front-.16},along,.164,3.26,.15,iron);
        if(x==19.) b.log({x,3.96,front-.083},{0,.13,0},{.111,0,0},{0,0,.11},brass,brass);
        for(int j=0;j<=11;++j) {
            double y=1.+j*.25,d=j%4?.048:.092;
            b.quad({x-d,y-.021,front-.17},{x+d,y-.021,front-.17},
                   {x+d,y+.021,front-.17},{x-d,y+.021,front-.17},j%4?0xefe2bd:0xffbd39);
        }
    }
    // Sluice winch, sleeved oak posts and alternating courses of the blade.
    for(double z:{front-.11,back+.08}) {
        b.log({gateX,.1,z},{0,4.25,0},{.172,0,0},{0,0,.172},oak);
        for(double y:{.86,3.8,4.19})
            b.log({gateX,y,z},{0,.11,0},{.189,0,0},{0,0,.189},iron,iron);
        b.log({gateX,4.35,z},{0,.055,0},{.12,0,0},{0,0,.12},brass,brass);
    }
    course(b,{gateX+.13,3.91,front-.49},across,Reach::width+.98,.22,.26,oak);
    b.log({gateX,4.01,front-.49},{0,0,Reach::width+.98},{.08,0,0},{0,.08,0},iron,brass);
    if(closed) {
        for(unsigned i=0;i<14;++i)
            course(b,{gateX+.07,1.+.21*i,front},across,Reach::width,.21,.14,i%2?0x039f5d31:0x03864829);
        for(double z:{front+.25,back-.25})
            course(b,{gateX-.097,1.,z},along,.194,2.98,.11,iron);
    }
    for(double z:{front+.19,back-.19}) {
        b.log({gateX,4.02,z},{0,0,.2},{.22,0,0},{0,.22,0},iron,brass);
        b.log({gateX,4.02,z+.06},{0,0,.08},{.233,0,0},{0,.233,0},brass,brass);
    }
    return std::move(b.s);
}

unsigned thermalTint(double degrees) {
    double warmth=std::clamp((degrees-4.)/36.,0.,1.);
    return 0x050074bc+(unsigned(68*warmth)<<16)+(unsigned(74*warmth)<<8)-unsigned(29*warmth);
}

void driftScene(Surface &b,const DriftLog &log) {
    constexpr unsigned iron=0x08353e49,brass=0xd69a4e;
    constexpr Vec up{0,1,0};
    if(log.boom()) {
        // The screen stands on the negative side of the contact plane.
        double x=DriftLog::face;
        for(int i=0;i<=10;++i) {
            double r=i%10?.018:.047;
            b.log({x-r,1.,front+i*.2},{0,2.5,0},{r,0,0},{0,0,r},iron,brass);
        }
        for(double y:{1.,3.41})
            course(b,{x,y,front-.06},{0,0,1},2.12,.09,.1,brass);
    }
    const auto &pose=log.motion().stock().solid().body.pose();
    const auto [lo,hi]=DriftLog::stock;
    // Follow the accepted material frame, including the submerged portion.
    // Two brass hoops and an asymmetric inlay make rotation easy to read.
    unsigned timber[]={0x03af561e,0x03713d21,0x08536170};
    auto along=pose.x;
    course(b,pose.point(lo),along,hi.x-lo.x,hi.y-lo.y,hi.z-lo.z,timber[log.preset()]);
    for(double x:{-.60,.53})
        course(b,pose.point({x,-.004,lo.z-.004}),along,.07,hi.y+.008,hi.z-lo.z+.008,brass);
    Vec p=pose.point({.35,hi.y,0})+up*.003;
    for(double sign:{-1.,1.}) {
        auto edge=p-along*.17+pose.z*(.102*sign);
        b.quad(p,edge,edge-along*.08,p-along*.08,0xffedaf);
    }
}

Scene flumeWater(const OpenChannel &w,bool closed,std::span<const double> drift,bool arrows,
                 const BasinChannel *basin,const DriftLog *log=nullptr) {
    Surface b;
    b.s.items.reserve(920);
    // Keep the centre sample at the accepted height. Interpolate toward
    // open neighbours only. The closed gate can sustain two distinct heads.
    auto joins=[&](unsigned face) {
        return face>0 && face<Reach::length && (basin || !closed || face!=Reach::gate) &&
               w.depth(face)>.0001 && w.depth(face-1)>.0001;
    };
    for(unsigned i=0;i<Reach::length;++i) {
        if(w.depth(i)<=.0001) continue;
        double h=w.level(i),lo=w.floor(i);
        double heights[]{joins(i)?.5*(h+w.level(i-1)):h,h,joins(i+1)?.5*(h+w.level(i+1)):h};
        unsigned tint=log?0x1509748e:thermalTint(w.temperature(i));
        for(int k=0;k<2;++k) {
            double x=i+k*.5,a=heights[k],q=heights[k+1];
            b.quad({x,a,front},{x+.5,q,front},{x+.5,q,back},{x,a,back},tint);
            for(double z:{front,back}) {
                auto face=[&](double t,double u,unsigned colour){
                    b.quad({x,lo+t*(a-lo),z},{x+.5,lo+t*(q-lo),z},
                           {x+.5,lo+u*(q-lo),z},{x,lo+u*(a-lo),z},log && u<.99?tint:colour);
                };
                face(0,.24,(tint&0xffffff)-0x003432);
                face(.24,.98,(tint&0xffffff)-0x00151e);
                face(.98,1.,0x76e0e7);
            }
        }
        for(unsigned j:{i,i+1}) if(!joins(j)) {
            double x=j;
            b.quad({x,lo,front},{x,h,front},{x,h,back},{x,lo,back},tint);
        }
        if(log && std::abs(i+.5-log->motion().centre(DriftLog::id).x)<1.35) continue;
        double speed=w.velocity(i);
        if(std::abs(speed)>.015) for(int j=0;j<4;++j) {
            double u=std::fmod(drift[i]+noise(i,j,31),1.);
            double z=front+.2+.53*j;
            // Short streaks stay on one linear segment of the surface.
            int k=u>=.5;
            double t=2*u-k;
            auto p=[&](double f,double offset) {
                return Vec{i+.5*(k+f),std::lerp(heights[k],heights[k+1],f)+.016,z+offset};
            };
            double len=.08+.26*std::min(1.,std::abs(speed));
            b.quad(p(std::max(0.,t-len),-.018),p(t,-.018),p(t,.018),
                   p(std::max(0.,t-len),.018),0x9deff2);
        }
        if(!arrows || !joins(i+1)) continue;
        double q=w.discharge(i);
        if(std::abs(q)<.01) continue;
        double sign=q>0?1.:-1.;
        unsigned hue=q>0?0xffd25a:0xff795a;
        double len=.34+.43*std::min(1.,std::abs(q)/2.);
        double y=std::max(h,w.level(i+1))+.15;
        double start=i+1.-sign*len*.5,end=start+sign*len,mid=end-sign*.24;
        b.quad({start,y,11.94},{mid,y,11.94},{mid,y,12.06},{start,y,12.06},hue);
        b.triangle({mid,y,11.77},{end,y,12},{mid,y,12.23},hue);
    }
    if(basin) {
        auto [lo,hi]=Tailwater::bounds;
        double y=basin->pool().level();
        if(y>lo.y+.0001) {
            auto tint=thermalTint(basin->temperature());
            b.quad({lo.x,y,lo.z},{hi.x,y,lo.z},{hi.x,y,hi.z},{lo.x,y,hi.z},tint);
            // Give the exposed front the same depth bands as the reach.
            for(Vec side:{Vec{hi.x-lo.x,0,0},Vec{0,0,hi.z-lo.z}}) {
                auto band=[&](double start,double end,unsigned tone) {
                    auto a=lo+Vec{0,(y-lo.y)*start,0},p=lo+Vec{0,(y-lo.y)*end,0};
                    b.quad(a,a+side,p+side,p,tone);
                };
                band(0,.24,(tint&0xffffff)-0x003432);
                band(.24,.98,(tint&0xffffff)-0x00151e);
                band(.98,1.,0x76e0e7);
            }
            for(int j=0;j<54;++j) {
                auto a=Vec{lo.x+.12+5.48*noise(j,2,3),y+.011,lo.z+.1+3.8*noise(j,2,4)};
                b.triangle(a,a+Vec{.07,0,.035},a+Vec{.07+.27*noise(j,2,5),0,0},0x95e3df);
            }
        }
        auto rate=basin->discharge();
        if(arrows && !closed && std::abs(rate)>.001) {
            // A visible arrow above the cutaway, outside the gate posts.
            auto height=std::max(y,w.level(Reach::length-1))+.16;
            double sign=rate>0?1.:-1.;
            Vec a{endX-sign*.77,height,Tailwater::bounds.lo.z-.43},v{sign,0,0},s{0,.085,0};
            unsigned color=rate>0?0xffd25a:0xff795a;
            b.quad(a-s,a+s,a+s+v,a-s+v,color);
            b.triangle(a+v-s*3,a+v+s*3,a+v*1.54,color);
        }
    }
    if(log) driftScene(b,*log);
    return std::move(b.s);
}
