// A flume with the camera-facing wall cut away. Its two impermeable sides
// remain at z = 11 and 13. Masonry, posts and gauges are a visual guide.
constexpr double endX=Reach::length,gateX=Reach::gate;
constexpr double front=12.-Reach::width/2,back=12.+Reach::width/2;

double hillside(int x,int z) {
    // The low side camera looks across negative z. Continue the meadow
    // under its entire path and keep the ridge behind the flume.
    double rim=std::max({0.,z-18.,std::abs(x-18.)-20.});
    double meadow=.19+.09*std::sin(.54*x+.34*z)+.09*std::cos(.35*z);
    if(z>=int(back)) meadow+=std::clamp(.95*(z-back),0.,2.6);
    return meadow+rim*(.31+.17*std::sin(.43*x+.26*z)+.22*noise(x,z,37));
}
Scene flumeBanks(Style style) {
    Surface b(style);
    b.s.items.reserve(11000);
    // Keep foreground low for the profile camera. Taller trees frame each end.
    for(int z=0;z<=31;++z) for(int x=-11;x<=47;++x) {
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

Scene flume(const Reach &reach,Style style) {
    Surface b(style);
    b.s.items.reserve(12000);
    // Outer rows stretch to the viewing horizon. The physical bed comes
    // from the same one-metre sections used by the channel solver.
    auto land=[](int x,int z) {
        return Vec{x==-13?-70.:x==49?105.:double(x),hillside(x,z),z==-2?-55.:z==33?90.:double(z)};
    };
    for(int z=-2;z<33;++z) for(int x=-13;x<49;++x)
        b.quad(land(x,z),land(x+1,z),land(x+1,z+1),land(x,z+1),grass(x,z));
    for(unsigned i=0;i<Reach::length;++i) {
        double x=i,y=reach.water.floor(i);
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
    for(double x:{0.,endX+.54}) masonry({x,.04,front},across,1);
    for(int x=0;x<36;x+=2) {
        course(b,{double(x),.02,front-.24},along,1.99,.78,.52,x%4?0x08746b65:0x08695c50);
        course(b,{double(x),.8,front-.31},along,1.99,.2,.58,0x08ad9d86);
    }
    // Graduated black and ivory staffs every quarter metre in depth.
    for(double x:{.27,9.,19.,25.,29.,35.73}) {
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
    if(reach.closed()) {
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

Scene flumeWater(const Reach &r,std::span<const double> drift,bool arrows) {
    Surface b;
    const auto &w=r.water;
    b.s.items.reserve(920);
    // Keep the centre sample at the accepted height. Interpolate toward
    // open neighbours only. The closed gate can sustain two distinct heads.
    auto joins=[&](unsigned face) {
        return face>0 && face<Reach::length && (!r.closed() || face!=Reach::gate) &&
               w.depth(face)>.0001 && w.depth(face-1)>.0001;
    };
    for(unsigned i=0;i<Reach::length;++i) {
        if(w.depth(i)<=.0001) continue;
        double h=w.level(i),lo=w.floor(i);
        double heights[]{joins(i)?.5*(h+w.level(i-1)):h,h,joins(i+1)?.5*(h+w.level(i+1)):h};
        double warmth=std::clamp((w.temperature(i)-4.)/36.,0.,1.);
        unsigned tint=0x050074bc+(unsigned(68*warmth)<<16)+(unsigned(74*warmth)<<8)-unsigned(29*warmth);
        for(int k=0;k<2;++k) {
            double x=i+k*.5,a=heights[k],q=heights[k+1];
            b.quad({x,a,front},{x+.5,q,front},{x+.5,q,back},{x,a,back},tint);
            for(double z:{front,back}) {
                auto face=[&](double t,double u,unsigned colour){
                    b.quad({x,lo+t*(a-lo),z},{x+.5,lo+t*(q-lo),z},
                           {x+.5,lo+u*(q-lo),z},{x,lo+u*(a-lo),z},colour);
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
    return std::move(b.s);
}
