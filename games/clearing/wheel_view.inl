    void drawWheel(Game &g,Vulkan &renderer) {
        auto &lab=*g.wheel;
        auto &w=lab.body();
        auto &gate=w.gate();
        if(g.dirty) {
            g.frame.geometry=lab.scene(g.style,g.show);
            g.profile.pending.upload+=renderer.upload(g.frame.geometry);
            g.dirty=false;
        }
        auto f=g.player.forward();
        Vec focus=g.gearView==3?Vec{-.30,.32,-.22}:g.gearView==4?Vec{-.22,.61,-.34}:Vec{0,.574,0};
        auto eye=focus-f*g.distance;
        preview::Camera camera{};
        camera.lit=true;camera.daylight=.96f;
        camera.lamp[0]=-.76f;camera.lamp[1]=1.91f;camera.lamp[2]=-1.6f;
        for(int i=0;i<3;++i) {camera.forward[i]=float(f[i]);camera.eye[i]=float(eye[i]);}
        beginHud(renderer.draw(camera,{},{}));
        if(!g.show) return;
        constexpr auto mint=RGB(144,241,213),ivory=RGB(250,244,225),gold=RGB(255,197,111);
        auto line=[&](int x,int y,COLORREF color,const char *fmt,auto...args) {
            char text[128];
            std::snprintf(text,sizeof(text),fmt,args...);
            caption(x,y,text,color,306);
        };
        auto &q=lab.step();
        line(14,14,gold,"WHEEL   /   %s",lab.name());
        line(14,44,ivory,"%s  %.2f s   %+.1f RPM",g.paused?"Paused":g.contactSlow?"Slow":"Live",
             gate.seconds(),w.speed()*30/std::numbers::pi+0.);
        line(14,74,mint,"Gap %.1f cm   %+.1f L/s",100*gate.lift(),gate.rate());
        if(lab.showEnergy()) {
            line(358,14,gold,"Water drop   %.2f J",gate.ledger().headLossJ);
            line(358,44,ivory,"To shaft   %+.2f J",w.shaftWork());
            line(358,74,mint,"Flow loss   %.2f J",w.flowLoss());
            line(698,14,gold,"Spin %.2f   Loss %.2f J",w.kinetic(),w.mechanicalLoss()+gate.ledger().frictionJ+gate.ledger().stopJ);
            line(698,44,ivory,"%s   %+.2f J",w.linked()?"To rack":"To load",w.delivery());
            line(698,74,mint,"Error   %.2e J",w.residual());
        } else {
            line(358,14,gold,"Left %.0f L   Right %.0f L",gate.water(0).kg,gate.water(1).kg);
            line(358,44,ivory,"Head   %+.3f m",gate.level(0)-gate.level(1));
            line(358,74,mint,"Jet torque   %+.2f Nm",q.torque);
            line(698,14,gold,"%s %.0f %s   %s",w.linked()?"Weight":"Load",
                 w.linked()?gate.drive().counterKg:w.resistance(),w.linked()?"kg":"Nm",w.braking()?"Brake":"Free");
            line(698,44,ivory,"Jet to shaft   %+.1f W",q.seconds?q.shaftJ/q.seconds:0.);
            line(698,74,mint,"%s   %+.1f W",w.linked()?"To rack":"To load",q.seconds?q.loadJ/q.seconds:0.);
        }
        if(GetTickCount64()<g.until) caption(14,106,g.notice,gold);
        caption(14,472,"1 Coast   2 Load   3 Brake   4 Reverse   5 Shut     Linked gate   /   6 Self start   7 Open   8 Balanced   9 Light",mint);
        caption(14,503,w.linked()?"A D Counterweight -/+ 1 kg     F Brake    R Swap tanks    G Energy    P Run/pause    . Step    T Slow"
                                :"A D Load -/+ 1 Nm   Space Gate   F Brake   R Swap tanks   G Energy   P Run/pause   . Step   T Slow",gold);
        caption(14,534,"V View    Drag Orbit    W S Zoom    Home Reset    F5 Save    F9 Load    H Hide    Esc Exit",ivory);
    }
