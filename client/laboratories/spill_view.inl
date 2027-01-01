    void drawSpill(Game &g,Vulkan &renderer) {
        auto &lab=*g.spill;
        auto &rig=lab.body();
        if(g.dirty) {
            g.frame.geometry=lab.scene(g.style,g.show);
            g.profile.pending.upload+=renderer.upload(g.frame.geometry);
            g.dirty=false;
        }
        auto f=g.player.forward();
        double tankHeight=lab.tallTank()?.68:.56;
        Vec focus=g.gearView==3?Vec{0,.71,.32}:g.gearView==4?Vec{0,.29,-.11}:Vec{0,tankHeight,0};
        preview::Camera camera{};
        auto eye=focus-f*g.distance;
        camera.daylight=1;
        camera.lit=true;
        camera.lamp[0]=-.3f;camera.lamp[1]=1.85f;camera.lamp[2]=-.62f;
        for(int i=0;i<3;++i) {
            camera.forward[i]=float(f[i]);
            camera.eye[i]=float(eye[i]);
        }
        beginHud(renderer.draw(camera,{},{}));
        if(!g.show) return;
        constexpr auto mint=RGB(144,241,213),ivory=RGB(250,244,225),gold=RGB(255,197,111);
        auto line=[&](int x,int y,COLORREF color,const char *fmt,auto...args) {
            char text[144];
            std::snprintf(text,sizeof(text),fmt,args...);
            caption(x,y,text,color,300);
        };
        auto r=lab.measure();
        auto &tank=rig.tank();
        line(14,14,gold,"SPILL LAB   /   %s",lab.name());
        line(14,44,ivory,"%s    %.2f s    %s",g.paused?"Paused":g.contactSlow?"Slow":"Live",
            rig.ticks()*rig.dt,rig.resting()?"Settled":"");
        line(14,74,mint,"Valve %s    Tank %.2f L",tank.open?"open":"shut",tank.water.kg);
        line(362,14,ivory,"Falling %.2f L",r.flight);
        line(362,44,mint,"Tray + link %.2f L",r.upper);
        line(362,74,gold,"Overflow %.2f L",rig.overflow().kg);
        line(698,14,mint,"Left   %.2f L   /   %s",r.left,lab.closed(false)?"Shut":"Open");
        line(698,44,mint,"Right  %.2f L   /   %s",r.right,lab.closed(true)?"Shut":"Open");
        line(698,74,ivory,"Low link %s   Total %.1f L",lab.joined()?"open":"shut",
             r.left+r.right+r.upper+r.flight+tank.water.kg+rig.overflow().kg);
        if(GetTickCount64()<g.until) caption(14,106,g.notice,gold);
        caption(14,472,"1 Split    2 Left    3 Right    4 Hold    5 Small    6 Overflow    Space Valve    A Left gate    D Right gate",mint);
        caption(14,503,"B Low link    F Landing stone    P Run/pause    . Step    T Slow    V View    Drag Orbit    W S Zoom",gold);
        caption(14,534,"Home Reset    F5 Save    F9 Load    H Hide    Esc Menu",ivory);
    }
