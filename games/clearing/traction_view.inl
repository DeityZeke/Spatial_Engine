    void drawTraction(Game &g,Vulkan &renderer) {
        auto &lab=*g.traction;
        if(g.dirty) {
            g.frame.geometry=lab.scene(g.style,g.show);
            g.profile.pending.upload+=renderer.upload(g.frame.geometry);
            g.dirty=false;
        }
        auto f=g.player.forward();
        auto focus=g.gearView>=3?lab.centre(lab.selected()):Vec{0,.75,0};
        auto eye=focus-f*g.distance;
        preview::Camera camera{};
        camera.daylight=.96f;
        camera.lit=true;
        camera.lamp[0]=-.32f;camera.lamp[1]=1.90f;camera.lamp[2]=-1.27f;
        for(int j=0;j<3;++j) {
            camera.forward[j]=float(f[j]);
            camera.eye[j]=float(eye[j]);
        }
        beginHud(renderer.draw(camera,{},{}));
        if(!g.show) return;
        constexpr auto mint=RGB(144,241,213),ivory=RGB(250,244,225),gold=RGB(255,197,111);
        auto line=[&](int x,int y,COLORREF color,const char *fmt,auto...args) {
            char text[144];
            std::snprintf(text,sizeof(text),fmt,args...);
            caption(x,y,text,color,304);
        };
        auto &active=lab.lane(lab.selected());
        auto t=active.settings();
        line(360,14,ivory,"TRACTION   /   %s",lab.name());
        line(360,44,mint,"%s   %.2f s   %.2f kg",g.paused?"Paused":g.contactSlow?"Slow":"Live",
             active.seconds(),active.body().mass());
        line(360,74,gold,"%c   Push %+.0f N   %+.1f Nm",'A'+lab.selected(),t.force,t.torque);
        for(unsigned i=0;i<2;++i) {
            auto &rig=lab.lane(i);
            auto &d=rig.body();
            auto &track=rig.settings();
            bool air=d.y>d.radius || d.vy>0;
            bool skid=!air && std::abs(d.slip())>1e-8;
            int x=i?698:14;
            line(x,14,i?mint:gold,"%c  %s   Grip %.2f / %.2f",'A'+i,
                 air?"Air":skid?"Skid":rig.resting()?"Rest":d.vx?"Roll":"Still",track.grip,track.slide);
            line(x,44,ivory,"%+.2f m/s    %+.1f RPM",d.vx+0.,d.omega*30/std::numbers::pi+0.);
            line(x,74,skid?RGB(255,154,113):ivory,"%s %+.2f m/s   %.2f J",
                 air?"Rim":"Slip",d.slip()+0.,d.kinetic());
        }
        if(GetTickCount64()<g.until) caption(360,106,g.notice,gold);
        caption(14,472,"1 Launch   2 Spin   3 Backspin   4 Drop   5 Wide   6 Drive   7 Limit   8 Balance   9 Rest",mint);
        caption(14,503,"Tab Select    A D Push    Q E Torque    X Clear drives    F Grip    P Run/pause    . Step    T Slow",gold);
        caption(14,534,"V View    Drag Orbit    W S Zoom    Home Reset    F5 Save    F9 Load    H Hide    Esc Exit",ivory);
    }
