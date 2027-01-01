// The ruler is a reference for free flight. The stack uses a level tray
// with fixed inward-facing planes at the inside edges of its rails.
Scene ImpactLab::scene(Style style,bool overlay) const {
    Bench b{{},style==Style::grid};
    b.wideRoom();
    if(bar) return stockScene(b,*bar,selection,overlay);
    if(rolling()) {
        using Race=examples::RollingRig;
        b.plate(0,.04,0,1.48,.036,.314,.07,ink);
        b.plate(0,.082,0,1.46,.006,.3,.06,brass);
        b.plate(0,.098,0,1.45,.01,.29,.056,enamel);
        for(int i=0;i<2;++i) {
            auto pose=stand->world(100+i);
            auto bounds=*stand->get(100+i).geometry->bounds();
            double w=bounds.hi.x,z=bounds.hi.z,h=-bounds.lo.y;
            unsigned paint=i?0x2daca4:0xf5a541;
            for(double sign:{-1.,1.}) {
                auto p=pose.point({sign*(w-.074),-h*.5,z+.06});
                if(!i) {
                    b.plate(p.x,(p.y+.108)/2,p.z,.044,(p.y-.108)/2,.04,.018,ink);
                    b.plate(p.x,.139,p.z,.075,.031,.057,.025,steel);
                    b.plate(p.x,p.y+.01,p.z,.058,.011,.047,.021,brass);
                }
                b.disk(p,.061,.084,enamel);
            }
            size_t first=b.out.items.size();
            b.plate(0,-h*.5-.006,0,w,h*.5-.006,z,.023,ink);
            b.plate(0,-.006,0,w,.006,z,.023,i && finish!=2?enamel:steel);
            for(double s:{-1.,1.}) {
                for(int j=-2;j<=48;++j) {
                    double x=Race::start+.05*j;
                    double a=j%5?.002:.004,low=j%5?-.033:-.05;
                    auto front=s*(z+.001);
                    b.quad({x-a,low,front},{x+a,low,front},{x+a,-.015,front},{x-a,-.015,front},j%5?cream:paint);
                    if(overlay && (j==0 || j==20 || j==40))
                        b.triangle({x,-.003,front+s*.001},{x-.026,-.056,front+s*.001},{x+.026,-.056,front+s*.001},paint);
                }
                for(double end:{w-.074,-w+.074}) {
                    b.disk({end,-h*.5,s*z},.024,.012,brass,16);
                    b.disk({end,-h*.5,s*(z+.007)},.014,.007,paint,6);
                }
            }
            b.place(first,pose);
        }
    } else if(ramps()) {
        using Track=examples::Runout;
        // The playing surfaces come from the same placed boxes the
        // contact query sees. Keep trim off the centre of each track.
        b.plate(0,.035,0,1.5,.032,.315,.071,ink);
        b.plate(0,.070,0,1.48,.008,.295,.063,brass);
        b.plate(0,Track::floor-.03125,0,1.4375,.03125,.25,.038,enamel);
        for(int tick=-27;tick<=27;++tick)
            b.box({tick*.05,.122,-.251},{.005,tick%5?.013:.03,.002},cream);
        for(double sign:{-1.,1.}) {
            double x=sign*(Track::end+.03125);
            b.plate(x,Track::floor+.15625,0,.03125,.15625,.25,.016,ink);
            b.plate(x,Track::floor+.3125,0,.038,.008,.248,.017,brass);
            for(double y:{.19,.40}) b.disk({x,y,-.252},.015,.009,silver,8);
        }
        for(auto id:{Track::ramp,Track::receiver}) {
            bool high=id==Track::ramp;
            if(!high && !receiver()) continue;
            auto pose=stand->world(id);
            auto panel=*stand->get(id).geometry->bounds();
            double len=-panel.lo.x,z=panel.hi.z;
            // Supports and brass pins on the far side of the running face.
            for(double u:{.095,len-.095}) {
                auto p=pose.point({-u,-.03125,.256});
                b.plate(p.x,(p.y+.075)/2,p.z,.04,(p.y-.075)/2,.036,.016,ink);
                b.plate(p.x,.109,p.z,.068,.034,.055,.016,steel);
                b.disk(p,.062,.080,enamel);
                b.disk(p,.043,.142,brass);
            }
            auto start=b.out.items.size();
            b.plate(-len/2,-.0375,0,len/2,.025,z,.012,high?enamel:ink);
            b.plate(-len/2,-.00625,0,len/2,.00625,z,.012,high?steel:brass);
            for(double s:{-1.,1.}) {
                for(int i=1;i*.05<len;++i) {
                    double x=-i*.05,top=-.016,y=i%2?-.033:-.043,front=s*(z+.001);
                    b.quad({x-.002,y,front},{x+.002,y,front},{x+.002,top,front},{x-.002,top,front},cream);
                }
                for(double u:{.095,len-.095}) {
                    b.disk({-u,-.038,s*z},.017,.01,brass,12);
                    b.disk({-u,-.038,s*(z+.006)},.009,.004,ink,6);
                }
            }
            if(high && overlay) {
                double x=-startCm*.01;
                b.triangle({x,-.006,-z-.009},{x-.028,-.060,-z-.009},{x+.028,-.060,-z-.009},0xffba50);
            }
            b.place(start,pose);
        }
        if(overlay) for(size_t j=0;j+1<trace.size();j+=2) {
            // Sparse centre samples, behind the ball and clear of the face.
            auto p=trace[j]+Vec{0,0,.019};
            if(length(trace[j]-samples[0].pose.origin)>Track::radius)
                b.disk(p,.009,.003,cream,6);
        }
    } else if(columns()) {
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
        auto first=b.out.items.size();
        auto centre=rolling()?Vec{}:body.pose.origin;
        double r=body.size.x;
        bool striker=(rolling() || ramps())?!i:columns()?i%4==3:stack()?i==samples.size()-1:!i || (kit==1 && i==2) || (kit==5 && i==6);
        // Concentric inlays on both poles of a turned shell. All points
        // on its meridians share the collision radius, including the trim.
        unsigned main=striker?0xf5a541:0x2daca4;
        unsigned accent=striker?0xad4b24:enamel;
        if(stack() && !rolling() && overlay && i==selection) accent=cream;
        for(double side:{-1.,1.}) {
            double x=r,z=0;
            auto ring=[&](double a,unsigned color) {
                double u=a==tau/4?0:r*std::cos(a),v=side*r*std::sin(a);
                auto begin=b.out.items.size();
                b.band(centre,x,z,u,v,color,rolling()?32:stack()?(b.grid?20:26):(b.grid?28:40));
                if(rolling()) {
                    // Long ivory hand and short counterweight follow the
                    // actual rigid pose. Keep the whole inlay on the shell.
                    for(unsigned j=0;j<32;++j) {
                        if(j!=7 && j!=8 && j!=23 && j!=24) continue;
                        if(j>8 && a>.90) continue;
                        for(unsigned k=0;k<(u?2u:1u);++k)
                            b.out.items[begin+j*(u?2:1)+k].color=j<9?cream:ink;
                    }
                }
                x=u;z=v;
            };
            for(double a:{.18,.36,.54,.72,.90}) ring(a,main);
            ring(1.01,accent);
            ring(1.09,cream);
            ring(1.23,accent);
            ring(1.40,main);
            ring(tau/4,main);
        }
        if(rolling()) {
            b.place(first,body.pose);
            continue;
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
