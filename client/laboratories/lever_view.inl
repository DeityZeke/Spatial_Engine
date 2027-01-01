    void drawLever(Game &g,Vulkan &renderer) {
        auto &lab=*g.lever;
        if(g.dirty) {
            g.frame.geometry=lab.scene(g.style,g.show);
            g.profile.pending.upload+=renderer.upload(g.frame.geometry);
            g.dirty=false;
        }
        auto &rig=lab.body();
        auto &t=rig.loads();
        auto &bar=rig.beam();
        auto s=rig.state();
        auto f=g.player.forward();
        Vec focus{bar.centre(),.85,-.05};
        if(g.gearView==3) focus=lab.pin(lab.selected())-Vec{0,.052,.15};
        if(g.gearView==4) focus=lab.pivot;
        auto eye=focus-f*g.distance;
        preview::Camera camera{};
        camera.daylight=.96f;
        camera.lit=true;
        camera.lamp[0]=-.28f;camera.lamp[1]=1.92f;camera.lamp[2]=-1.26f;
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
            caption(x,y,text,color,304);
        };
        constexpr double deg=180/std::numbers::pi;
        line(360,14,ivory,"LEVER LAB   /   %s",lab.name());
        line(360,44,mint,"%s  %.2f s   %s",g.paused?"Paused":g.contactSlow?"Slow":"Live",
            s.time,std::abs(s.angle)==bar.limit?"At stop":lab.resting()?"Balanced":"");
        line(360,74,gold,"Angle %+.1f deg    %+.2f rad/s",s.angle*deg+0.,s.omega+0.);
        if(lab.showEnergy()) {
            line(14,14,gold,"Kinetic   %.3f J",rig.kinetic());
            line(14,44,ivory,"Potential   %+.3f J",lab.potential()+0.);
            if(lab.line()) line(14,74,mint,"Flow loss   %.3f J",lab.hydraulicLoss());
            else line(14,74,mint,"Load edits   %+.3f J",lab.exchange()+0.);
            line(698,14,gold,"Drive work   %+.3f J",lab.work()+0.);
            line(698,44,ivory,"Stop loss    %.3f J",lab.loss());
            line(698,74,mint,"Residual   %+.2e J",lab.residual()+0.);
        } else if(lab.line()) {
            auto &water=*lab.line();
            for(unsigned i:{0,1}) {
                auto x=i?698:14;
                line(x,14,i?mint:gold,"%s   %.3f L   %.2f kg",i?"Right":"Left",water.tank(i).water.kg,i?t.right:t.left);
                if(water.tank(i).water.kg<.0005) line(x,44,ivory,"%s","Empty");
                else line(x,44,ivory,"Surface %.3f m",lab.pin(i).y-.284+water.tank(i).level());
            }
            line(14,74,mint,"%s   %s %.2f L/s",water.opening()?"Open":"Shut",
                water.rate()>0?"Right":water.rate()<0?"Left":"Flow",std::abs(water.rate()));
            line(698,74,ivory,"Axle %+.0f   Drive %+.2f Nm",t.torque,rig.drive()+0.);
        } else {
            for(unsigned i=0;i<2;++i) {
                int x=i?698:14;
                line(x,14,i?mint:gold,"%s%s   %.1f kg   %.2f m arm",
                     i?"Right":"Left",lab.selected()==i?" *":"",i?t.right:t.left,i?bar.right:bar.left);
                if(lab.hasSample())
                    line(x,44,ivory,"Rise %+.3f m   Pin %+.1f N",lab.pin(i).y-lab.pivot.y+0.,
                         i?lab.sample().rightSupport:lab.sample().leftSupport);
                else
                    line(x,44,ivory,"Rise %+.3f m   . Sample",lab.pin(i).y-lab.pivot.y+0.);
            }
            line(14,74,ivory,"Beam %.2f kg   Axle %+.0f Nm",bar.mass(),t.torque+0.);
            line(698,74,ivory,"Turning moment %+.2f Nm",rig.drive()+0.);
        }
        if(GetTickCount64()<g.until) caption(360,106,g.notice,gold);
        caption(14,472,"1 Lift   2 Level   3 Long arm   4 Balance   5 Stops   6 Drive   7 Launch   8 Tilt   9 Held   0 Water",mint);
        if(lab.line()) caption(14,503,"Space Valve    A / D Tip left / right    Q E Torque    X Clear torque    G Energy    Tab Follow",gold);
        else caption(14,503,"Tab Select   A D -/+ 1 kg   J L -/+ 0.1 kg   R Swap   Q E Torque   X Clear torque   G Energy",gold);
        caption(14,534,"P Run/pause    . Step    T Slow    V View    Drag Orbit    W S Zoom    Home Reset    F5 Save    F9 Load    H Hide    Esc Menu",ivory);
    }
