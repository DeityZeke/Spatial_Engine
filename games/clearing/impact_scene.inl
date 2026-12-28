// The ruler is a reference for free flight. The stack uses a level tray
// with fixed inward-facing planes at the inside edges of its rails.
Scene ImpactLab::scene(Style style,bool overlay) const {
    Bench b{{},style==Style::grid};
    b.wideRoom();
    if(columns()) {
        b.plate(0,.059,0,.88,.047,.28,.065,ink);
        b.plate(0,.108,0,.86,.006,.25,.04,brass);
        b.plate(0,catcher-.015,0,.83,.015,.22,.04,enamel);
        for(int i=0;i<3;++i) {
            double x=spacing*(i-1);
            bool selected=overlay && unsigned(i)==selection/4;
            b.plate(x,.84,.217,.064,.70,.04,.015,ink);
            b.box({x,.845,.175},{.014,1.365,.005},brass);
            for(int j=0;j<27;++j)
                b.box({x,.19+.05*j,.171},{j%5?.042:.083,.003,.002},cream);
            b.plate(x,1.545,.217,.073,.012,.05,.021,brass);
            for(int tier=0;tier<2;++tier) {
                double h=tier?gate:seat;
                auto on=!removed[i+tier*3];
                if(on) {
                    b.plate(x,h-.025,0,.18,.013,.19,.036,ink);
                    b.plate(x,h-.006,0,.18,.006,.19,.033,selected?brass:steel);
                }
                for(double s:{-1.,1.}) {
                    b.plate(x+s*.088,h-.024,.204,.035,.03,.076,.016,steel);
                    b.disk({x+s*.088,h-.024,.13},.017,.013,on?brass:ink,8);
                }
            }
            b.disk({x,.065,-.279},.048,.017,selected?cream:brass);
            b.disk({x,.065,-.292},.039,.012,selected?teal:ink);
            for(int j=0;j<=i;++j)
                b.box({x+(j-i*.5)*.016,.065,-.3},{.007,.036,.005},cream);
        }
    } else if(stack()) {
        double y=floorHeight;
        b.plate(0,y-.092,0,1.03,.057,1.03,.07,ink);
        b.plate(0,y-.036,0,1.018,.009,1.018,.06,brass);
        b.plate(0,y-.016,0,1.,.016,1.,.04,enamel);
        for(double side:{-1.,1.}) {
            for(double end:{-1.,1.}) {
                b.plate(side*.83,.135,end*.83,.11,.114,.11,.05,ink);
                b.plate(side*.83,.035,end*.83,.136,.017,.136,.055,brass);
            }
            for(double extent:{inner,outer}) {
                if(extent==inner && released) continue;
                double d=side*(extent+.012);
                for(auto [height,width,color]:{std::tuple{.065,.13,ink},
                                                std::tuple{.133,.008,brass}}) {
                    b.box({d,y+height,0},{.024,width,2*extent},color);
                    b.box({0,y+height,d},{2*extent+.048,width,.024},color);
                }
            }
            for(int i=-14;i<=14;++i)
                b.box({i*.055,y+.001,side*.91},{.005,.002,i%5?.027:.047},brass);
        }
    } else {
        b.plate(0,.007,0,1.75,.022,.265,.113,ink);
        b.plate(0,.034,0,1.73,.005,.247,.105,brass);
        b.plate(0,.051,0,1.71,.012,.235,.10,enamel);
        for(double side:{-1.,1.}) {
            // The same sloped cell casting as the shaft experiments.
            Vec pivot{1.47*side,.454,0};
            b.bearing(pivot);
            b.disk(pivot,.114,.098,ink);
            b.disk(pivot,.101,.112,brass);
            b.disk(pivot,.087,.120,enamel);
            for(double face:{-1.,1.}) {
                auto hub=pivot+Vec{0,0,face*.062};
                for(int j=0;j<24;++j)
                    b.mark(hub,j*tau/24,j%3?.071:.06,.083,.002,j%3?steel:cream);
                b.disk(hub,.049,.012,ink);
                b.disk(hub,.037,.024,silver,6,tau/12);
                b.disk(hub+Vec{0,0,face*.012},.018,.006,steel,6);
            }
        }
        // Brass caliper scale. Minor divisions 20 mm, majors 100 mm.
        b.plate(0,.258,0,1.47,.051,.052,.022,ink);
        b.plate(0,.310,0,1.43,.006,.056,.018,brass);
        b.plate(0,.210,0,1.43,.004,.054,.018,teal);
        for(double side:{-1.,1.}) for(int i=-65;i<=65;++i) {
            double h=i%5?.025:i%25?.049:.075;
            b.box({i*.02,.303-.5*h,side*.053},{i%5?.002:.005,h,.003},i%5?steel:cream);
        }
    }
    for(unsigned i=0;i<samples.size();++i) {
        auto &body=samples[i];
        auto centre=body.pose.origin;
        double r=body.size.x;
        bool striker=columns()?i%4==3:stack()?i==samples.size()-1:!i || (kit==1 && i==2) || (kit==5 && i==6);
        // Concentric inlays on both poles of a turned shell. All points
        // on its meridians share the collision radius, including the trim.
        unsigned main=striker?0xf5a541:0x2daca4;
        unsigned accent=striker?0xad4b24:enamel;
        if(stack() && overlay && i==selection) accent=cream;
        for(double side:{-1.,1.}) {
            double x=r,z=0;
            auto ring=[&](double a,unsigned color) {
                double u=a==tau/4?0:r*std::cos(a),v=side*r*std::sin(a);
                b.band(centre,x,z,u,v,color,stack()?(b.grid?20:26):(b.grid?28:40));
                x=u;z=v;
            };
            for(double a:{.18,.36,.54,.72,.90}) ring(a,main);
            ring(1.01,accent);
            ring(1.09,cream);
            ring(1.23,accent);
            ring(1.40,main);
            ring(tau/4,main);
        }
        if(!overlay) continue;
        if(i==selection && !stack()) {
            auto tip=centre-Vec{0,r+.012,0};
            for(auto w:{Vec{.026,0,0},Vec{0,0,.026}})
                b.triangle(tip,tip-Vec{0,.033,0}-w,tip-Vec{0,.033,0}+w,cream);
        }
        if(stack()) continue;
        double speed=length(body.velocity);
        if(speed<1e-8) continue;
        auto d=body.velocity*(1/speed);
        // Offset perpendicular to flight, so even a just-touching row
        // shows separate velocity arrows. 20 cm / (m/s).
        Vec up=std::abs(d.y)>.99?Vec{0,0,1}:Vec{0,1,0};
        auto n=cross(d,up);
        n=n*(1/length(n));
        auto p=centre+cross(n,d)*(r+.05);
        auto span=d*(.20*speed),base=p+span*.68;
        for(auto w:{n*.006,cross(n,d)*.006}) {
            b.quad(p-w,p+w,base+w,base-w,striker?brass:0x5de4cd);
            b.triangle(base-w*3,base+w*3,p+span,cream);
        }
    }
    return std::move(b.out);
}
