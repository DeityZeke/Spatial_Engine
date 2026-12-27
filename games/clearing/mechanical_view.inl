    void drawBlocks(Game &g,Vulkan &renderer) {
        auto &lab=*g.blocks;
        auto &rig=lab.body();
        if(g.dirty) {
            g.frame.geometry=lab.scene(g.style,g.show);
            g.profile.pending.upload+=renderer.upload(g.frame.geometry);
            g.dirty=false;
        }
        auto f=g.player.forward();
        auto eye=Vec{0,.69,0}-f*g.distance;
        preview::Camera camera{};
        camera.daylight=.98f;
        camera.lamp[0]=-.60f;camera.lamp[1]=1.85f;camera.lamp[2]=-1.1f;
        camera.lit=true;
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
            caption(x,y,text,color,302);
        };
        auto i=lab.selected();
        auto &a=rig.bodies()[i];
        auto q=rig.load(i);
        auto t=rig.track();
        line(14,14,gold,"BLOCK LAB   /   %s",lab.name());
        line(14,44,ivory,"%s   %.2f s   %s",g.paused?"Paused":g.contactSlow?"Slow":"Live",rig.seconds(),
            rig.resting()?"Resting":"");
        line(14,74,mint,"Grip %.2f   Slide %.2f",t.grip,t.slide);
        line(362,14,gold,"%s   %s   %.2f kg   %s",i?"II":"I",a.density==600?"Oak":"Stone",a.mass(),a.fixed?"Fixed":"");

        line(362,74,mint,"Speed x %+.2f   y %+.2f m/s",a.velocity.x,a.velocity.y);
        if(rig.hasLoads()) {
            line(362,44,ivory,"Push %+.0f N   Friction %+.1f N",a.force.x,q.friction);
            line(698,14,gold,"Wind %+.0f m/s   %+.1f N",t.airDensity?t.wind:0.,q.wind);
            line(698,44,ivory,"Support %.1f N   On top %.1f N",q.support,q.carried);
            line(698,74,mint,"Side %+.1f N   Floor %.1f N",q.side,rig.load(lab.samples()).carried);
        } else {
            line(362,44,ivory,"Push %+.0f N   Wind %+.0f m/s",a.force.x,t.airDensity?t.wind:0.);
            caption(698,14,"P Run   /   . Sample loads",gold);
        }
        if(GetTickCount64()<g.until) caption(362,106,g.notice,gold);
        caption(14,472,"1 Drop   2 Grip   3 Push   4 Impact   5 Stack   6 Wind   7 Fixed   8 Rough   9 Airborne",mint);
        caption(14,503,"Tab Select   A D Push   X Clear   F Friction   M Material   Y Width   K Pin   G Shelf   Space Wind   R Reverse",gold);
        caption(14,534,"P Run/pause    . Step    T Slow    V View    Drag Orbit    W S Zoom    Home Reset    F5 Save    F9 Load    H Hide    Esc Exit",ivory);
    }
    void drawMill(Game &g,Vulkan &renderer) {
        auto &lab=*g.mill;
        auto &body=lab.body();
        auto s=body.accepted();
        if(g.dirty) {
            g.frame.geometry=lab.scene(g.style,g.show);
            g.profile.pending.upload+=renderer.upload(g.frame.geometry);
            g.dirty=false;
        }
        auto f=g.player.forward();
        Vec focus{0,.81,0};
        if(g.gearView==1) {
            focus=lab.frame().point({0,-.19,.205});
            f=lab.frame().direction(f);
        }
        if(g.gearView==2) focus={0,.255,0};
        auto eye=focus-f*g.distance;
        preview::Camera camera{};
        camera.daylight=.94f;
        camera.lit=g.gearView!=3;
        camera.lamp[0]=1.28f;camera.lamp[1]=2.15f;camera.lamp[2]=.40f;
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
            caption(x,y,text,color,285);
        };
        constexpr double deg=180/std::numbers::pi;
        auto &u=lab.settings();
        auto q=body.last();
        line(14,14,mint,"Wind from  %d deg   %d m/s",lab.heading(),lab.speed());
        line(14,44,ivory,"Head  %+.1f deg   %s",std::remainder(s.angle.y*deg,360.),u.lockCarrier?"Locked":"Free");
        line(14,74,mint,"Rotor   %+.1f RPM   %s",s.speed.x*deg/6,u.lockInput?"Locked":"");
        line(369,14,ivory,"MILL LAB    /    %s",lab.name());
        line(369,44,gold,"%s   %.2f s    %s",g.paused?"Paused":g.contactSlow?"Slow":"Live",s.time,
            lab.apart()?"Apart":!q.steps?"Ready":q.pushes?"Pushing":"Gap");
        line(369,74,mint,"Gear on head  %+.2f Nm",q.reaction.y*60);
        line(724,14,gold,"Arm %+.1f   Roll %+.1f RPM",s.speed.z*deg/6,
             body.geometry().back().wheel->roll(s.speed.z)*deg/6);
        line(724,44,ivory,"Load %.0f Nm    Brake %s",u.load,u.brake?"On":"Off");
        line(724,74,mint,"Out  %.2f J    %.2f W",s.useful,q.output.work*60);
        line(14,104,gold,"F  %s   %llu pairs",body.retained()?"Retained":body.requestedRetention()?"Fallback":"Detailed",
             static_cast<unsigned long long>(q.candidates));
        if(GetTickCount64()<g.until) caption(369,106,g.notice,gold);
        caption(14,472,"1 Fixed   2 Free   3 Hold rotor   4 Brake   5 Apart   6 Heavy   7 No tail   8 Long arm   9 No load     Home Reset",mint);
        caption(14,503,"J Lock head   K Lock rotor   B Brake   L Load   G Slide gear   X Stop   P Run/pause   . Step   T Slow   F5 Save   F9 Load",gold);
        caption(14,534,"Q E Turn wind    R Reverse    A D Speed    Space Wind    V View    Drag Orbit    W S Zoom    H Hide    Esc Exit",ivory);
    }
    void drawYaw(Game &g,Vulkan &renderer) {
        auto &lab=*g.yawLab;
        auto &body=lab.body();
        auto &s=body.accepted();
        if(g.dirty) {
            g.frame.geometry=lab.scene(g.style,g.show);
            g.profile.pending.upload+=renderer.upload(g.frame.geometry);
            g.dirty=false;
        }
        auto f=g.player.forward();
        Vec focus{0,g.gearView==1?.95:.975,0};
        auto eye=focus-f*g.distance;
        preview::Camera camera{};
        camera.daylight=.94f;
        camera.lit=g.gearView!=1;
        camera.lamp[0]=1.28f;camera.lamp[1]=2.15f;camera.lamp[2]=.40f;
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
            caption(x,y,text,color,285);
        };
        constexpr double deg=180/std::numbers::pi;
        auto q=lab.loads();
        line(14,14,mint,"Wind from  %d deg   %d m/s",lab.heading(),lab.speed());
        line(14,44,ivory,"Head  %+.1f deg   %s",std::remainder(s.carrier.radians*deg,360.),lab.held()?"Locked":"Free");
        if(lab.speed()) line(14,74,mint,"Offset   %+.1f deg",lab.error());
        else line(14,74,mint,"%s","Calm");
        line(369,14,ivory,"YAW LAB    /    %s",lab.name());
        line(369,44,gold,"Rotor   %+.1f RPM",s.child.speed*deg/6);
        line(369,74,mint,"%s    %.2f s    Drag %.2f",g.paused?"Paused":g.contactSlow?"Slow":"Live",s.time,lab.drag());
        line(724,14,ivory,"Steering   %+.1f deg/s",s.carrier.speed*deg);
        line(724,44,mint,"Tail yaw   %+.2f Nm",q.carrier);
        line(724,74,gold,"Rotor yaw   %+.2f Nm",q.childOnCarrier);
        if(GetTickCount64()<g.until) caption(369,106,g.notice,gold);
        caption(14,441,"1  Centred   2  Standard   3  Long   4  Wide   5  No tail   6  Ballast   7  Vane only   8  Forward   9  Locked",mint);
        caption(14,472,"Q E  Turn wind     R  Reverse     A D  Speed     Space  Wind     B  Lock head     L  Drag     X  Stop",gold);
        caption(14,503,"P  Run/pause     .  Step     T  Slow     V  View     Drag  Orbit     W S  Zoom",ivory);
        caption(14,534,"Home  Reset     F5  Save     F9  Load     H  Hide     Esc  Exit",mint);
    }
    void drawPegs(Game &g,Vulkan &renderer) {
        auto &lab=*g.peg;
        auto &rig=lab.body();
        auto s=rig.accepted();
        auto q=rig.last();
        bool cross=lab.perpendicular();
        unsigned mark=q.pushes?1u+unsigned(q.parts[0]*64+q.parts[1]):0u;
        if(g.dirty || (lab.field() && g.show && !g.paused) || g.trainAngles!=s.angle || g.trainMarks!=mark) {
            g.frame.geometry=lab.scene(g.style,g.show);
            g.profile.pending.upload+=renderer.upload(g.frame.geometry);
            g.trainAngles=s.angle;
            g.trainMarks=mark;
            g.dirty=false;
        }
        auto f=g.player.forward();
        double extra=rig.geometry()[1].parts.front().radius>.25?.15:0;
        auto focus=cross?Vec{0,g.gearView==4?.39:.35,g.gearView==3?-.54:-.37}:Vec{0,g.gearView==3?.42:.35,-.32};
        if(lab.field() && g.gearView<3) focus={0,.47,.145};
        if(lab.field() && g.gearView==1) focus={0,.56,.51};
        auto eye=focus-f*(g.distance+extra);
        preview::Camera camera{};
        camera.daylight=.94f;
        if(lab.field()) {
            camera.lit=1;
            camera.lamp[0]=-.40f;camera.lamp[1]=1.85f;camera.lamp[2]=0.f;
        }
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
            caption(x,y,text,color,285);
        };
        auto u=lab.settings();
        constexpr double tau=2*std::numbers::pi;
        auto rpm=[&](double w){return std::abs(w)<.0005?0.:w*60/tau;};
        if(auto &wind=lab.field()) {
            auto air=wind->sample(rig);
            line(14,14,mint,"Wind  %+.0f m/s    %d deg",wind->enabled?double(wind->speed):0.,wind->heading*15);
            line(369,14,ivory,"SAIL LAB    /    %s",lab.name());
            line(724,14,gold,"%s    %+.2f RPM",lab.stone()?"Stone":"Output",rpm(s.speed.z));
            line(14,44,ivory,"At sails   %.2f m/s",air.meanSpeed);
            line(369,44,mint,"Rotor  %+.2f RPM   %+.2f Nm",rpm(s.speed.x),air.moment.z);
            line(724,44,ivory,"Load %.0f    Brake %.0f Nm",u.load,u.brake);
            line(14,74,mint,"Screen   %s",!wind->screen?"Open":wind->screen==1?"Half":"Full");
            line(369,74,gold,"%s   %.2f s   %s",g.paused?"Paused":g.contactSlow?"Slow":"Live",s.time,
                lab.apart()?"Apart":!q.steps?"Ready":!q.pushes?"Gap":length(s.speed)<1e-6?"Holding":"Pushing");
            line(724,74,mint,"Output work    %.2f J",s.useful);
            if(GetTickCount64()<g.until) caption(369,106,g.notice,gold);
            caption(14,441,"1  Flat    2  Pitched    3  Reverse pitch    4  Missing    5  Light    6  Balanced    7  Larger    8  Short    9  Tips",mint);
            caption(14,472,"Space  Wind     A D  Speed     Q E  Direction     R  Reverse     F  Screen     L  Load     B  Brake",gold);
            caption(14,503,"P  Run/pause     .  Step     T  Slow     G  Slide     X  Stop     V  View     Drag  Orbit     W S  Zoom",ivory);
            caption(14,534,"Home  Reset     F5  Save     F9  Load     H  Hide     Esc  Exit",mint);
            return;
        }
        line(14,14,mint,"Input   %zu pegs   %+.2f RPM",rig.geometry()[0].parts.size()-3,rpm(s.speed.x));
        line(369,14,ivory,"%s   /   %s%s",cross?"CROSS":"PEG LAB",lab.name(),lab.apart()?" apart":"");
        line(724,14,gold,"Output   %zu pegs   %+.2f RPM",rig.geometry()[1].parts.size()-3,rpm(s.speed.z));
        line(14,44,ivory,"Drive %+.0f Nm    %+.2f rev",u.torque.x,s.angle.x/tau);
        line(369,44,mint,"%s    %.2f s    %s",g.paused?"Paused":g.contactSlow?"Slow":"Live",
            s.time,!q.steps?"Ready":q.pushes?(length(s.speed)<1e-6?"Holding":q.endPushes?"End push":"Pushing"):
            q.touches?"Touch only":"Clear");
        line(724,44,ivory,"Load %.0f Nm   %+.2f rev",u.load,s.angle.z/tau);
        if(GetTickCount64()<g.until) caption(369,78,g.notice,gold);
        line(14,397,mint,"In %.2f J    Return %.2f J",s.supplied,s.returned);
        line(369,397,ivory,"Contact    %+.2f   %+.2f Nm",q.reaction.x*60,q.reaction.z*60);
        line(724,397,gold,"Out %.2f J    Brake %.0f Nm",s.useful,u.brake);
        caption(14,441,cross?"1  Smooth    2  Regular    3  Uneven    4  Missing    5  Oversize    6  Wide    7  Larger    8  Short    9  Tips":
                       "New trial     1  Smooth     2  Regular     3  Uneven     4  Missing     5  Oversize     6  Wide     7  Larger",mint);
        caption(14,472,"P  Pause     .  Step     T  Slow     Space  Drive     A D  Torque     R  Reverse     X  Stop",gold);
        caption(14,503,"L  Load     B  Brake     G  Slide supports     V  View     Drag  Orbit     W S  Zoom     Home  Reset",ivory);
        caption(14,534,"F5  Save     F9  Load     H  Hide     Esc  Exit",mint);
    }

    void drawTrain(Game &g,Vulkan &renderer) {
        auto &lab=*g.train;
        auto &body=lab.body();
        auto s=body.accepted();
        auto q=body.last();
        unsigned marks=(q.mesh[0].impulses?1:0)+(q.mesh[1].impulses?2:0);
        if(g.dirty || g.trainAngles!=s.angle || g.trainMarks!=marks) {
            g.frame.geometry=lab.scene(g.style,g.show);
            g.profile.pending.upload+=renderer.upload(g.frame.geometry);
            g.trainAngles=s.angle;
            g.trainMarks=marks;
            g.dirty=false;
        }
        auto f=g.player.forward();
        auto focus=g.gearView==4?Vec{body.recipe().gears[1].pitchRadius(),.42,-.32}:Vec{0,.36,-.26};
        auto eye=focus-f*g.distance;
        preview::Camera camera{};
        camera.daylight=.94f;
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
            caption(x,y,text,color,285);
        };
        auto u=lab.settings();
        auto &r=body.recipe();
        auto inertia=body.inertias();
        for(int i=0;i<3;++i) {
            int x=14+i*355;
            line(x,14,i==1?gold:mint,"%c   /   %u teeth      %+.2f RPM",'A'+i,
                 r.gears[i].teeth-std::popcount(r.cut[i]),s.speed[i]*30/std::numbers::pi);
            line(x,44,ivory,"%.3f kg m2     %.2f J",inertia[i],.5*inertia[i]*s.speed[i]*s.speed[i]);
        }
        line(14,74,mint,"Drive   %s    %+d Nm",u.drive?"ON":"OFF",lab.driveSetting());
        line(369,74,gold,"A %+.2f    C %+.2f Nm",q.middleA*60,q.middleC*60);
        line(724,74,mint,"Load %.0f    Brake %.0f Nm",u.load,u.brake);
        if(GetTickCount64()<g.until) caption(349,106,g.notice,gold);
        for(int i=0;i<2;++i) {
            auto &m=q.mesh[i];
            auto mode=i && !s.seated?"Apart":!q.steps?"Ready":q.held[i]==q.steps?"Retained":
                      q.held[i]?"Mixed":!m.impulses?"Free":!s.speed[i]?"Holding":"Pushing";
            line(i?724:14,376,mint,"%s   %s    %+.1f W",i?"B-C":"A-B",mode,m.workB*60);
        }
        line(369,376,gold,"%s   %.2f s    %s",g.paused?"Paused":g.contactSlow?"Slow":"Live",
                s.time,body.adaptiveEnabled()?"Adaptive":"Geometry");
        line(14,406,ivory,"In %.2f   Return %.2f J",s.supplied,s.returned);
        line(369,406,ivory,"Out %.2f   Brake %.2f J",s.useful,s.brakeHeat);
        line(724,406,ivory,"Loss %.2f   Err %.1g J",s.normalLoss+s.stepLoss,s.residual(inertia));
        caption(14,441,"Fresh train at rest     1 2 3  Middle size     M  Cut B     C  Cut output     I  Adaptive     G  Slide output",mint);
        caption(14,472,"P  Pause     .  Step     T  Slow     Space  Drive     A D  Torque     R  Reverse     X  Stop all",gold);
        caption(14,503,"L  Load     B  Brake     J K  Brake strength     V  View     Drag  Orbit     W S  Zoom",ivory);
        caption(14,534,"Home  Reset     F5  Save     F9  Load     H  Hide     Esc  Exit",mint);
    }

    void drawGears(Game &g,Vulkan &renderer) {
        auto &lab=*g.gearLab;
        auto &pair=lab.body();
        auto p=lab.read();
        auto &m=p.a;
        if(g.dirty || g.lastAngle!=m.radians || g.lastB!=p.angleB ||
           (lab.solver() && g.lastContact!=bool(lab.solver()->last().impulses))) {
            g.frame.geometry=lab.scene(g.style,p,g.show);
            g.profile.pending.upload+=renderer.upload(g.frame.geometry);
            g.lastAngle=m.radians;
            g.lastB=p.angleB;
            g.lastContact=lab.solver() && lab.solver()->last().impulses;
            g.dirty=false;
        }
        auto f=g.player.forward();
        auto focus=g.gearView==4?Vec{(pair.driver().pitchRadius()-pair.driven().pitchRadius())*.5,.42,-.32}
                                :Vec{0,.37,-.19};
        auto eye=focus-f*g.distance;
        preview::Camera camera{};
        camera.daylight=.94f;
        for(int i=0;i<3;++i) {
            camera.forward[i]=float(f[i]);
            camera.eye[i]=float(eye[i]);
        }
        beginHud(renderer.draw(camera,{},{}));
        if(!g.show) return;
        constexpr auto mint=RGB(144,241,213),ivory=RGB(250,244,225),gold=RGB(255,197,111);
        auto line=[&](int x,int y,COLORREF color,const char *fmt,auto...args) {
            char text[160];
            std::snprintf(text,sizeof(text),fmt,args...);
            caption(x,y,text,color,218);
        };
        auto [a,b]=pair.settings();
        double rpm=30/std::numbers::pi;
        if(auto sim=lab.solver()) {
            auto q=sim->last();
            auto s=sim->accepted();
            auto cfg=sim->config();
            double ia=sim->shapeA().rotor.inertia,ib=sim->shapeB().rotor.inertia;
            line(14,14,mint,"A   /   %u teeth     %+.1f RPM",pair.driver().teeth-std::popcount(cfg.missingA),m.omega*rpm);
            line(792,14,gold,"B   /   %u teeth     %+.1f RPM",pair.driven().teeth,p.speedB*rpm);
            line(14,44,ivory,"Missing   %d     I   %.3f",std::popcount(cfg.missingA),ia);
            line(792,44,ivory,"Extra spacing   %.0f mm",cfg.clearance*1000);
            line(14,74,mint,"Drive  %s  %+d Nm",a.drive?"ON":"OFF",lab.driveSetting());
            line(792,74,gold,"To B    %+.2f Nm",q.impulseB*60);
            line(14,104,ivory,"Load %.0f    Brake %.0f Nm",a.load,a.brake);
            line(792,104,ivory,"Load %.0f    Brake %.0f Nm",b.load,b.brake);
            line(14,134,mint,"%s bearings",a.dry?"Dry":a.viscous?"Viscous":"Ideal");
            line(792,134,gold,"Mesh power   %+.1f W",q.workB*60);
            line(14,174,ivory,"Stored A    %.2f J",.5*ia*m.omega*m.omega);
            line(792,174,ivory,"Stored B    %.2f J",.5*ib*p.speedB*p.speedB);
            line(14,204,ivory,"Supplied     %.2f J",m.supplied);
            line(14,234,ivory,"Returned    %.2f J",m.returned);
            line(14,264,mint,"Useful out    %.2f J",m.useful);
            line(792,204,ivory,"Drag + brake    %.2f J",m.bearingHeat+m.brakeHeat);
            line(792,234,ivory,"Contact loss   %.3f J",p.engagementHeat);
            line(792,264,ivory,"Step loss    %.3f J",s.stepLoss);
            line(792,294,gold,"Balance    %+.2g J",s.residual(ia,ib));
            if(q.retained) line(14,304,mint,"%s","Analytical mesh");
            else line(14,304,ivory,"Tick mean    %.1f N",q.normalImpulse*60);
            line(14,364,ivory,"Tooth tests    %u",q.tested);
            line(792,324,ivory,"Projection   %.3g J",s.projectionLoss);
            if(q.impulses) line(14,334,mint,"Peak   A %d    /    B %d",q.toothA,q.toothB);
            line(292,14,mint,"CONTACT   /   %s    %.3f s    %s",g.paused?"Paused":g.contactSlow?"Slow":"Live",
                m.time,!p.engaged?"Apart":q.retained?"Retained":!q.steps?"Ready":q.impulses?(!m.omega && !p.speedB?"Holding":"Pushing"):"Free");
            if(GetTickCount64()<g.until) caption(310,45,g.notice,gold);
            else if(sim->adaptiveEnabled()) caption(350,45,q.retained?"Adaptive   /   Ratio held":"Adaptive   /   Geometry",q.retained?mint:ivory);
            caption(14,441,"I  Adaptive on / off     At rest     M  Cut teeth     C  Spacing     1  Reduction     2  Equal     3  Overdrive",mint);
            caption(14,472,"P  Pause     .  Step     T  Slow     Space  Drive     A D  Torque     R  Reverse     G  Slide B     X  Stop / release",gold);
            caption(14,503,"U  Load A     L  Load B     J K  Brake B     B  Bearings     V  View     Drag  Orbit     W S  Zoom",ivory);
            caption(14,534,"Home  Reset     F5  Save     F9  Load     H  Hide     Esc  Exit",mint);
            return;
        }
        auto r=pair.read(p);
        line(14,14,mint,"A   /   %u teeth     %+.1f RPM",pair.driver().teeth,m.omega*rpm);
        line(792,14,gold,"B   /   %u teeth     %+.1f RPM",pair.driven().teeth,p.speedB*rpm+0.);
        line(14,44,ivory,"Inertia    %.3f kg m2",pair.shapeA().rotor.inertia);
        line(792,44,ivory,"Inertia    %.3f kg m2",pair.shapeB().rotor.inertia);
        line(14,74,mint,"Drive  %s  %+d Nm",a.drive?"ON":"OFF",lab.driveSetting());
        line(792,74,gold,"To B    %+.2f Nm",r.torqueB+0.);
        line(14,104,ivory,"Load %.0f    Brake %.0f Nm",a.load,a.brake);
        line(792,104,ivory,"Load %.0f    Brake %.0f Nm",b.load,b.brake);
        line(14,134,mint,"From drive    %+.1f W",a.drive*m.omega);
        line(792,134,gold,"Mesh power    %+.1f W",r.powerB+0.);
        line(14,174,ivory,"Stored A    %.2f J",r.energyA);
        line(792,174,ivory,"Stored B    %.2f J",r.energyB);
        line(14,204,ivory,"Supplied     %.2f J",m.supplied);
        line(14,234,ivory,"Returned    %.2f J",m.returned);
        line(14,264,mint,"Useful out    %.2f J",m.useful);
        line(792,204,ivory,"Brakes     %.2f J",m.brakeHeat);
        line(792,234,ivory,"Bearings    %.2f J",m.bearingHeat);
        line(792,264,ivory,"Coupling    %.2f J",p.engagementHeat);
        line(792,294,gold,"Balance    %+.2g J",r.residual);
        line(14,304,ivory,"%s bearings",a.dry?"Dry":a.viscous?"Viscous":"Ideal");
        if(p.engaged) line(14,334,mint,"Effective I    %.3f",pair.inertia());
        else line(14,334,gold,"Phase error  %+.2f deg",pair.phaseError(p)*180/std::numbers::pi);
        bool stalled=a.drive && !m.omega && !r.alphaA;
        line(290,14,p.engaged?mint:gold,"GEARS   /   %s   %.2f s    %s    Teeth A/B  %.3f",
            g.paused?"Paused":"Live",m.time,!p.engaged?"Free":stalled?"Stalled":"Engaged",-pair.speedRatio());
        if(GetTickCount64()<g.until) caption(334,45,g.notice,gold);
        else if(std::max(std::abs(m.omega),std::abs(p.speedB))>65) caption(334,45,"High RPM   /   Motion may alias",gold);
        caption(14,472,"P  Pause     Space  Drive     A D  Torque     R  Reverse     G  Slide B     X  Stop / release     V  View",gold);
        caption(14,503,"U  Load A     L  Load B     J K  Brake B     B  Bearings      New trial at rest    1  Reduction    2  Equal    3  Overdrive",ivory);
        caption(14,534,"Drag  Orbit     W S  Zoom     Home  Reset     F5  Save     F9  Load     H  Hide     Esc  Exit",mint);
    }

    void drawMachine(Game &g,Vulkan &renderer) {
        auto &lab=*g.machine;
        auto &shaft=lab.body();
        auto start=Profiler::Clock::now();
        auto m=lab.read();
        double us=Profiler::elapsed(start)*1000;
        g.queryUs+=.08*(us-g.queryUs);
        if (g.dirty || g.lastAngle!=m.radians) {
            g.frame.geometry=lab.scene(g.style,m.radians);
            g.profile.pending.upload+=renderer.upload(g.frame.geometry);
            g.lastAngle=m.radians;
            g.dirty=false;
        }
        auto f=g.player.forward(),eye=shaft.mount().frame.origin-Vec{0,.045,0}-f*g.distance;
        preview::Camera camera{};
        camera.daylight=.94f;
        for (int i=0;i<3;++i) {
            camera.forward[i]=float(f[i]);
            camera.eye[i]=float(eye[i]);
        }
        beginHud(renderer.draw(camera,{},{}));
        if (!g.show) return;
        constexpr auto mint=RGB(144,241,213), ivory=RGB(250,244,225), gold=RGB(255,197,111);
        auto label=[&](int x,int y,int size,COLORREF color,const char *fmt,auto...args) {
            char line[144];
            std::snprintf(line,sizeof(line),fmt,args...);
            caption(x,y,line,color,size);
        };
        auto p=shaft.properties();
        auto u=shaft.settings();
        auto t=mechanics::torques(u,m.omega);
        double rev=m.radians/(2*std::numbers::pi);
        label(14,14,258,gold,"FLYWHEEL   /   %s   %.2f s",g.paused?"Paused":"Live",m.time);
        label(14,44,258,ivory,"%s   /   %.0f mm diameter",lab.wheel(),shaft.parts()[0].radius*2000);
        label(14,74,258,ivory,"%.2f kg     I   %.4f kg m2",p.kg,p.inertia);
        label(14,108,258,mint,"%+.2f RPM     %+.3f rad/s",m.omega*30/std::numbers::pi,m.omega);
        label(14,138,258,mint,"%+.3f rad/s2     %+.2f rev",t.net/p.inertia,rev);
        label(14,172,258,gold,"Drive  %s   %+d Nm    %+.1f W",u.drive?"ON":"OFF",lab.driveSetting(),u.drive*m.omega);
        label(14,202,258,ivory,"%s bearings    %+.2f Nm",lab.support(),t.bearing+0.);
        label(14,232,258,ivory,"Brake  %.0f Nm      Load  %.0f Nm",u.brake,u.load);
        label(14,262,258,mint,"Net torque     %+.2f Nm",t.net);
        label(766,14,244,gold,"ENERGY    /    %.2f J stored",m.energy(p.inertia));
        label(766,44,244,ivory,"Drive supplied    %.2f J",m.supplied);
        label(766,74,244,ivory,"Drive absorbed   %.2f J",m.returned);
        label(766,104,244,mint,"Output  %.2f J    %.1f W",m.useful,std::abs(t.load*m.omega));
        label(766,134,244,ivory,"Brake heat       %.2f J",m.brakeHeat);
        label(766,164,244,ivory,"Bearing heat    %.2f J",m.bearingHeat);
        label(766,194,244,mint,"Residual    %+.2g J",m.residual(p.inertia));
        label(766,228,244,ivory,"Motion query    %.2f us",g.queryUs);
        double range=60;
        for(unsigned i=0;i<g.traceCount;++i)
            range=std::max(range,60*std::ceil(std::abs(g.rpmTrace[i])/60));
        label(766,270,244,mint,"RPM     +/- %.0f       10 s",range);
        RECT panel{766,298,1010,388};
        auto background=CreateSolidBrush(RGB(18,31,32));
        FillRect(dc,&panel,background);
        DeleteObject(background);
        auto oldPen=SelectObject(dc,GetStockObject(DC_PEN));
        SetDCPenColor(dc,RGB(59,86,87));
        for(int x=778;x<=998;x+=44) {
            MoveToEx(dc,x,303,nullptr);
            LineTo(dc,x,384);
        }
        SetDCPenColor(dc,RGB(115,131,125));
        MoveToEx(dc,778,343,nullptr);
        LineTo(dc,998,343);
        SetDCPenColor(dc,mint);
        for(unsigned i=0;i<g.traceCount;++i) {
            int x=998-int((g.traceCount-1-i)*2.2+.5);
            int y=343-int(std::round(40*g.rpmTrace[i]/range));
            if(!i) MoveToEx(dc,x,y,nullptr);
            else LineTo(dc,x,y);
            if(i+1==g.traceCount) {
                RECT tip{x-2,y-2,x+3,y+3};
                FillRect(dc,&tip,static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));
            }
        }
        SelectObject(dc,oldPen);
        if (GetTickCount64()<g.until) caption(340,14,g.notice,gold);
        else if (std::abs(m.omega)>65) caption(340,14,"High RPM   /   Motion may alias",gold);
        caption(14,472,"Space  Drive     A D  Torque     R  Reverse     J K  Brake     X  Stop / release     B  Bearings     L  Load",gold);
        caption(14,503,"At rest     1  Stone     2  Iron     3  Wide iron     4  Twin iron        P  Pause     Home  Reset     F5  Save     F9  Load",ivory);
        caption(14,534,"Arrows or drag  Orbit     W S  Zoom     Rail marks  2 cm     F3  Stats     H  Hide     Esc  Exit",mint);
    }
