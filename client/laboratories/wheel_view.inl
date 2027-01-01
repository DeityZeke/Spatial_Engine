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
        if(w.governed()) {
            if(g.gearView==3) focus={-.45,.51,-.5};
            if(g.gearView==4) focus={0,.605,-.775};
        }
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
        line(14,14,gold,"%s   /   %s",w.governed()?"GOVERNOR":"WHEEL",lab.name());
        line(14,44,ivory,"%s  %.2f s   %+.1f RPM",g.paused?"Paused":g.contactSlow?"Slow":"Live",
             gate.seconds(),w.speed()*30/std::numbers::pi+0.);
        line(14,74,mint,"Gap %.1f cm   %+.1f L/s",100*gate.lift(),gate.rate());
        if(lab.showEnergy()) {
            line(358,14,gold,"Arrived   %.2f J",gate.ledger().headLossJ-w.transit().headJ);
            line(358,44,ivory,"To shaft   %+.2f J",w.shaftWork());
            line(358,74,mint,"Flow loss   %.2f J",w.flowLoss());
            line(698,14,gold,"Spin %.2f   Loss %.2f J",w.kinetic(),w.mechanicalLoss()+gate.ledger().frictionJ+gate.ledger().stopJ);
            line(698,44,ivory,"%s   %+.2f J",w.linked()?"To rack":"To load",w.delivery());
            line(698,74,mint,"Error   %.2e J",w.residual());
        } else {
            line(358,14,gold,"Left %.0f L   Right %.0f L",w.tank(0).kg,w.tank(1).kg);
            line(358,44,ivory,"Gate head   %+.3f m",gate.level(0)-gate.level(1));
            line(358,74,mint,"Jet torque   %+.2f Nm",q.torque);
            line(698,14,gold,"%s %.0f %s   %s",w.linked()?"Weight":"Load",
                 w.linked()?gate.drive().counterKg:w.resistance(),w.linked()?"kg":"Nm",w.braking()?"Brake":"Free");
            line(698,44,ivory,"Jet to shaft   %+.1f W",q.seconds?q.shaftJ/q.seconds:0.);
            line(698,74,mint,"%s   %+.1f W",w.linked()?"To rack":"To load",q.seconds?q.loadJ/q.seconds:0.);
        }
        auto [slots,hz]=w.channel();
        line(14,104,gold,"C  Change delay   %.2f s",double(slots)/hz);
        if(lab.showEnergy()) line(358,104,ivory,"In flight   %.2f J jet",w.transit().headJ);
        else line(358,104,ivory,"In flight   %.2f L",w.transit().water.kg);
        line(698,104,mint,"At wheel   %+.1f L/s",lab.arrivalRate());
        if(slots) {
            // Read left to right in time, independent of camera or tank side.
            caption(287,435,"Gate",gold,426);
            caption(713,435,"Wheel",mint);
            auto fill=CreateSolidBrush(RGB(68,205,218));
            for(unsigned i=0;i<60;++i) {
                unsigned start=slots*i/60,end=slots*(i+1)/60;
                double mass=0;
                for(unsigned j=start;j<end;++j) mass+=w.packet(slots-1-j).water.kg;
                if(!mass) continue;
                int x=345+int(i)*6;
                int height=std::clamp(int(std::round(mass*hz/(end-start)*.44)),1,20);
                RECT bar{x,459-height,x+5,459};
                FillRect(dc,&bar,fill);
            }
            DeleteObject(fill);
        }
        if(w.governed()) {
            line(14,134,ivory,"Weights  %.0f kg   r %.0f mm",w.governor().kg,w.radiusAt(gate.lift())*1000);
            line(358,134,mint,"Spring   %.2f J",w.springEnergy());
            line(698,134,gold,"%s   /   %.1f turns",w.obstructed()?"Jammed":gate.drive().force?"Closing":"Auto",
                 w.angle()/(2*std::numbers::pi));
            if(GetTickCount64()<g.until) caption(14,166,g.notice,gold);
            caption(14,472,"1 Load   2 Coast   3 Heavy   4 Cam   5 Rough   6 High head   7 Soft   8 Pinned   9 Reverse",mint);
            caption(14,503,"A D Load -/+   L 0/9 Nm   Space Shut/release   J Jam   F Brake   G Energy   P Run/pause   . Step   T Slow",gold);
            caption(14,534,"V View    Drag Orbit    W S Zoom    Home Reset    F5 Save    F9 Load    H Hide    Esc Menu",ivory);
            return;
        }
        if(GetTickCount64()<g.until) caption(14,136,g.notice,gold);
        caption(14,472,"1 Coast   2 Load   3 Brake   4 Reverse   5 Shut     Linked gate   /   6 Self start   7 Open   8 Balanced   9 Light",mint);
        caption(14,503,w.linked()?"A D Counterweight -/+ 1 kg     F Brake    R Swap tanks    G Energy    P Run/pause    . Step    T Slow"
                                :"A D Load -/+ 1 Nm   Space Gate   F Brake   R Swap tanks   G Energy   P Run/pause   . Step   T Slow",gold);
        caption(14,534,"V View    Drag Orbit    W S Zoom    Home Reset    F5 Save    F9 Load    H Hide    Esc Menu",ivory);
    }
