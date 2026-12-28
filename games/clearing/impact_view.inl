void drawImpact(Game &g,Vulkan &renderer) {
    auto &lab=*g.impact;
    if(g.dirty) {
        g.frame.geometry=lab.scene(g.style,g.show);
        g.profile.pending.upload+=renderer.upload(g.frame.geometry);
        g.dirty=false;
    }
    const auto &bar=lab.moving();
    auto f=g.player.forward();
    auto focus=Vec{0,lab.rolling()?.745:lab.ramps()?.81:lab.columns()?.82:lab.stack()?.36:.68,0};
    if(bar) focus={.15,.74,0};
    if(g.gearView==4) focus=bar?bar->motion().centre(1+lab.selected()):lab.bodies()[lab.selected()].pose.origin;
    auto eye=focus-f*g.distance;
    preview::Camera camera{};
    camera.daylight=.96f;
    camera.lit=true;
    camera.lamp[0]=-.55f;camera.lamp[1]=1.68f;camera.lamp[2]=-1.21f;
    for(int j=0;j<3;++j) {
        camera.forward[j]=float(f[j]);
        camera.eye[j]=float(eye[j]);
    }
    beginHud(renderer.draw(camera,{},{}));
    if(!g.show) return;
    constexpr auto mint=RGB(144,241,213),ivory=RGB(250,244,225),gold=RGB(255,197,111);
    auto line=[&](int x,int y,COLORREF color,const char *fmt,auto...args) {
        char text[128];
        std::snprintf(text,sizeof(text),fmt,args...);
        caption(x,y,text,color,316);
    };
    double energy=0;
    for(auto &sample:lab.bodies()) energy+=sample.kinetic();
    auto phase=lab.resting()?"End":g.paused?"Paused":g.contactSlow?"Slow":"Live";
    if(bar) {
        const auto &m=bar->motion();
        unsigned id=1+lab.selected();
        line(14,14,gold,"STOCK   /   %s   %.2f s",phase,m.ticks()*World::step);
        line(14,44,ivory,"%s    Platform %s",bar->split()?"Split":"Whole",bar->supported()?"in":"out");
        line(354,14,id==1?mint:gold,"Part %u    %.2f kg    %+.2f rad/s",id,m.mass(id).kg,m.yawRate(id));
        line(354,44,ivory,"Speed %.2f m/s    Y %.2f m",length(m.velocity(id)),m.centre(id).y);
        line(694,14,gold,"Motion %.2f J    Lost %.2f J",m.kinetic(),bar->lossJ());
        line(694,44,ivory,"Solved %zu    Reused %zu",bar->report().solved,bar->report().reused);
        if(GetTickCount64()<g.until) caption(354,80,g.notice,gold);
        caption(14,472,"0 Stock    K Spin    B Split    X Pull platform    Tab Select part    R Rewind    V View",mint);
        caption(14,503,"P Run / pause    . Step    T Slow    Drag Orbit    W S Zoom    F5 Save    F9 Load",gold);
        caption(14,534,"Rings mark centres of mass    1 - 9 Other trials    H Hide    Esc Exit",ivory);
        return;
    }
    auto &body=lab.bodies()[lab.selected()];
    if(lab.rolling()) {
        using Race=examples::RollingRig;
        const auto law=Race::laws[lab.grip()];
        line(14,14,ivory,"ROLLING   /   %s   %.2f s",phase,body.time);
        line(14,44,ivory,"%s   /   %s  %.2f  %.2f",Race::launch[lab.preset()],Race::surface[lab.grip()],law.grip,law.slide);
        for(unsigned i=0;i<2;++i) {
            auto &ball=lab.bodies()[i];
            auto slip=lab.slip(i);
            int x=i?694:354;
            line(x,14,i?mint:gold,"%s   %.2f m   %.2f m/s",i?"Test":"Free",lab.travel(i),length(ball.velocity));
            line(x,44,ivory,"%+.1f rad/s    Slip %+.2f m/s",ball.omega().z,std::abs(slip)<.005?0.:slip);
        }
        if(GetTickCount64()<g.until) caption(354,80,g.notice,gold);
        caption(14,472,"9 Rolling    K Launch    E Grip    J First metre    R Reset    P Run / pause    . Step    T Slow",mint);
        caption(14,503,"V View    Tab Change tracked ball    Drag Orbit    W S Zoom    F5 Save    F9 Load    H Hide    Esc Exit",gold);
        line(14,534,ivory,"Sliding work    %.3f J",lab.frictionJ());
        double lead=lab.travel(1)-lab.travel(0);
        if(std::abs(lead)<.0005) caption(354,534,"Level    /    12 deg incline",ivory,316);
        else line(354,534,lead>0?mint:gold,"%s ahead by %.1f cm",lead>0?"Test":"Free",std::abs(lead)*100);
        caption(694,534,"Static / kinetic      1 - 8 Trials",ivory,316);
        return;
    }
    if(lab.ramps()) {
        line(14,14,gold,"RAMPS   /   %s    %.2f s",phase,body.time);
        line(14,44,ivory,"Start %u cm    Receiver %s",lab.releaseCm(),lab.receiver()?"in":"out");
        line(354,14,mint,"First landing    %s",lab.landing());
        line(354,44,ivory,"Ball speed %.2f m/s    X %+.2f m",length(body.velocity),body.pose.origin.x);
        if(!body.time || lab.pending()) caption(694,14,"Awaiting step",gold,316);
        else line(694,14,gold,"Solved %zu    Dormant %zu",lab.report().active,lab.report().dormant);
        line(694,44,ivory,"Motion %.2f J    Lost %.2f J",energy,lab.lossJ());
        if(GetTickCount64()<g.until) caption(354,80,g.notice,gold);
        caption(14,472,"8 Ramps    K Start preset    A D Adjust 1 cm    X Pull receiver    J First landing    R Reset",mint);
        caption(14,503,"P Run / pause    . Step    T Slow    V View    Drag Orbit    W S Zoom    F5 Save    F9 Load",gold);
        caption(14,534,"9 Rolling    1 - 7 Other trials    H Hide    Esc Exit",ivory);
        return;
    }
    if(lab.columns()) {
        auto &a=lab.report();
        line(14,14,gold,"SUPPORT   /   Column %u of 3",lab.selected()/4+1);
        if(lab.pending()) caption(14,44,"Edit pending    /    P  Run",ivory,316);
        else line(14,44,ivory,"%s    Base load %.2f N",phase,lab.supportN());
        line(354,14,mint,"Solved %zu    Dormant %zu",a.active,a.dormant);
        line(354,44,ivory,"Loaded %zu    Links %zu",a.contacts,a.edges);
        line(694,14,gold,"Peak wake    %u direct  /  %u total",lab.directWake(),lab.latestWake());
        line(694,44,ivory,"Motion %.3f J    Lost %.3f J",energy,lab.lossJ());
        if(GetTickCount64()<g.until) caption(354,80,g.notice,gold);
        caption(14,472,"7 Supports    Tab Column    X Pull base    K Drop striker    R Rebuild    8 Ramps    9 Rolling",mint);
        caption(14,503,"P Run / pause    . Step    T Slow    V View    Drag Orbit    W S Zoom    F5 Save    F9 Load",gold);
        caption(14,534,"H Hide    Esc Exit",ivory);
        return;
    }
    if(lab.stack()) {
        line(14,14,gold,"PYRAMID   /   Rails %s",lab.open()?"open":"closed");
        line(14,44,ivory,"%s    %.3f s    Tap %s",phase,body.time,lab.tapped()?"on":"off");
        line(354,14,mint,"Contacts %u    %s",lab.hits(),!body.time?"Ready":lab.supported()?"Resting":"Dynamic");
    } else {
        line(14,14,gold,"IMPACT   /   %s   /   Zero G",lab.name());
        line(14,44,ivory,"%s    %.3f s    Bounce %.2f",phase,body.time,lab.bounce());
        line(354,14,mint,"Impulses %u    Islands %u    Peak %u",lab.hits(),lab.islands(),lab.largestIsland());
    }
    line(354,44,ivory,"Motion %.3f J    Lost %.3f J",energy,lab.lossJ());
    line(694,14,gold,"Ball %u   /   Velocity XYZ   m/s",lab.selected()+1);
    auto display=[](double v) {return std::abs(v)<.0005?0.:v;};
    auto v=body.velocity;
    line(694,44,ivory,"%+.3f       %+.3f       %+.3f",display(v.x),display(v.y),display(v.z));
    if(GetTickCount64()<g.until) caption(354,80,g.notice,gold);
    caption(14,472,"1 Opposed   2 Touch   3 Gaps   4 Fork   5 Rows   6 Pyramid   7 Supports   8 Ramps   9 Rolling   Tab Select",mint);
    caption(14,503,lab.stack()?"X Rails   K Tap   P Run / pause    . Step    T Slow    R Rewind    Home Reset    F5 Save    F9 Load":
        "P Run / pause   . Step   J Next impact   E Bounce   T Slow   R Rewind   Home Reset   F5 Save   F9 Load",gold);
    caption(14,534,"0 Moving stock    V View    Drag Orbit    W S Zoom    H Hide    Esc Exit",ivory);
}
