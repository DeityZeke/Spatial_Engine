// The pivot and pin trajectories are physical. Journal caps, slotted
// crossheads and stacked weights illustrate the ideal joints and loads.
Scene LeverLab::scene(Style style,bool overlay) const {
    Bench b{{},style==Style::grid};
    b.wideRoom();
    const auto &bar=rig.beam();
    auto a=rig.state().angle;
    auto upright=[&](size_t start,Vec origin) {
        b.place(start,Rigid::rotation({1,0,0},-tau/4,origin));
    };
    auto bolt=[&](Vec p,double r) {
        b.disk(p,r,.009,ink,16);
        b.disk(p-Vec{0,0,.008},r*.71,.014,silver,6);
    };

    double mid=bar.centre(),half=(bar.right+bar.left)*.5;
    b.plate(mid,.013,0,half+.325,.026,.37,.07,ink);
    b.plate(mid,.046,0,half+.31,.01,.36,.065,brass);
    b.plate(mid,.067,0,half+.288,.013,.345,.05,enamel);
    // Flared iron standard sits behind the timber arm.
    auto stand=b.out.items.size();
    b.disk({0,0,.095},.177,.03,ink,40);
    b.band({},.162,.108,.108,.181,teal,40);
    b.disk({0,0,.18},.114,.02,brass,40);
    b.band({},.098,.185,.061,.836,enamel,40);
    b.disk({0,0,.825},.084,.025,brass,40);
    b.disk({0,0,.873},.078,.08,steel,40);
    upright(stand,{0,0,.139});
    b.disk(pivot+Vec{0,0,.139},.119,.15,teal,48);
    b.disk(pivot,.049,.38,steel,40);

    auto beamStart=b.out.items.size();
    b.plate(mid,0,0,half,bar.height/2,bar.depth/2,.006,0x8d492c);
    for(int j=0;j<10;++j) {
        double h=bar.height/10;
        double y=(j-4.5)*h;
        b.mark({mid,y,-bar.depth/2-.0005},0,-half+.006,half-.006,(h-.0003)*.5,
               0xb26635+unsigned((j*7)%9)*0x030201);
    }
    // Marks every 10 cm help compare the lever arms.
    for(int j=-10;j<=10;++j) {
        double x=.1*j;
        if(x<=-bar.left+.05 || x>=bar.right-.05) continue;
        b.mark({x,.024,-.052},tau*.25,-.012,.012,.003,cream);
    }
    // Only the timber and its markings rotate about the hinge.
    b.place(beamStart,Rigid::rotation({0,0,1},a,pivot));

    // Stationary dial with stops marked in red. Its needle follows the arm.
    auto dial=pivot-Vec{0,0,.084};
    b.disk(dial,.171,.03,ink,64);
    b.disk(dial-Vec{0,0,.018},.163,.012,brass,64);
    b.disk(dial-Vec{0,0,.025},.155,.008,enamel,64);
    auto scale=dial-Vec{0,0,.03};
    for(int j=-15;j<=15;++j) {
        double t=tau*.25+j*bar.limit/15;
        b.mark(scale,t,j%5?.127:.109,.148,j%5?.0014:.003,
               std::abs(j)==15?red:j%5?silver:cream);
    }
    auto needle=dial-Vec{0,0,.039};
    b.mark(needle,a+tau*.25,.029,.134,.008,brass);
    auto top=needle+polar(a+tau*.25,.149);
    b.triangle(top,top+polar(a,.012)-polar(a+tau*.25,.027),
               top-polar(a,.012)-polar(a+tau*.25,.027),cream);
    b.disk(needle,.057,.012,ink);
    b.disk(needle-Vec{0,0,.01},.046,.016,teal,24,a);
    b.disk(needle-Vec{0,0,.022},.029,.013,brass,6,a);
    for(int j:{-1,1}) bolt(scale+Vec{j*.097,-.064,0},.013);

    for(unsigned i=0;i<2;++i) {
        auto p=pin(i);
        double arm=i?bar.right:bar.left;
        double x=(i?1:-1)*arm*(1+std::cos(bar.limit))*.5;
        double travel=arm*std::sin(bar.limit);
        double mass=i?rig.loads().right:rig.loads().left;
        unsigned accent=i?0x36b5ab:brass;
        constexpr double z=-.17;
        for(double s:{-1.,1.}) {
            // Round guide rods, with upper and lower collars at real stops.
            double rod=x+s*.142;
            auto start=b.out.items.size();
            double height=pivot.y+travel+.117;
            b.disk({0,0,height*.5},.015,height,silver,16);
            b.disk({0,0,.098},.044,.036,ink);
            b.band({},.038,.116,.023,.152,teal,20);
            for(double end:{-1.,1.}) {
                double collar=pivot.y+end*(travel+.088);
                b.disk({0,0,collar},.033,.05,enamel,20);
                b.disk({0,0,collar},.034,.012,brass,20);
            }
            b.disk({0,0,p.y},.028,.126,teal,24);
            for(double end:{-1.,1.}) b.disk({0,0,p.y+end*.05},.029,.012,accent,24);
            upright(start,{rod,0,z});
        }
        b.plate(x,pivot.y+travel+.122,z,.177,.012,.054,.018,ink);
        b.plate(x,pivot.y+travel+.14,z,.167,.006,.048,.014,accent);
        // The pin travels across the open slot. Its centre is attached
        // to the rotating beam, while the carriage only translates.
        for(double side:{-1.,1.}) {
            b.plate(x,p.y+side*.038,z,.136,.012,.029,.009,steel);
            b.plate(x+.106*side,p.y,z,.013,.026,.029,.006,steel);
            bolt({x+.106*side,p.y,z-.032},.01);
        }
        b.disk(p,.053,.108,enamel,32,a);
        b.disk(p-Vec{0,0,.118},.026,.205,brass,24,a);
        auto end=p-Vec{0,0,.225};
        b.disk(end,.032,.012,ink,24,a);
        b.disk(end-Vec{0,0,.011},.025,.012,accent,24,a);
        b.disk(end-Vec{0,0,.022},.012,.013,silver,6,a);

        auto start=b.out.items.size();
        b.disk({0,0,-.072},.022,.064,steel,20);
        b.band({},.108,-.103,.037,-.079,accent,32);
        if(water) {
            auto &tank=water->tank(i);
            double h=tank.level(),r=std::sqrt(2*tank.area/tau);
            for(double ring:{-.284,-.11}) {
                b.band({},.104,ring-.008,.104,ring+.008,enamel,36);
                b.band({},.104,ring+.008,r,ring+.008,accent,36);
            }
            for(int j=0;j<18;++j) {
                auto u=polar(tau*(j+27)/48,r+.003,-.284);
                auto v=polar(tau*(j+28)/48,r+.003,-.284);
                b.quad(u,v,v+Vec{0,0,.174},u+Vec{0,0,.174},j%3?steel:ink);
            }
            for(int side:{-1,1}) b.disk({side*.095,0,-.197},.006,.171,accent,12);
            b.disk({0,0,-.29},.102,.012,brass,36);
            // Keep the inlet visible when the bowl is empty.
            b.disk({0,0,-.284},.020,.002,ink,24);
            if(h>1e-7) {
                b.disk({0,0,-.284+h/2},r,h,0x1989cb,40);
                b.band({},r,-.284+h+.0003,0,-.284+h+.0003,0x51dbc9,40);
            }
            double hose=p.y-.284-.20;
            b.disk({0,0,-.289-hose/2},.022,hose-.010,0x186775,20);
            b.disk({0,0,-.32},.031,.05,brass,24);
            b.disk({0,0,-.284-hose},.031,.063,brass,24);
            upright(start,{x,p.y,z});
            if(!i) {
                auto begin=b.out.items.size();
                b.disk({},.022,2*std::abs(x),teal,24);
                b.disk({},.048,.12,brass,24);
                b.place(begin,Rigid::rotation({0,1,0},tau/4,{0,.20,z}));
                auto centre=Vec{0,.20,z-.05};
                b.disk(centre,.04,.035,ink);
                b.mark(centre-Vec{0,0,.019},water->opening()?0:tau*.25,-.087,.087,.014,
                       water->opening()?0x35cfa9:red);
                b.disk(centre,.014,.047,silver,6);
                if(overlay && water->rate()) {
                    double dir=water->rate()>0?1:-1;
                    for(double pos:{-.46,-.28,.28,.46}) {
                        Vec m{pos,.20,z-.023};
                        b.triangle(m+Vec{dir*.027,0,0},m+Vec{-dir*.016,.016,0},m-Vec{dir*.016,.016,0},cream);
                    }
                }
            }
            continue;
        }
        double bottom=-.104-.01*mass;
        b.disk({0,0,-.104-.005*mass},.108,.01*mass,ink,32);
        for(int j=0;j<int(mass);++j) {
            double low=-.114-j*.01;
            b.band({},.109,low+.001,.109,low+.009,j%5?steel:accent,32);
        }
        b.disk({0,0,bottom-.006},.111,.012,enamel,32);
        b.disk({0,0,bottom-.015},.092,.006,accent,32);
        upright(start,{x,p.y,z});
        if(overlay && selection==i) {
            auto tip=Vec{x,p.y+.061,z-.062};
            b.triangle(tip,tip+Vec{-.022,.028,0},tip+Vec{.022,.028,0},cream);
        }
    }
    return std::move(b.out);
}
