Scene PipeLab::scene(Style style,bool overlay) const {
    Bench b{{},style==Style::grid};
    b.wideRoom();
    auto paint=[](Liquid batch) {
        double u=std::clamp((batch.joules/(4180*batch.kg)-12)/53,0.,1.);
        auto fade=[](int low,int high,double t){return unsigned(low+(high-low)*t);};
        return (fade(21,248,u)<<16)|(fade(165,83,u)<<8)|fade(209,33,u);
    };
    b.plate(0,.008,0,1.59,.022,.425,.074,ink);
    b.plate(0,.038,0,1.56,.010,.402,.064,brass);
    b.plate(0,.059,0,1.55,.014,.395,.061,enamel);

    // The pipe is shown in longitudinal section. Only trial 5 shortens the
    // drawing along its length (10 metres fitted to a 2 metre opening).
    constexpr double y=.465;
    auto across=[&](double x,double radius,double width,unsigned color) {
        auto i=b.out.items.size();
        b.disk({},radius,width,color,36);
        b.place(i,Rigid::rotation({0,1,0},tau/4,{x,y,0}));
    };
    double r=line.bore().diameter*.5;
    // Reuse the 128 cell/m shaped castings as pipe supports.
    for(int s:{-1,1}) {
        auto i=b.out.items.size();
        b.bearing({0,y,0});
        b.place(i,Rigid::rotation({0,1,0},tau/4,{s*.59,0,0}));
    }
    for(int s:{-1,1}) {
        // Rear half of the pipe shell. Both sections remain on their
        // supports when the middle sleeve is taken away.
        double end=line.broken()?.125:0.;
        for(int j=0;j<18;++j) {
            auto point=[&](double x,int n){
                double a=tau*n/36;
                return Vec{s*x,y+std::cos(a)*(r+.009),std::sin(a)*(r+.009)};
            };
            b.quad(point(end,j),point(1,j),point(1,j+1),point(end,j+1),j%3?steel:0x7c8b93);
        }
        for(int t:{-1,1})
            b.box({s*(.5+.5*end),y+t*(r+.006),0},{1-end,.013,.016},brass);
        for(double x:{.13,.91,.99}) {
            across(s*x,r+.024,.043,enamel);
            across(s*x,r+.027,.018,brass);
        }
    }
    double x=-1,cap=line.bore().capacityKg();
    auto runs=line.contents();
    // Bound only drawing work if the player reverses hundreds of times.
    size_t stride=(runs.size()+95)/96;
    for(size_t j=0;j<runs.size();j+=stride) {
        Liquid mix{};
        for(auto batch:runs.subspan(j,std::min(stride,runs.size()-j))) mix.add(batch);
        double length=2*mix.kg/cap;
        if(length>.00001) across(x+.5*length,r,length,paint(mix));
        x+=length;
    }
    // A calibrated receiver below the removable sleeve.
    b.plate(0,.082,-.065,.785,.012,.23,.049,steel);
    for(int s:{-1,1}) {
        b.box({s*.767,.169,-.065},{.029,.16,.444},teal);
        b.box({0,.17,s*.214-.065},{1.55,.16,.015},enamel);
        b.box({0,.252,s*.214-.065},{1.54,.009,.023},brass);
    }
    if(collector.kg) {
        double h=collector.kg/600;
        b.box({0,.095+h/2,-.065},{1.5,h,.4},paint(collector));
    }
    // Vertical cutaway cylinders. The regulated trial shows residual stock,
    // while pressure is externally held independent of the indicated level.
    double radius=std::sqrt(.32/tau);
    for(int s:{-1,1}) {
        double cx=s*(1+radius);
        auto &t=line.tank(s>0);
        auto i=b.out.items.size();
        b.disk({0,0,.11},radius+.046,.068,ink,48);
        b.disk({0,0,.15},radius+.038,.023,brass,48);
        b.band({},radius+.02,.16,radius-.015,.245,enamel,48);
        b.disk({0,0,.29},radius-.015,.155,teal,48);
        b.band({},radius-.015,.366,radius+.027,.40,ink,48);
        b.disk({0,0,.43},radius+.028,.064,enamel,48);
        for(int j=0;j<22;++j) {
            auto a=polar(tau*(j+37)/64,radius+.008,y),c=polar(tau*(j+38)/64,radius+.008,y);
            Vec up{0,0,1};
            b.quad(a,c,c+up,a+up,j%4?0x9a5328:0x673722);
        }
        for(double h:{y,1.465}) {
            b.band({},radius+.025,h-.017,radius+.025,h+.017,teal,48);
            b.band({},radius+.025,h+.017,radius-.006,h+.017,brass,48);
            b.band({},radius-.006,h+.017,radius-.006,h-.017,enamel,48);
            b.band({},radius-.006,h-.017,radius+.025,h-.017,ink,48);
        }
        if(t.water.kg>0) {
            double h=t.water.kg/160.;
            b.disk({0,0,y+h*.5},radius-.004,h,paint(t.water),48);
            b.band({},radius-.004,y+h+.001,radius-.013,y+h+.001,cream,48);
        }
        b.place(i,Rigid::rotation({1,0,0},-tau/4,{cx,0,0}));
        for(int side:{-1,1}) {
            double dx=cx+side*(radius+.018);
            b.box({dx,y+.50,0},{.022,1,.033},ink);
            for(int j=1;j<16;++j)
                b.box({dx,y+.0625*j,-.022},{j%4?.027:.061,.006,.013},j%4?steel:cream);
        }
        // The paired handwheels operate a common isolation control.
        auto hub=Vec{s*.837,y+.266,-.109};
        unsigned color=line.opening()?0x25ac97:red;
        across(s*.837,r+.03,.09,ink);
        b.box({hub.x,y+.147,0},{.044,.255,.04},brass);
        b.disk(hub,.035,.071,ink);
        b.band(hub,.093,0,.116,0,color,40);
        b.band(hub,.116,0,.116,.023,color,40);
        b.band(hub,.093,.023,.093,0,ink,40);
        b.band(hub,.116,.023,.093,.023,color,40);
        for(int j=0;j<4;++j) {
            double a=tau*(j+line.opening())/4;
            b.mark(hub,a,.018,.103,.009,color);
            if(!j) b.disk(hub+polar(a,.105,-.016),.016,.04,cream,16);
        }
        b.disk(hub,.024,.078,brass,8);
    }
    // Displacement marks travel one drawn pipe length per actual boreful.
    if(overlay && line.rate()) {
        double sign=line.rate()>0?1:-1;
        double phase=net()/cap;
        for(int j=0;j<8;++j) {
            double u=phase+j*.125;
            auto p=Vec{2*(u-std::floor(u))-1,y,-r-.004};
            if(std::abs(p.x)>.958) continue;
            b.triangle(p+Vec{sign*.036,0,0},p+Vec{-sign*.018,.024,0},
                       p-Vec{sign*.018,.024,0},cream);
        }
    }
    return std::move(b.out);
}
