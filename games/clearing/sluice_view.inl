    void drawSluice(Game &g,Vulkan &renderer) {
        auto &lab=*g.sluice;
        auto &gate=lab.body();
        if(g.dirty) {
            g.frame.geometry=lab.scene(g.style,g.show);
            g.profile.pending.upload+=renderer.upload(g.frame.geometry);
            g.dirty=false;
        }
        Vec focus=g.gearView==3?Vec{0,.34,-.38}:g.gearView==4?Vec{.72,1.32,-.34}:Vec{.08,.87,-.18};
        auto shaft=lab.shaft();
        if(shaft && g.gearView==4) focus={0,1.39,-.72};
        auto f=g.player.forward(),eye=focus-f*(shaft && g.gearView==4?.65*g.distance:g.distance);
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
        if(shaft && lab.showEnergy()) {
            auto &w=shaft->ledger();
            line(358,14,gold,"Input %.2f   Return %.2f J",w.suppliedJ,w.returnedJ);
            line(358,44,ivory,"To rack   %+.3f J",w.rackJ);
            line(358,74,mint,"Spin %.2f   Brake %.2f J",shaft->kinetic(),w.brakeJ);
            line(698,14,gold,"Stops %.2f   Guide %.2f J",w.impactJ+q.stopJ,q.frictionJ);
            line(698,44,ivory,"Flow loss   %.2f J",q.headLossJ);
            line(698,74,mint,"Residual   %+.2e J",shaft->residual()+gate.residual());
        } else if(shaft) {
            line(358,14,gold,"Crank %+.1f Nm    %s",shaft->inputTorque(),shaft->brakeTorque()?"Brake":"Free");
            if(gate.lift()==s.travel) line(358,44,ivory,"%s","At upper stop");
            else line(358,44,ivory,"Lift from rest   %+.2f Nm",shaft->liftThreshold());
            line(358,74,mint,"Input   %+.1f RPM",shaft->speed()*60/(2*std::numbers::pi));
            line(698,14,gold,"Weight %.0f kg   %+.1f L/s",d.counterKg,gate.rate());
            line(698,44,ivory,"Left %.1f L   Right %.1f L",gate.water(0).kg,gate.water(1).kg);
            line(698,74,mint,"Side load   %+.1f N",gate.normal()+0.);
        } else if(lab.showEnergy()) {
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
        caption(14,472,"1 Lift   2 Held   3 Seep   4 Jam   5 Reverse   6 Dry      7 Equal gears   8 Triple   9 Seep + gears",mint);
        caption(14,503,shaft?"Q E Torque -/+ 0.1 Nm    X Release    Z Reverse    F Brake    A D Weight    B Pin    R Swap    G Energy"
                            :"A D Weight -/+ 1 kg    Space 10 / 28 kg    Q E Hand -/+ 20 N    X Release    B Pin    R Swap    G Energy",gold);
        caption(14,534,"P Run/pause    . Step    T Slow    V View    Drag Orbit    W S Zoom    Home Reset    F5 Save    F9 Load    H Hide    Esc Exit",ivory);
    }
