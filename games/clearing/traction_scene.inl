// Two independent, straight test tracks. Trim, indicators and drive caps
// are presentation only. The rims and end planes follow DiscRig dimensions.
Scene TractionLab::scene(Style style,bool overlay) const {
    Bench b{{},style==Style::grid};
    b.wideRoom();
    const double span=lane(0).settings().limit;
    b.plate(0,.016,0,span+.16,.025,.32,.075,ink);
    b.plate(0,.048,0,span+.14,.012,.29,.065,brass);
    // Cast uprights extend above each track to form smooth end stops.
    for(double side:{-1.,1.}) {
        double x=side*(span+.052);
        b.plate(x,.640,0,.052,.58,.14,.023,enamel);
        b.plate(x,1.22,0,.067,.018,.156,.028,brass);
        b.plate(x,1.246,0,.052,.009,.14,.02,ink);
        b.box({x,.647,-.14},{.034,1.126,.005},teal);
        for(double y:{.29,.76,1.17}) {
            b.disk({x,y,-.144},.024,.012,ink,20);
            b.disk({x,y,-.152},.016,.018,brass,6);
        }
    }
    for(unsigned i=0;i<2;++i) {
        auto &rig=lane(i);
        auto &d=rig.body();
        auto &t=rig.settings();
        Vec p=centre(i);
        double floor=p.y-d.y;
        unsigned accent=i?0x30c4b5:brass;
        // Recessed brass scale, major divisions 20 cm apart.
        b.plate(0,floor-.065,0,span+.127,.046,.208,.034,enamel);
        b.plate(0,floor-.023,0,span+.115,.005,.195,.032,accent);
        unsigned rail=t.grip==0?0xb6e2ed:t.grip<.1?steel:t.grip<.4?0xa5714c:0x673d29;
        b.plate(0,floor-.009,0,span,.009,.117,.009,rail);
        b.box({0,floor-.064,-.209},{2*span,.067,.004},ink);
        for(int j=-70;j<=70;++j) {
            double h=j%5?.018:j%10?.032:.05;
            b.box({j*.02,floor-.038-h*.5,-.212},{j%5?.002:.005,h,.004},j%5?steel:cream);
        }
        for(double side:{-1.,1.}) {
            double x=side*(span+.065);
            double y=floor-.065;
            b.disk({x,y,-.211},.042,.016,ink);
            b.disk({x,y,-.222},.035,.012,accent);
            for(unsigned n=0;n<=i;++n)
                b.box({x+(n-i*.5)*.016,y,-.23},{.009,.038,.006},ink);
        }
        // Mill stone profile with an asymmetric face index and angled flutes.
        double h=d.width*.5,r=d.radius;
        b.stoneDisc(p,{{},r,d.width,d.density},d.angle,0xbcae9d);
        for(double side:{-1.,1.}) {
            Vec face=p+Vec{0,0,side*(h+.0008)};
            b.band(face,r-.014,0,r-.018,0,ink,64,d.angle);
            for(int j=0;j<16;++j) {
                double a=d.angle+j*tau/16;
                auto at=[&](double radius,double shift) {
                    return face+polar(a,radius)+polar(a+tau/4,shift);
                };
                b.quad(at(.066,-.003),at(.14,.014),at(.14,.021),at(.066,.003),0x675d55);
            }
            b.disk(face,.079,.009,ink,48,d.angle);
            b.disk(face+Vec{0,0,side*.005},.071,.01,accent,48,d.angle);
            b.disk(face+Vec{0,0,side*.01},.055,.012,enamel,32,d.angle);
            b.disk(face+Vec{0,0,side*.018},.031,.018,steel,8,d.angle);
            b.disk(face+Vec{0,0,side*.027},.017,.009,ink,6,d.angle);
            for(int j=0;j<6;++j)
                b.disk(face+polar(d.angle+j*tau/6,.062,side*.011),.005,.008,cream,6,d.angle);
            auto index=face+Vec{0,0,side*.002};
            double a=d.angle+tau*.25;
            b.mark(index,a,.077,.15,.016,ink);
            b.mark(index+Vec{0,0,side*.001},a,.078,.15,.011,accent);
            auto tip=index+polar(a,.152,side*.002);
            b.disk(tip,.010,.003,cream,12,d.angle);
        }
        if(!overlay) continue;
        if(selection==i) {
            auto tip=p+Vec{0,r+.012,-h};
            b.triangle(tip,tip+Vec{-.027,.028,0},tip+Vec{.027,.028,0},cream);
        }
        if(d.y==r && std::abs(d.slip())>1e-8) {
            // Slip at the bottom of the tread, relative to the stationary rail.
            double sign=d.slip()>0?1:-1;
            double len=.060+std::min(.18,std::abs(d.slip())*.18);
            Vec start{d.x,floor-.014,-.219};
            b.box(start+Vec{sign*len*.5,0,0},{len,.015,.004},red);
            auto end=start+Vec{sign*len,0,0};
            b.triangle(end+Vec{sign*.032,0,0},end+Vec{0,.019,0},end-Vec{0,.019,0},0xff8052);
        }
    }
    return std::move(b.out);
}
