void drawNatural(Game &g,Vulkan &renderer) {
    auto &lab=*g.valley;
    if(g.dirty) {
        // Retain terrain and its forest until an accepted edit changes the bed.
        // Replace only the moving surface, float and markers on ordinary ticks.
        if(g.valleyUploaded!=lab.terrainKey()) {
            auto forest=lab.woodland(g.style);
            g.frame.geometry=lab.terrain(g.style);
            g.profile.pending.upload+=renderer.upload(g.frame.geometry,&forest);
            g.valleyUploaded=lab.terrainKey();
        }
        g.profile.pending.upload+=renderer.uploadPart(lab.surface(g.show));
        g.dirty=false;
    }
    auto f=g.player.forward();
    auto view=lab.view(g.gearView);
    auto eye=lab.project(view.focus-f*g.distance);
    preview::Camera camera{};
    camera.daylight=.97f;
    // The valley uses the preview ripple. In the flume, moving highlights
    // should stop or reverse with the measured current.
    camera.time=lab.tank()?float(lab.tank()->rig.seconds()):(lab.reach() || lab.tail() || lab.beam())?0.f:float(lab.body().water.seconds());
    for(int i=0;i<3;++i) {
        camera.forward[i]=float(f[i]);
        camera.eye[i]=float(eye[i]);
    }
    beginHud(renderer.draw(camera,{},{}));
    if(!g.show) return;
    constexpr auto mint=RGB(144,241,213),ivory=RGB(250,244,225),gold=RGB(255,197,111);
    auto line=[&](int x,int y,COLORREF color,const char *fmt,auto...args) {
        char text[128];
        std::snprintf(text,sizeof(text),fmt,args...);
        caption(x,y,text,color,316);
    };
    auto phase=g.paused?"Paused":lab.resting()?"Settled":g.contactSlow?"Slow":"Live";
    if(auto *log=lab.beam()) {
        const auto &body=log->motion();
        const auto &w=log->water().channel();
        auto p=body.centre(log->id);
        auto onBed=p.y-.5*(log->stock.hi.y-log->stock.lo.y)<=w.floor(unsigned(p.x))+1.e-7;
        auto state=log->boom() && log->gap()<.001?"Caught":onBed?"On bed":log->boom()?"Drifting":"Free";
        line(14,14,gold,"LOG   /   %s   %s",view.name,log->finished()?"End":phase);
        line(14,44,ivory,"%.1f s    %.0f kg/m3    %s",w.seconds(),log->density(),state);
        line(354,14,mint,"x %.2f m    %+.2f m/s",p.x,body.velocity(log->id).x);
        line(354,44,ivory,"Yaw %.1f deg    Wet %.3f m",log->yaw()*180/std::numbers::pi,log->draft());
        line(694,14,gold,"Screen %s    %.1f%% blocked",log->boom()?"in":"out",log->blocked()*100);
        line(694,44,ivory,"At 27 m    %+.3f m3/s",w.discharge(log->face-1));
        if(lab.arrows()) {
            line(14,74,mint,"Lift %.2f kN",log->liftN()*.001);
            line(354,74,mint,"Drag %+.1f N",log->dragN());
            line(694,74,gold,"Screen reaction %.1f N",log->pushN());
        }
        if(GetTickCount64()<g.until) caption(14,lab.arrows()?106:76,g.notice,gold);
        caption(14,472,"X Remove screen    K Change density    R Restart    F Current and forces    W S Zoom",mint);
        caption(14,503,"1 Follow   2 Reach   3 Plan   4 Screen   5 Basin   6 Channel   7 Tank   8 Basin test   9 Valley",gold);
        caption(14,534,log->finished()?"P Replay    K Next density    Home Reset    F5 Save    F9 Load    H Hide    Esc Exit":
            "P Run / pause    . Step    T Slow    Home Reset    F5 Save    F9 Load    H Hide    Esc Exit",ivory);
        return;
    }
    if(auto *tank=lab.tank()) {
        const auto &w=tank->rig;
        auto state=w.grounded()?"On bed":w.resting()?"Afloat":w.speed()>.005?"Rising":
            w.speed()<-.005?(w.draft()>0?"Sinking":"Falling"):"Free";
        line(14,14,gold,"FLOAT   /   %s   %s",view.name,phase);
        line(14,44,ivory,"%.1f s    Water %.2f m3",w.seconds(),w.m3());
        line(354,14,mint,"Level %.3f m    %s",w.level(),state);
        line(354,44,ivory,"Draft %.3f m    %+.2f m/s",w.draft(),w.speed());
        line(694,14,gold,"Iron %u/%u    Total %.1f kg",tank->ballast(),FloatTank::maxBallast,w.kg());
        line(694,44,ivory,"Displaced %.4f m3",w.displacedM3());
        if(lab.arrows()) {
            line(14,74,ivory,"Spilled %.3f m3",w.spillM3());
            line(354,74,mint,"Lift %.2f kN",w.liftN()*.001);
            line(694,74,gold,"Weight %.2f kN",w.kg()*w.gravity*.001);
        }
        if(GetTickCount64()<g.until) caption(14,lab.arrows()?106:76,g.notice,gold);
        caption(14,472,"D Dip    B Add iron    X Remove iron    A Fill 4 m3    R Drain 4 m3    F Forces",mint);
        caption(14,503,"1 Tank   2 Profile   3 Deck   4 Gauge   5 Plan   6 Channel   7 Valley   8 Basin   9 Log   W S Zoom",gold);
        caption(14,534,"P Run / pause    . Step    T Slow    Home Reset    F5 Save    F9 Load    H Hide    Esc Exit",ivory);
        return;
    }
    if(auto *tail=lab.tail()) {
        auto &w=tail->water;
        auto &channel=w.channel();
        constexpr auto end=Tailwater::length-1;
        auto q=w.discharge();
        auto where=tail->closed()?"Closed":std::abs(q)<.001?"Quiet":q>0?"To basin":"To reach";
        line(14,14,gold,"BASIN   /   %s    %s",view.name,phase);
        line(14,44,ivory,"%.1f s    Total %.2f m3",channel.seconds(),w.m3());
        line(354,14,q<-.001?RGB(255,156,124):gold,"%s    %+.3f m3/s",where,q);
        line(354,44,ivory,"Reach %.2f    Pool %.2f m",channel.level(end),w.pool().level());
        line(694,14,mint,"Basin %.2f m3    %.1f C",w.pool().inventory().kg*.001,w.temperature());
        line(694,44,ivory,"Spill %.3f m3    Gate %s",w.overflow().kg*.001,tail->closed()?"shut":"open");
        if(lab.arrows()) {
            line(14,74,mint,"Reach %.2f m3    %.1f C end",channel.m3(),channel.temperature(end));
            line(354,74,mint,"19 m    Flow %+.3f m3/s",channel.discharge(18));
            line(694,74,mint,"Heat retained %.1f MJ",w.inventory().joules*1.e-6);
        }
        if(GetTickCount64()<g.until) caption(14,lab.arrows()?106:76,g.notice,gold);
        caption(14,472,"D Gate    R Drain pool    B Warm fill    A Cold inlet    F Flow and heat    W S Zoom",mint);
        caption(14,503,"1 Junction   2 Reach   3 Inlet   4 Gate   5 Basin   6 Channel   7 Float tank   8 Valley   9 Log",gold);
        caption(14,534,"P Run / pause    . Step    T Slow    Home Reset    F5 Save    F9 Load    H Hide    Esc Exit",ivory);
        return;
    }
    if(auto *reach=lab.reach()) {
        const auto &w=reach->water;
        constexpr unsigned mid=Reach::length/2;
        double q=w.discharge(mid),head=w.level(mid)-w.level(mid+1);
        bool uphill=std::abs(q)>.01 && std::abs(head)>.0001 && q*head<0.;
        line(14,14,gold,"CHANNEL   /   %s   %s",view.name,phase);
        line(14,44,ivory,"%.1f s    Total %.2f m3",w.seconds(),w.m3());
        line(354,14,mint,"19 m    Flow %+.3f m3/s",q);
        line(354,44,uphill?gold:ivory,"Fall %+.3f m    %s",head,
             uphill?"Uphill":std::abs(q)<.01?"Quiet":q>0?"To tail":"To inlet");
        line(694,14,gold,"Gate %s    %+.2f kN",reach->closed()?"closed":"open",w.gateForce()*.001);
        line(694,44,ivory,"Depth %.2f  |  %.2f m",w.depth(Reach::gate-1),w.depth(Reach::gate));
        if(lab.arrows()) {
            line(14,74,mint,"Momentum %+.2f kN s",w.momentum()*.001);
            line(354,74,mint,"Speed %+.2f m/s   %.1f C",w.velocity(mid),w.temperature(mid));
            line(694,74,mint,"Gate flow %+.3f m3/s",w.discharge(Reach::gate-1));
        }
        if(GetTickCount64()<g.until) caption(14,lab.arrows()?106:76,g.notice,gold);
        caption(14,472,"A Warm pulse    B Cold tailwater    R Drain tail    D Gate    F Flow arrows",mint);
        caption(14,503,"1 Flume   2 Profile   3 Inlet   4 Gate   5 Tail   6 Valley   7 Tank   8 Basin   9 Log   W S Zoom",gold);
        caption(14,534,"P Run / pause    . Step    T Slow    Home Reset    F5 Save    F9 Load    H Hide    Esc Exit",ivory);
        return;
    }
    const auto &v=lab.body();
    const auto &water=v.water;
    line(14,14,gold,"WATER   /   %s    %s",view.name,phase);
    line(14,44,ivory,"%.1f s    Total %.2f m3",water.seconds(),water.m3());
    line(354,14,mint,"Upper %.2f m    Lower %.2f m",water.level(Valley::source),water.level(Valley::lake));
    line(354,44,ivory,"Depth %.2f m       %.2f m",water.depth(Valley::source),water.depth(Valley::lake));
    line(694,14,gold,"Dam %s    Bypass %s",v.dammed()?"up":"down",v.diverted()?"open":"closed");
    line(694,44,ivory,"Outlet %s   Ledge %s",v.excavated()?"cut":"intact",v.raised()?"raised":"low");
    if(lab.arrows()) {
        double leaving=0;
        for(auto flux:water.flows())
            if(flux.from==Valley::outlet) leaving+=flux.m3s;
        line(14,74,mint,"Wet %u    In flight %.3f m3",water.wet(),water.transitM3());
        line(354,74,mint,"Main outflow %.3f m3/s",leaving);
        line(694,74,mint,"Added %.1f    Taken %.1f m3",water.addedM3(),water.removedM3());
    }
    if(GetTickCount64()<g.until) caption(14,lab.arrows()?106:76,g.notice,gold);
    caption(14,472,"A Add    R Remove    D Dam    B Bypass    E Cut outlet    L Landing ledge    F Flow",mint);
    caption(14,503,"1 Valley   2 Map   3 Falls   4 Dam   5 Bypass   6 Channel   7 Tank   8 Basin   9 Log   W S Zoom",gold);
    caption(14,534,"P Run / pause    . Step    T Slow    Home Reset    F5 Save    F9 Load    H Hide    Esc Exit",ivory);
}
