    void drawSluice(Game &g,Vulkan &renderer) {
        auto &lab=*g.sluice;
        auto &gate=lab.body();
        if(g.dirty) {
            g.frame.geometry=lab.scene(g.style,g.show);
            g.profile.pending.upload+=renderer.upload(g.frame.geometry);
            g.dirty=false;
        }
        Vec focus=g.gearView==3?Vec{0,.34,-.38}:g.gearView==4?Vec{.72,1.32,-.34}:Vec{.08,.87,-.18};
        auto f=g.player.forward(),eye=focus-f*g.distance;
        preview::Camera camera{};
        camera.lit=true;camera.daylight=.96f;
        camera.lamp[0]=-.51f;camera.lamp[1]=2.09f;camera.lamp[2]=-1.48f;
        for(int i=0;i<3;++i) {camera.forward[i]=float(f[i]);camera.eye[i]=float(eye[i]);}
        beginHud(renderer.draw(camera,{},{}));
        if(!g.show) return;
        constexpr auto mint=RGB(144,241,213),ivory=RGB(250,244,225),gold=RGB(255,197,111);
        auto line=[&](int x,int y,COLORREF color,const char *fmt,auto...args) {
            char text[128];
            std::snprintf(text,sizeof(text),fmt,args...);
            caption(x,y,text,color,306);
        };
        auto &d=gate.drive();
        auto &s=gate.setup();
        auto &q=gate.ledger();
        const char *state=gate.speed()>0?"Rising":gate.speed()<0?"Falling":
            !gate.lift()?"Shut":gate.lift()==s.travel?"Open":gate.lift()==d.stop?"On pin":"Held";
        line(14,14,gold,"SLUICE   /   %s",lab.name());
        line(14,44,ivory,"%s   %.2f s    %s",g.paused?"Paused":g.contactSlow?"Slow":"Live",gate.seconds(),state);
        line(14,74,mint,"Lift %.1f cm    Pin %s",100*gate.lift(),d.stop?"in":"out");
        if(lab.showEnergy()) {
            line(358,14,gold,"Load edits + hand   %+.2f J",q.externalJ);
            line(358,44,ivory,"Guide loss   %.3f J",q.frictionJ);
            line(358,74,mint,"Stop loss   %.3f J",q.stopJ);
            line(698,14,gold,"Flow loss   %.2f J",q.headLossJ);
            line(698,44,ivory,"Energy   %.2f J",gate.energy());
            line(698,74,mint,"Residual   %+.2e J",gate.residual());
        } else {
            line(358,14,gold,"Left %.1f L   Right %.1f L",gate.water(0).kg,gate.water(1).kg);
            line(358,44,ivory,"%s   %.2f L/s",gate.rate()>0?"To right":gate.rate()<0?"To left":"Still",std::abs(gate.rate()));
            line(358,74,mint,"Side load   %+.1f N",gate.normal()+0.);
            line(698,14,gold,"Weight %.0f kg    Hand %+.0f N",d.counterKg,d.force);
            line(698,44,ivory,"Lift force   %+.1f N",gate.thrust()+0.);
            line(698,74,mint,"Static grip   %.1f N",s.grip*std::abs(gate.normal()));
        }
        if(GetTickCount64()<g.until) caption(14,106,g.notice,gold);
        caption(14,472,"1 Lift   2 Held   3 Seep   4 Jam   5 Reverse   6 Dry     Space 10 / 28 kg    B Pin    R Swap tanks    G Energy",mint);
        caption(14,503,"A D Weight -/+ 1 kg    Q E Hand -/+ 20 N    X Clear hand    P Run/pause    . Step    T Slow    V View",gold);
        caption(14,534,"Drag Orbit    W S Zoom    Home Reset    F5 Save    F9 Load    H Hide    Esc Exit",ivory);
    }
