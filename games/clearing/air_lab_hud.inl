            auto &pair=*site.trial;
            auto &field=pair.field;
            auto &rack=site.rack();
            constexpr auto pos=RGB(93,244,220),neg=RGB(255,173,82),soft=RGB(178,205,210);
            int target=site.occupant(selected);
            bool occupied=target>=0;
            bool sealed=occupied && !site.travel();
            auto thermal=[](double degrees) {
                double t=std::clamp((degrees-12)/65,0.,1.);
                return RGB(81+174*std::min(1.,t*2),194-95*t,228-177*std::min(1.,t*2));
            };
            char axis="XYZ"[site.axis];
            // Matched source readings. Each column uses its own fuel and oxygen.
            label(16,16,300,mint,"AIR LAB    /    %s    %s    %.1f s",g.style==Style::grid?"Grid":"Mesh",
                  g.paused?"Paused":g.keys[VK_SHIFT]?"16x":"Live",a.ticks*a.dt);
            label(16,44,300,ivory,"Q   View    /    %s    %s",site.experimental()?"Exp.":site.adaptive()?"Series":"Control",
                  site.experimental()?site.extra->name():site.extra?"":"(pair)");
            label(16,72,300,gold,"%s      %s     %.1f kg/h",wind,source.on?"Lit":"Off",rack.rates[rack.feed]);
            label(16,100,300,soft,"Bundle   %.0f%% water     %s",100*rack.moisture[rack.selected],
                  g.flowOverlay?"Arrows on":"Arrows off");
            if(!g.profile.active || g.profile.right) {
                const char *rows[]={"Model","Air C","O2 %","Fire kW","Wood g","Soot mg"};
                const char *names[]={"Series","Control",site.extra && site.extra->setup!=LabAir::Setup::original?site.extra->name():"Exp."};
                for(int i=0;i<6;++i) label(16,140+26*i,82,i?soft:ivory,"%s",rows[i]);
                for(int i=0;i<(site.extra?3:2);++i) {
                    auto &fire=i==2?site.extra->fire():i?a.fires.front():field.burners().front();
                    auto &stock=i==2?site.extra->wood:i?*site.wood:pair.wood;
                    auto r=i==2?site.extra->at(fire.position):i?a.at(fire.position):field.at(fire.position);
                    auto reaction=planBurn(fire.model,r.oxygen,fire.on,fire.fuel,a.dt).rate;
                    auto fuel=stock.remaining(fire,stock.selected);
                    double soot=i==2?site.extra->gas.air().inventory().smoke:(i?a.inventory():field.inventory()).smoke;
                    int x=98+82*i;
                    bool active=int(site.view)==i;
                    auto ink=active?mint:ivory;
                    label(x,140,82,ink,"%s",names[i]);
                    label(x,166,82,ink,"%.1f",r.degrees);
                    label(x,192,82,ink,"%.2f",100*r.oxygen);
                    label(x,218,82,ink,"%.2f",stock.charge(stock.selected).use(reaction.watts).releasedJ*.001);
                    label(x,244,82,ink,"%.1f",(fuel.fuelKg+fuel.waterKg)*1000);
                    label(x,270,82,ink,"%.1f",1000*soot);
                    if(active) fill(x+8,140,58,2,mint);
                }
                label(16,310,300,ivory,"FACE  %c   (%d, %d, %d)     %s",axis,site.cursor[0],site.cursor[1],site.cursor[2],
                      sealed?"Panel":occupied?"Shutter":site.held<0?"Open":"Lifted");
                if(sealed) caption(16,338,"Panel blocks airflow",gold,300);
                else if(!pair.fresh) caption(16,338,"Resume to sample flow",gold,300);
                else if(cut.tiles.empty()) caption(16,338,"No resolved face at this cut",soft,300);
                else {
                    auto band=[&](int y,const char *name,double v,int half=-1) {
                        if(half>=0) {
                            double plus=0,minus=0;
                            int d=site.axis==1?2:1;
                            for(auto &t:cut.tiles) if(int(t.centre[d]>=centre[d])==half)
                                (t.rate>0?plus:minus)+=t.rate;
                            if(plus>=.0005 && minus<=-.0005) {
                                label(16,y,300,ivory,"%s   +%.3f / %.3f m3/s",name,plus,minus);
                                return;
                            }
                        }
                        if(std::abs(v)<.0005) v=0;
                        label(16,y,300,v>0?pos:v<0?neg:soft,"%s      %.3f m3/s     %s%c",name,std::abs(v),
                              v>0?"+":v<0?"-":" ",v?axis:' ');
                    };
                    if(cut.tiles.size()==1 && std::max({cut.tiles[0].span.x,cut.tiles[0].span.y,cut.tiles[0].span.z})>.5)
                        band(338,"Whole face",cut.whole);
                    else {
                        band(338,site.axis==1?"High Z":"Upper",cut.high,1);
                        band(364,site.axis==1?"Low Z":"Lower",cut.low,0);
                        band(390,"Net",cut.high+cut.low);
                    }
                }
            }
            if(!g.profile.active || !g.profile.right) {
                // Cut along X for X/Y faces and Z for Z faces. Display a half-metre
                // sample lattice, without inventing transfers inside coarse cells.
                int u=site.axis==2?2:0,d=2-u;
                double slice=site.cursor[d]+.25;
                const char *names[]={"Heat","Soot","Oxygen","Airflow"};
                const char *scales[]={"12 to 412 C","0-100 mg/m3","20.9 to 15.9%","Speed in section"};
                label(764,16,244,mint,"Tab    %s      %c = %.2f",names[g.channel],"XYZ"[d],slice);
                fill(764,44,244,242,RGB(18,31,32));
                constexpr int x0=772,base=280,scale=38;
                for(int j=0;j<12;++j) for(int i=0;i<12;++i) {
                    Vec p{u?slice:.5*i+.25,.5*j+.25,u?.5*i+.25:slice};
                    auto r=site.at(p);
                    double t=std::clamp(g.channel==0?std::sqrt(std::max(0.,r.degrees-12)/400):
                                g.channel==1?std::sqrt(r.smoke*10):g.channel==2?(a.oxygen-r.oxygen)/.05:0.,0.,1.);
                    auto col=g.channel==1?RGB(26+205*t,57+180*t,74+154*t):
                                         RGB(25+230*std::min(1.,t*1.7),65+111*t,86-29*t);
                    fill(x0+i*19,base-(j+1)*19,18,18,col);
                }
                for(auto &sheet:a.sheets) if(auto exposed=sheet.exposed()) {
                    auto b=*exposed;
                    if(slice<b.lo[d] || slice>=b.hi[d]) continue;
                    fill(x0+int(b.lo[u]*scale),base-int(b.hi.y*scale),std::max(3,int((b.hi[u]-b.lo[u])*scale)),
                         std::max(3,int((b.hi.y-b.lo.y)*scale)),ivory);
                }
                if(g.channel==3 || g.flowOverlay) for(auto &v:faces) {
                    if(v.axis==d || !v.area || v.centre[d]-v.span[d]*.5>slice || v.centre[d]+v.span[d]*.5<=slice) continue;
                    double speed=v.rate/v.area;
                    if(std::abs(speed)<.005) continue;
                    int x=x0+int(scale*v.centre[u]),y=base-int(scale*v.centre.y);
                    int l=int(std::clamp(2.+std::sqrt(std::abs(speed))*5.,3.,8.))*(speed>0?1:-1);
                    int dx=v.axis==u?l:0,dy=v.axis==1?-l:0;
                    auto pen=CreatePen(PS_SOLID,1,speed>0?pos:neg);
                    auto old=SelectObject(dc,pen);
                    MoveToEx(dc,x-dx,y-dy,nullptr);LineTo(dc,x+dx,y+dy);
                    LineTo(dc,x+dy/2,y-dx/2);MoveToEx(dc,x+dx,y+dy,nullptr);LineTo(dc,x-dy/2,y+dx/2);
                    SelectObject(dc,old);DeleteObject(pen);
                }
                int sx=x0+int(scale*centre[u]),sy=base-int(scale*centre.y);
                for(int k:{-1,1})
                    fill(sx+(site.axis==1?18*k:0)-2,sy+(site.axis==1?0:18*k)-2,5,5,gold);
                label(764,286,244,ivory,"%c / Y      %s","XYZ"[u],scales[g.channel]);
                caption(764,314,"+ axis",pos,120);
                caption(884,314,"- axis",neg,124);
                if(site.experimental()) {
                    auto &gas=site.extra->gas;
                    label(764,342,244,soft,"%zu gas   %zu O2 records",gas.air().records(),gas.oxygenRecords());
                } else {
                    auto stats=field.stats();
                    label(764,342,244,soft,"%zu air     %zu soot cells",site.adaptive()?stats.air.cells:a.cells.size(),
                          site.adaptive()?stats.smoke.cells:a.smoke.size());
                }
                label(764,370,244,gold,"All panels     %.1f kJ",site.panelEnergy()*.001);
                if(!pair.fresh) caption(764,398,"Awaiting flow sample",soft,244);
                else {
                    double q=(site.experimental()?site.extra->solids.last().net():site.adaptive()?pair.solids.last().net():pair.controlToAir)/a.dt;
                    label(764,398,244,q>0?mint:ivory,"%s   %.1f W",q>0?"Panels to air":"Air to panels",std::abs(q));
                }
            }
            int slot=occupied?target:site.held;
            if(slot>=0) {
                auto &m=site.panel(slot);
                auto &body=m.solid().body;
                auto regions=body.field().regions;
                auto normal=body.pose().z;
                char side=normal.x?'X':normal.y?'Y':'Z';
                label(324,16,372,mint,"%s %02d   /   %s   %.2f kJ",site.names[site.material(slot)],slot+1,occupied?"Fitted":"Held",m.budget().stored*.001);
                auto spec=a.sheets[slot].material();
                if(sealed && (!g.profile.active || g.profile.right)) label(16,366,300,soft,"%g kg   /   %.2f kJ/K",spec.density/16,spec.density*spec.specificHeat/16000);
                for(int i=0;i<3;++i) {
                    int x=324+124*i;
                    double t=body.degrees(regions[i].value);
                    auto ink=thermal(t);
                    char face[4]={i?'+':'-',side,0};
                    label(x,43,124,ivory,"%s %.*f C",i==1?"Core":face,t<100?3:2,t);
                    fill(x,70,124,4,ink);
                }
            }
            else if(!a.ticks) {
                bool mixed=std::any_of(a.sheets.begin(),a.sheets.end(),[&](auto &sheet){
                    return sheet.material()!=a.sheets.front().material();
                });
                label(324,16,372,mint,"Stock   /   %s",mixed?"Mixed":site.names[site.material(0)]);
            }
            if(pair.fresh) {
                double up=site.lift();
                if(std::abs(up)<.0005) up=0;
                label(324,80,372,up>0?mint:up<0?gold:soft,"Shaft probe   /   Y 3 m    %+.3f m3/s",up);
            }
            if(occupied) {
                int travel=site.travel();
                auto edge=!travel?"Closed":std::abs(travel)==64?"Full":site.axis==1?(travel>0?"-Z":"+Z"):(travel>0?"Low":"High");
                label(324,110,372,gold,"Gap  %.4f m2   %s    [ ] Slide   X Flip",site.opening(),edge);
            }
            if(g.until>GetTickCount64()) caption(368,398,g.notice,mint);
            else if(sealed && a.ticks<1200 && site.editing)
                caption(351,398,"Hold Shift to heat, then Space to lift",ivory);
            else if(g.channel==1) caption(422,398,"Soot tint amplified",ivory);
            else if(site.experimental() && pair.fresh && site.extra->setup==LabAir::Setup::guarded)
                label(324,398,372,mint,"Flow   %zu held    %zu new    %zu ms",
                      site.extra->holds,site.extra->refreshes,site.extra->oldestMs);
            if(site.editing) caption(16,436,"Space  Lift / fit    J/L  X    I/K  Y    U/O  Z    T  Rotate    V  Move fire    E  Focus    Home  Overview",gold,992);
            else caption(16,436,"C   Show editor      Space   Lift / fit      E   Focus face      Home   Overview",gold,992);
            if(g.paused && !a.ticks) caption(16,466,site.extra?
                "COLD SETUP    F7  Airflow mode    Y  All panels    N  Selected panel    C  Edit    P  Start":
                "COLD SETUP     Y  Cycle all panels     N  Cycle selected panel     C  Edit     P  Start",mint,992);
            else caption(16,466,"0 Clear  1 Wall  2 Yard  3 Seal  4 Gap  5 Crossflow  6 Shaft  7 Cap  8 Shutter  9 Capped  C Edit  P + F6 Cold setup",ivory,992);
            caption(16,496,"Q  Compare    A  Arrows    Tab  Section    F  Fire    M  Wood    R  Feed    G  Wind    B  Reverse    P  Pause    Shift  16x",mint,992);
            caption(16,526,"Drag / arrows   Orbit      W/S   Zoom      F5   Save lab      F9   Load lab      F3   Profile      H   Hide      Esc   Exit",ivory,992);
