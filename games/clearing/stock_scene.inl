// Cut geometry, material IDs and accepted frames come from MovingMaterial.
// The brass scales, stain, end bolts and centre marks add no mass.
Scene stockScene(Bench &b,const examples::MovingFixture &fixture,unsigned selected,bool overlay) {
    using Rig=examples::MovingFixture;
    auto upright=[](Vec p){return Rigid::rotation({1,0,0},-tau/4,p);};
    auto table=[&](Box slab,unsigned tone){
        double half=slab.hi.x;
        double y=slab.hi.y;
        b.plate(0,(y+slab.lo.y)*.5,0,half,(y-slab.lo.y)*.5,half,.103,ink);
        b.plate(0,y-.014,0,half-.017,.004,half-.017,.095,brass);
        b.plate(0,y-.004,0,half-.032,.005,half-.032,.09,tone);
        if(fixture.supported() && y==Rig::floor.hi.y) return;
        // Fixed polar scale under the moving work. The centre stays
        // at the original assembly's balance point even after a cut.
        auto first=b.out.items.size();
        for(double r:{.25,.5,.75,1.,1.25})
            b.band({},r,-.001,r+.003,-.001,0x417375,96);
        b.band({},.973,.0005,.986,.0005,brass,96);
        for(int k=0;k<72;++k) {
            bool major=k%6==0;
            b.mark({0,0,.001},k*tau/72,.99,major?1.075:1.025,major?.007:.003,major?cream:brass);
            if(k%18==0) b.mark({0,0,0},k*tau/72,.025,.96,.002,0x629693);
        }
        // The uncut centre of mass is stationary throughout the trial.
        auto &m=fixture.motion();
        auto a=m.centre(1);
        if(fixture.split()) a=a+(m.centre(2)-a)*(m.mass(2).kg/(m.mass(1).kg+m.mass(2).kg));
        b.place(first,upright({a.x,y+.003,a.z}));
    };
    table(Rig::floor,0x223949);
    if(fixture.supported()) table(Rig::platform,enamel);

    for(unsigned id=1;id<=1+unsigned(fixture.split());++id) {
        auto &part=fixture.stock().part(id);
        auto first=b.out.items.size();
        for(auto [bounds,source]:part.fragments) {
            auto p=(bounds.hi+bounds.lo)*.5,h=(bounds.hi-bounds.lo)*.5;
            auto lo=bounds.lo,hi=bounds.hi;
            if(source==0) {
                // A turned-over bevel at the top and bottom of the beam.
                b.plate(p.x,p.y,p.z,h.x,h.y-.010,h.z,.008,0x03b46732);
                for(double side:{-1.,1.}) {
                    b.plate(p.x,p.y+side*(h.y-.005),p.z,h.x-.004,.005,h.z-.005,.006,0x03d58a49);
                    for(int i=0;i<5;++i) {
                        double y=p.y+(i-2)*.03,z=side*(h.z+.0005);
                        b.quad({lo.x+.01,y,z},{hi.x-.01,y+.007,z},
                               {hi.x-.01,y+.010,z},{lo.x+.01,y+.003,z},0x0398512b);
                    }
                }
                for(double x:{-.553,.497}) if(lo.x<x && hi.x>x) {
                    b.plate(x,p.y,0,.023,h.y+.002,h.z+.003,.008,ink);
                    b.plate(x,p.y,0,.014,h.y+.003,h.z+.004,.006,brass);
                    for(double sign:{-1.,1.}) b.disk({x,p.y,sign*(h.z+.005)},.012,.008,steel,8);
                }
            } else {
                b.plate(p.x,p.y,p.z,h.x,h.y,h.z,.013,steel);
                b.plate(p.x,p.y,p.z,h.x*.58,h.y+.001,h.z+.001,.007,ink);
                for(double z:{-.075,.075}) {
                    auto pin=b.out.items.size();
                    b.disk({},.016,.009,silver,6);
                    b.place(pin,upright({p.x,hi.y,z}));
                }
            }
        }
        double y=Rig::timber.hi.y;
        if(overlay && !fixture.split())
            for(int j=-3;j<=3;++j) {
                double z=.033*j;
                b.quad({-.006,y+.001,z-.011},{.006,y+.001,z-.011},
                       {.006,y+.001,z+.011},{-.006,y+.001,z+.011},cream);
            }
        if(overlay) {
            auto marker=b.out.items.size();
            b.disk({},.062,.004,ink);
            b.disk({0,0,.003},.050,.004,id==1?0x53eed6:0xffb641);
            b.disk({0,0,.007},.030,.005,ink);
            b.disk({0,0,.011},.014,.005,cream);
            if(id==selected+1) b.band({},.067,.002,.075,.002,cream);
            b.place(marker,upright({fixture.motion().mass(id).centre.x,y+.006,0}));
        }
        b.place(first,part.body.pose());
    }
    return std::move(b.out);
}
