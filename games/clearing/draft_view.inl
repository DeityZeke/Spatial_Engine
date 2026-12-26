    void drawSite(Game &g,Vulkan &renderer) {
        auto &site=*g.site;
        auto &a=site.air;
        auto &source=site.fire();
        auto probe=site.at(source.position);
        auto burn=planBurn(source.model,probe.oxygen,source.on,source.fuel,a.dt).rate;
        auto f=g.player.forward();
        auto selected=site.target();
        auto centre=(selected.lo+selected.hi)*.5;
        Vec eye=(g.focusFace?centre:Vec{3,site.trial?1.25:1.77,3})-f*g.distance;
        preview::Camera camera{};
        camera.time=float(a.ticks*a.dt);
        camera.daylight=.72f;
        if(site.trial && g.channel==1 && g.show) camera.highlight=1;
        // Negative selects field rendering. Wood carries the soot extinction coefficient.
        camera.hillSmoke=site.wood?-float(FuelCharge::sootExtinction):-1.f;
        auto light=source.position+Vec{0,.61,0};
        for(int i=0;i<3;++i) {
            camera.eye[i]=float(eye[i]);
            camera.forward[i]=float(f[i]);
            camera.fire[i]=float(light[i]);
        }
        camera.burn=float(site.wood?burn.watts/12600.:burn.intensity);
        std::array<float,3456> data{};
        // A six-bit mask per display cell forbids reconstruction across sheets.
        for(auto &sheet:a.sheets) if(auto b=sheet.exposed()) {
            auto &pose=sheet.owner.solid().body.pose();
            int axis=pose.z.x?0:pose.z.y?1:2;
            auto frame=(sheet.shape->lo+sheet.shape->hi)*.5;
            for(double x:{-.25,.25}) for(double y:{-.25,.25}) for(int side:{0,1}) {
                auto centre=frame+pose.x*x+pose.y*y;
                // A partial tile may carry smoke. Only fully covered tiles
                // suppress interpolation through the whole display face.
                Vec half=(pose.x+pose.y)*.25;
                Box face{centre-half,centre+half};
                if(intersection(face,*b)!=face) continue;
                auto p=centre+pose.z*(side?-.25:.25);
                auto &value=data[1728+int(2*p.x)+12*(int(2*p.z)+12*int(2*p.y))];
                value=float(int(value)|(1<<(2*axis+side)));
            }
        }
        for(int y=0;y<12;++y) for(int z=0;z<12;++z) for(int x=0;x<12;++x)
            data[x+12*(z+12*y)]=float(site.at({.5*x+.25,.5*y+.25,.5*z+.25}).smoke);
        g.profile.pending.upload+=renderer.uploadSamples(data,{},true);
        std::vector<DraftSite::Face> faces;
        DraftSite::ApertureFlow cut;
        std::vector<preview::WindTrail> arrows;
        if(site.trial && g.show) {
            faces=site.faces();
            cut=site.selected(faces);
            if(g.flowOverlay) for(auto &tile:cut.tiles) {
                double speed=tile.rate/tile.area;
                if(std::abs(speed)<.005) continue;
                preview::WindTrail arrow{};
                for(int d=0;d<3;++d) arrow.centre[d]=float(tile.centre[d]);
                arrow.normal[tile.axis]=1;
                arrow.speed=float(speed);
                arrows.push_back(arrow);
            }
        }
        beginHud(renderer.draw(camera,{},arrows));
        if(!g.show) return;
        constexpr auto mint=RGB(144,241,213), ivory=RGB(250,244,225), gold=RGB(255,197,111);
        auto label=[&](int x,int y,int size,COLORREF color,const char *fmt,auto...args) {
            char line[160];
            std::snprintf(line,sizeof(line),fmt,args...);
            caption(x,y,line,color,size);
        };
        auto fill=[&](int x,int y,int w,int h,COLORREF col) {
            RECT r{x,y,x+w,y+h};
            auto brush=CreateSolidBrush(col);
            FillRect(dc,&r,brush);
            DeleteObject(brush);
        };
        auto wind=a.wind>0?"Wind  +X":a.wind<0?"Wind  -X":"Still air";
        if(!site.trial) label(16,16,342,mint,"%s   /   %s     %s     %.1f s",site.wood?"WOOD FIRE":"DRAFT",
              g.style==Style::grid?"Grid":"Mesh",g.paused?"Paused":g.keys[VK_SHIFT]?"16x":"Live",a.ticks*a.dt);
        if(site.trial) {
#include "air_lab_hud.inl"
            return;
        }
        if(site.wood) {
            auto &w=*site.wood;
            auto rate=w.charge(w.selected).use(burn.watts);
            label(16,44,342,ivory,"%s  %.2f kW     To air  %.2f kW",
                  !source.fuel?"Spent":source.on?"Fire":"Off",rate.releasedJ*.001,rate.airJ*.001);
            label(16,72,342,gold,"At fire   %.1f C      O2  %.2f%%",probe.degrees,probe.oxygen*100);
            label(16,100,342,ivory,"R  Feed limit  %.1f kg/h       %s",w.rates[w.feed],wind);
            if(!g.profile.active) {
                caption(16,138,"M  Swap wood     /     Added water",mint,342);
                for(unsigned i=0;i<w.parked.size();++i) {
                    auto u=w.remaining(source,i);
                    double grams=(u.fuelKg+u.waterKg)*1000;
                    int y=166+28*i;
                    auto color=i==w.selected?gold:ivory;
                    label(16,y,342,color,"%s   %2.0f%%      %5.1f g",i==w.selected?">":" ",w.moisture[i]*100,grams);
                    fill(214,y+11,126,6,RGB(61,79,77));
                    fill(214,y+11,int(std::round(126*grams/500)),6,color);
                }
                auto used=w.spent(source);
                if(g.channel==0) {
                    label(16,262,342,mint,"FIELD HEAT    /    %.1f kJ stored",a.inventory().joules*.001);
                    if(site.lastHeat) {
                        auto &q=*site.lastHeat;
                        constexpr double kW=.001/AirField::dt;
                        label(16,290,342,ivory,"Out   Top  %+.2f     Sides  %+.2f kW",q.top.total()*kW,q.other.total()*kW);
                    } else caption(16,290,"Awaiting first flow sample",ivory,342);
                    label(16,318,342,gold,"Drying  %.2f kW",rate.dryingJ*.001);
                    label(16,346,342,ivory,"Radiant %.2f     Solid %.2f kW",rate.radiantJ*.001,rate.materialJ*.001);
                } else if(g.channel==1) {
                    auto p=source.position;p.y=1.75;
                    double soot=a.at(p).smoke;
                    label(16,262,342,mint,"SOOT    /    %.2f mg/s",rate.sootKg*1e6);
                    label(16,290,342,ivory,"Stored %.1f     Out %.1f mg",a.inventory().smoke*1000,a.exported.smoke*1000);
                    label(16,318,342,gold,"Over fire at 1.75 m   %.2f mg/m3",soot*1000);
                    label(16,346,342,ivory,"Light through 1 m   %.1f%%",100*FuelCharge::transmission(soot,1));
                } else {
                    label(16,262,342,mint,"O2   %.2f%% of outdoor level",probe.oxygen*100/a.oxygen);
                    label(16,290,342,ivory,"O2 used  %.1f g     Now  %.2f g/s",used.oxygenKg*1000,rate.oxygenKg*1000);
                    label(16,318,342,gold,"Wood burned  %.1f g",used.fuelKg*1000);
                    label(16,346,342,ivory,"Water driven off  %.1f g",used.waterKg*1000);
                }
            }
        } else {
            label(16,44,342,ivory,"Fire  %.1f kW      Fuel  %.2f MJ     %s",burn.watts*.001,source.fuel/1e6,
                  wind);
            label(16,72,342,gold,"At fire   %.1f C      O2  %.2f%%",probe.degrees,probe.oxygen*100);
            label(16,100,342,ivory,"O2   %.2f%% of outdoor level",probe.oxygen*100/a.oxygen);
            if(g.channel==0 && !g.profile.active) {
                label(16,142,342,mint,"FIELD HEAT    /    %.1f kJ stored",a.inventory().joules*.001);
                if(site.lastHeat) {
                    auto &q=*site.lastHeat;
                    constexpr double kW=.001/AirField::dt;
                    label(16,170,342,gold,"Net out   %+.2f kW",q.total()*kW);
                    label(16,198,342,ivory,"Top  %+.2f      Sides  %+.2f kW",q.top.total()*kW,q.other.total()*kW);
                    label(16,226,342,ivory,"Flow  %+.2f      Mixing  %+.2f kW",
                          (q.top.advected+q.other.advected)*kW,(q.top.mixed+q.other.mixed)*kW);
                } else caption(16,170,"Awaiting first flow sample",ivory,342);
            }
        }
        if(!g.profile.active || !g.profile.right) {
            constexpr int x0=772,y0=52,side=19;
            label(766,16,240,mint,"SECTION   /   %s   z = 3.25",g.channel==0?"Heat":g.channel==1?(site.wood?"Soot":"Smoke"):"O2");
            fill(766,44,240,242,RGB(18,31,32));
            auto lerp=[](int x,int y,double t){return int(x+(y-x)*t);};
            for(auto &c:a.cells) {
                if(c.centre.z-c.size*.5>3.25 || c.centre.z+c.size*.5<=3.25) continue;
                auto r=a.read(c);
                double t=std::clamp(g.channel==0?std::sqrt(std::max(0.,r.degrees-12)/130):
                          g.channel==1?std::sqrt(r.smoke*(site.wood?10:4)): (a.oxygen-r.oxygen)/.05,0.,1.);
                auto col=g.channel==1?RGB(lerp(26,232,t),lerp(57,238,t),lerp(74,228,t)):
                         RGB(lerp(30,255,std::min(1.,t*1.6)),lerp(78,177,t),lerp(105,57,t));
                int n=int(side*2*c.size);
                fill(x0+int(c.centre.x*2*side)-n/2,y0+12*side-int(c.centre.y*2*side)-n/2,n-1,n-1,col);
            }
            for(auto &sheet:a.sheets) if(sheet.shape) {
                auto b=*sheet.shape;
                if(b.lo.z>3.25 || b.hi.z<3.25) continue;
                int x=int(std::round(b.lo.x*2*side)),y=int(std::round(b.hi.y*2*side));
                fill(x0+x,y0+12*side-y,std::max(3,int((b.hi.x-b.lo.x)*2*side)),
                    std::max(3,int((b.hi.y-b.lo.y)*2*side)),ivory);
            }
            // Flow direction on each visible patch, including coarse/fine transitions.
            auto pen=CreatePen(PS_SOLID,1,RGB(107,255,224));
            auto old=SelectObject(dc,pen);
            for(auto e:a.links) if(e.b>=0 && e.axis!=2) {
                auto &u=a.cells[e.a],&v=a.cells[e.b];
                auto p=u.size<=v.size?u.centre:v.centre;
                if(p.z-std::min(u.size,v.size)*.5>3.25 || p.z+std::min(u.size,v.size)*.5<=3.25) continue;
                double speed=e.rate/e.area;
                if(std::abs(speed)<.06) continue;
                int x=x0+int(2*side*(e.axis==0?u.centre.x+u.size*.5:p.x));
                int y=y0+12*side-int(2*side*(e.axis==1?u.centre.y+u.size*.5:p.y));
                int l=int(std::clamp(std::abs(speed)*10.,3.,8.))*(speed>0?1:-1);
                int dx=e.axis==0?l:0,dy=e.axis==1?-l:0;
                MoveToEx(dc,x-dx,y-dy,nullptr);LineTo(dc,x+dx,y+dy);
                LineTo(dc,x+dy/2,y-dx/2);MoveToEx(dc,x+dx,y+dy,nullptr);LineTo(dc,x-dy/2,y+dx/2);
            }
            SelectObject(dc,old); DeleteObject(pen);
            label(766,286,240,ivory,"Tab   %s",g.channel==0?"12 to 142 C":g.channel==1?(site.wood?"Soot 0 to 100 mg/m3":"Smoke   0 to 0.25"):"O2   20.9 to 15.9%");
            double lift=std::round(site.lift()*1000)/1000;
            label(766,314,240,mint,"At 3 m   %.3f m3/s  %s",std::abs(lift),lift>0?"up":lift<0?"down":"");
            label(766,342,240,ivory,"%zu cells   %zu tracers",a.cells.size(),a.smoke.size());
            int active=0;
            double peak=12;
            for(auto &s:a.sheets) if(s.shape) {
                ++active;
                auto &body=s.owner.solid().body;
                for(auto &r:body.field().regions) peak=std::max(peak,body.degrees(r.value));
            }
            label(766,370,240,gold,"%d panels     Peak %.2f C",active,peak);
            label(766,398,240,mint,"%zu asleep     %zu merges",a.work.sleeping,a.merges);
        }
        if(site.editing) label(16,438,0,gold,"Face %c   (%d, %d, %d)    %s     J/L  X    I/K  Y    U/O  Z    T  Rotate    Space  Lift / fit    V  Fire here on floor",
            "XYZ"[site.axis],site.cursor[0],site.cursor[1],site.cursor[2],
            site.occupant(site.target())!=-1?"Occupied":site.held<0?"Free":"Holding panel");
        else if(g.until>GetTickCount64()) caption(16,438,g.notice,mint);
        caption(16,472,"0  Clear      1  Wall      2  Courtyard      3  Seal      4  One gap      5  Crossflow      6  Shaft      7  Cap",gold);
        caption(16,500,"C  Edit      F  Fire      G  Wind      B  Reverse      P  Pause      Shift  16x      Drag / arrows  Orbit      W/S  Zoom",ivory);
        caption(16,528,"F5  Save      F9  Load      F3  Profile      Home  Reset view      H  Hide      Esc  Exit",mint);
    }
