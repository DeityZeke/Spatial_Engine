Scene SpillLab::scene(Style style,bool overlay) const {
    Bench b{{},style==Style::grid};
    b.wideRoom();
    auto &tank=field.tank();
    double span=field.pitch(),half=span*.5;
    auto centre=[&](unsigned id,double y) {
        return Vec{(int(id%w)-9)*span,y,(int(id/w)-5)*span};
    };
    constexpr unsigned blue=0x1789b8,ice=0x91e9e4,cyan=0x2cbcc9;
    // Bevelled plinth. The near cut exposes the pools in section.
    b.plate(0,.023,0,1.28,.033,.78,.065,ink);
    b.plate(0,.060,0,1.25,.012,.757,.048,brass);
    b.plate(0,.083,0,1.242,.019,.745,.039,enamel);
    for(int s:{-1,1}) {
        b.box({s*1.195,.126,0},{.032,.07,1.42},teal);
        b.box({s*1.195,.164,0},{.032,.008,1.42},brass);
        b.box({0,.119,s*.697},{2.402,.038,.03},ink);
        b.box({0,.139,s*.698},{2.39,.006,.033},brass);
        for(int j=0;j<5;++j)
            b.disk({s*(.14+j*.23),.087,-.748},.01,.008,silver,8);
    }
    for(unsigned i=0;i<w*d;++i) {
        auto &tile=field.tile(i);
        auto p=centre(i,tile.floor);
        unsigned grain=(17*i+i*i/5)%11;
        double thick=tile.floor-.10;
        b.box({p.x,.10+thick*.5-.004,p.z},{span,thick-.008,span},0x726152);
        unsigned color=(i==split?0xb77d44:i==landing?0xc09261:0x998772)+grain*0x020202;
        b.plate(p.x,p.y-.005,p.z,half-.0006,.005,half-.0006,.006,color);
        if(tile.water.kg<=0) continue;
        double y=field.level(i),h=y-p.y;
        unsigned shade=h<.001?0x387d91:h<.012?0x27adbf:h<.04?0x179abd:blue;
        b.box({p.x,y-.5*h,p.z},{span,h,span},shade);
        if(h>.0005 && grain<5) {
            auto glint=Vec{p.x-.02+grain*.008,y+.0003,p.z+.007*(int(grain)-2)};
            b.box(glint,{.022+grain*.008,.0005,.003},grain?cyan:ice);
            if(!grain) b.box(glint+Vec{.023,0,-.01},{.028,.0005,.003},cyan);
        }
    }
    // Retaining walls and two independent shutters on the front ports.
    b.box({0,.331,-half},{5*span,.338,.013},enamel);
    b.box({0,.501,-half},{5*span,.013,.017},brass);
    for(int side:{-1,1}) {
        double x=side*2.5*span;
        b.box({x,.337,3.0*span},{.017,.326,5*span},enamel);
        b.box({x,.501,3.0*span},{.021,.012,5*span},brass);
        for(int sign:{-1,1}) {
            b.box({x,.403,sign*half},{.034,.34,.025},ink);
            b.box({x,.571,sign*half},{.041,.016,.032},brass);
        }
        bool down=closed(side>0);
        double y=down?.378:.577;
        b.box({x,y,0},{.016,.25,span-.006},down?0xad4226:teal);
        for(int j=-2;j<=2;++j) b.box({x,y+j*.045,0},{.021,.013,.115},down?0xd76b3b:0x309b8b);
        b.box({x,y+.136,0},{.047,.019,.149},brass);
        b.disk({x,y+.14,-.079},.017,.013,down?red:cream);
        auto outlet=port(side>0);
        if(!down && field.tile(outlet).water.kg>0) {
            // A falling sheet marks the downhill step between wet supports.
            auto j=side>0?outlet+1:outlet-1;
            double lo=field.level(j),hi=field.level(outlet);
            if(hi>lo && field.tile(j).water.kg)
                b.box({x+side*.008,(lo+hi)*.5,0},{.016,hi-lo,.098},cyan);
        }
    }

    // Cutaway cistern, cylindrical with the same cross-section as the tank.
    auto p=centre(landing,tank.releaseY);
    double r=std::sqrt(2*tank.area/tau),rise=tank.water.kg/(1000*tank.area),lip=tallTank()?.50:.29;
    for(int side:{-1,1}) {
        b.box(p+Vec{side*(r+.032),-.222,.13},{.045,.605,.05},ink);
        b.box(p+Vec{side*(r+.032),-.23,.102},{.018,.46,.009},brass);
    }
    auto first=b.out.items.size();
    b.disk({0,0,.034},r+.023,.047,teal,56);
    b.disk({0,0,.062},r+.027,.017,brass,56);
    for(int i=0;i<36;++i) {
        double a=tau*(i+30)/64;
        auto left=polar(a,r+.004,.07),right=polar(a+tau/64,r+.004,.07);
        Vec h{0,0,lip};
        b.quad(left,right,right+h,left+h,i%4?0x99552c:0x663b28);
        b.quad(left+h,right+h,right*1.07+h,left*1.07+h,brass);
    }
    for(double y:{.085,.07+lip}) {
        b.band({},r+.024,y-.010,r+.024,y+.01,enamel,56);
        b.band({},r+.024,y+.01,r-.002,y+.01,brass,56);
        b.band({},r-.002,y+.01,r-.002,y-.01,teal,56);
    }
    if(rise>0) {
        b.disk({0,0,.071+rise*.5},r-.003,rise,blue,56);
        b.band({},r-.004,.072+rise,0,.072+rise,cyan,56);
    }
    b.disk({0,0,-.004},.073,.056,ink);
    b.disk({0,0,-.034},.089,.012,tank.open?brass:red);
    b.place(first,Rigid::rotation({1,0,0},-tau/4,p));
    // A packet occupies a short segment of the vertical stream. Cutting
    // supply leaves the actual release gap visible all the way to impact.
    for(auto parcel:field.falling()) {
        double y=parcel.height(tank.releaseY);
        auto previous=parcel;
        --previous.age;
        double upper=previous.height(tank.releaseY);
        double width=std::sqrt(parcel.water.kg/(1000*std::max(.02,upper-y)*.7854));
        double radius=std::min(.068,width*.5);
        first=b.out.items.size();
        b.disk({},radius,upper-y+.0001,parcel.age%4?cyan:0x4bd9df,14);
        b.place(first,Rigid::rotation({1,0,0},-tau/4,centre(parcel.target,(y+upper)*.5)));
    }
    if(overlay) for(int j=0;j<=10;++j)
        b.box(p+Vec{r+.036,.07+j*lip/10,0},{j%5?.02:.039,.004,.012},cream);
    return std::move(b.out);
}
