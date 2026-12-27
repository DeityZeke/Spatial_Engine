    void drawPipe(Game &g,Vulkan &renderer) {
        auto &lab=*g.pipeLab;
        auto &line=lab.body();
        if(g.dirty) {
            g.frame.geometry=lab.scene(g.style,g.show);
            g.profile.pending.upload+=renderer.upload(g.frame.geometry);
            g.dirty=false;
        }
        Vec focus=g.gearView==3?Vec{0,.47,0}:g.gearView==4?Vec{.95,.67,0}:Vec{0,.78,0};
        auto forward=g.player.forward(),eye=focus-forward*g.distance;
        preview::Camera camera{};
        camera.lit=true;camera.daylight=.96f;
        camera.lamp[0]=-.42f;camera.lamp[1]=1.92f;camera.lamp[2]=-1.25f;
        for(int i=0;i<3;++i) {camera.forward[i]=float(forward[i]);camera.eye[i]=float(eye[i]);}
        beginHud(renderer.draw(camera,{},{}));
        if(!g.show) return;
        constexpr auto mint=RGB(144,241,213),ivory=RGB(250,244,225),gold=RGB(255,197,111);
        auto label=[&](int x,int y,COLORREF color,const char *fmt,auto...args) {
            char text[128];
            std::snprintf(text,sizeof(text),fmt,args...);
            caption(x,y,text,color,306);
        };
        label(14,14,gold,"PIPE LAB   /   %s",lab.name());
        label(14,44,ivory,"%s   %.2f s    Valve %.0f%%",g.paused?"Paused":g.contactSlow?"Slow":"Live",line.seconds(),100*line.opening());
        label(14,74,mint,"Bias %+.2f m    Head %+.2f m",line.pressureHead(),line.head()+0.);
        label(358,14,ivory,"%.0f m x %.0f mm    %.2f L",line.bore().length,line.bore().diameter*1000,line.inventory().kg);
        label(358,44,gold,"%s    %.2f L/s",line.broken()?"Broken":!line.opening()?"Isolated":line.rate()>0?"To right":line.rate()<0?"To left":"Still",std::abs(line.rate()));
        label(358,74,mint,"Net %+.1f  /  Total %.1f L",lab.net(),lab.moved());
        for(unsigned i=0;i<2;++i) {
            auto t=line.tank(i).water;
            if(t.kg) label(698,14+30*i,ivory,"%s   %.2f L    %.1f C",i?"Right":"Left",t.kg,t.joules/(4180*t.kg));
            else label(698,14+30*i,ivory,"%s   Empty",i?"Right":"Left");
        }
        label(698,74,mint,"Tray %.2f L   Cold / hot",lab.spill().kg);
        if(GetTickCount64()<g.until) caption(14,106,g.notice,gold);
        caption(14,472,"1 Balance    2 Pulse    3 Regulated    4 Pressure    5 Isolated    Space Valve    F Throttle    B Break",mint);
        caption(14,503,"A / D Drive left / right    X Clear bias    P Run/pause    . Step    T Slow    V View    Drag Orbit    W S Zoom",gold);
        caption(14,534,"Home Reset    F5 Save    F9 Load    H Hide    Esc Exit",ivory);
    }
