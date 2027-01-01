// Section through the upstream and downstream stores at the front edge.
// The ideal bilateral connection is drawn as two opposed racks with
// equal pinions. The visual teeth follow the lift and add no inertia.
Scene SluiceLab::scene(Style style,bool overlay) const {
    auto &gate=body();
    Bench b{{},style==Style::grid};
    b.wideRoom();
    constexpr double sill=.09,front=-.50,edge=.072;
    double lift=gate.lift(),bottom=sill+lift;
    auto &d=gate.drive();
    auto &s=gate.setup();
    auto stud=[&](Vec c) {
        b.disk(c,.015,.009,ink,12);
        b.disk(c-Vec{0,0,.006},.010,.014,silver,6);
    };
    b.plate(.1,.014,0,1.63,.027,.68,.098,ink);
    b.plate(.1,.049,0,1.61,.008,.66,.094,brass);
    b.plate(.1,.073,0,1.60,.017,.65,.09,enamel);
    b.plate(0,sill+.5,front+.5+s.width*.5,edge,.5,(1-s.width)*.5,.008,steel);

    // Open-front reservoirs. The scales read in 5 cm intervals on both
    // sides, independent of which store is supplying the opening.
    for(int side:{-1,1}) {
        double x=side*(edge+.5),end=side*(edge+1);
        double h=gate.level(side>0);
        b.box({x,sill+.5,.521},{1,.998,.04},0x1e4050);
        b.box({end+side*.02,sill+.5,0},{.039,1,1.02},0x2a4e5c);
        if(h>1e-7) {
            // Derive all colour bands and the meniscus from actual depth.
            b.box({x,sill+h*.5,0},{1,h,1},0x157ebe);
            for(int i=0;i<8;++i) {
                double y=sill+h*i/8;
                b.mark({x,y+h/16,front-.001},0,-.5,.5,h/16,0x095589+i*0x020b09);
            }
            b.mark({x,sill+h-.5*std::min(h,.009),front-.002},0,-.5,.5,
                   .5*std::min(h,.009),0x7ce6df);
            b.quad({x-.5,sill+h+.0004,front},{x+.5,sill+h+.0004,front},
                   {x+.5,sill+h+.0004,.5},{x-.5,sill+h+.0004,.5},0x48cccd);
        }
        for(double z:{-.508,.508}) {
            b.plate(x,sill+1,z,.537,.021,.025,.012,enamel);
            b.plate(x,sill+1.023,z,.538,.005,.027,.012,brass);
            b.plate(end,sill+.5,z,.037,.50,.035,.011,teal);
            b.plate(end,sill+.5,z,.016,.5,.039,.009,ink);
            for(double y:{.039,.957}) stud({end,sill+y,z-.04});
        }
        b.plate(end,sill+1,0,.032,.029,.51,.008,teal);
        for(int j=1;j<20;++j)
            b.mark({end,sill+.05*j,-.55},0,-(j%2?.018:.049),j%2?.018:.049,
                   j%2?.0017:.003,j%10?cream:brass);
        b.plate(side*.113,sill+.68,-.534,.025,.68,.028,.009,steel);
        b.plate(side*.113,sill+.68,-.565,.019,.68,.005,.004,brass);
        for(double y:{.032,.89,1.324}) stud({side*.113,sill+y,-.57});
    }
    // The single throat has negligible inventory. Only the opening below
    // the blade is wet. Flow arrows are instrument overlays.
    double wet=std::min(lift,std::max(gate.level(0),gate.level(1)));
    if(wet>1e-7)
        b.box({0,sill+wet*.5,front+s.width*.5},{2*edge,wet,s.width},0x35bbc7);
    if(overlay && wet>1e-5 && gate.rate()!=0) {
        double sign=gate.rate()>0?1.:-1.;
        double offset=std::fmod(std::abs(gate.ledger().grossKg)*.002,.12);
        double h=std::min(.027,wet*.44);
        for(int i=-4;i<4;++i) {
            Vec p{sign*(i*.12+offset),sill+wet*.5,-.58};
            b.triangle(p+Vec{sign*.029,0,0},p+Vec{-sign*.012,h,0},p-Vec{sign*.012,h,0},cream);
        }
    }

    // Slatted oak gate, iron cheek plates and a solid brass cutting edge.
    b.plate(0,bottom+.5,front+s.width*.5,.054,.50,s.width*.5,.01,ink);
    for(int i=0;i<10;++i) {
        double y=bottom+.05+i*.10;
        b.plate(0,y,front+s.width*.5,.056,.047,s.width*.5+.008,.005,0x99512e + (i%3)*0x0c0601);
        b.plate(0,y,front-.012,.062,.046,.016,.005,0xbd733c+(i%3)*0x070403);
        stud({0,y,front-.032});
    }
    for(double y:{bottom+.012,bottom+.98}) {
        b.plate(0,y,front+s.width*.5,.068,.012,s.width*.5+.031,.003,brass);
        b.plate(0,y,-.538,.092,.012,.012,.004,ink);
    }
    for(int i=0;i<=12;++i) {
        double y=sill+i*.025;
        b.mark({-.116,y,-.573},0,-.021,i%4?.013:.042,i%4?.0018:.003,cream);
    }
    if(overlay) b.triangle({-.098,bottom,-.591},{-.05,bottom+.019,-.591},{-.05,bottom-.019,-.591},brass);
    // This stop engages the external slide and never fills the throat.
    b.disk({.114,sill+.085,-.575},.016,.012,ink,18);
    if(d.stop) {
        Vec pin{.114,sill+d.stop-.015,-.595};
        b.plate(.094,pin.y,-.557,.055,.015,.041,.01,red);
        b.disk(pin,.033,.034,red,12);
        b.disk(pin-Vec{0,0,.025},.019,.016,cream,6);
    }

    constexpr double pitch=.032,r=20*pitch/tau,axle=1.442,span=1.24,rackZ=-.636;
    constexpr double outer=span+2*r;
    // Two cast bearings on a common head rail. The returning belt runs
    // above the water, behind the sliding teeth.
    b.plate(.70,1.039,-.16,.904,.018,.083,.019,enamel);
    b.plate(.70,1.059,-.16,.895,.006,.077,.018,brass);
    b.plate(span+.326,.553,-.16,.036,.467,.056,.012,teal);
    b.plate(span+.326,.133,-.16,.069,.047,.078,.015,ink);
    b.plate(span+.326,.175,-.16,.059,.012,.067,.012,brass);
    for(double y:{axle-r,axle+r})
        b.plate(r+span*.5,y,-.344,span*.5,.008,.043,.006,ink);
    for(int side:{0,1}) {
        double x=r+side*span;
        Vec centre{x,axle,rackZ};
        double phase=-lift/r;
        b.bearing({x,axle,-.16});
        b.disk({x,axle,(rackZ-.16)/2},.028,-.16-rackZ,steel,20);
        b.disk({x,axle,-.344},r,.08,enamel,36);
        b.disk(centre,.096,.067,brass,40,phase);
        b.disk(centre,.084,.075,ink,40,phase);
        b.disk(centre,.068,.079,teal,40,phase);
        for(int j=0;j<20;++j) {
            double a=phase+j*tau/20;
            auto n=b.out.items.size();
            b.plate(.101,0,0,.009,.007,.032,.003,brass);
            b.place(n,Rigid::rotation({0,0,1},a,centre));
            if(j%4==0) b.mark(centre-Vec{0,0,.041},a,.024,.080,.007,j?steel:cream);
        }
        b.disk(centre,.032,.092,brass,20,phase);
        b.disk(centre,.018,.11,silver,6,phase);
        double rack=side?outer:0,sign=side?1:-1;
        double bottomRack=axle-.391+(side?s.travel-lift:lift);
        b.plate(rack+sign*.018,bottomRack+.245,rackZ,.011,.245,.024,.005,steel);
        b.plate(rack+sign*.018,bottomRack+.011,(rackZ-.511)/2,.018,.011,.084,.008,brass);
        for(int j=-12;j<=2;++j) {
            double y=axle+sign*phase*r+(j+.5)*pitch;
            if(side) y+=.288; // nine tooth pitches, matched to the opposite rack
            b.plate(rack+sign*.006,y,rackZ,.013,.007,.022,.003,silver);
        }
        if(!side) continue;
        // The stack moves by the same distance as the gate, in opposition.
        double top=.893-lift;
        auto n=b.out.items.size();
        b.disk({0,0,(bottomRack+top)*.5},.018,bottomRack-top+.02,steel,16);
        b.band({},.117,top-.02,.026,top+.032,brass,32);
        double bottomWeight=top-.02-.011*d.counterKg;
        b.disk({0,0,(bottomWeight+top-.02)*.5},.119,.011*d.counterKg,ink,24);
        for(int j=0;j<int(d.counterKg);++j) {
            double y=top-.02-.011*j;
            b.band({},.125,y-.010,.125,y,j%5?steel:brass,24);
        }
        b.disk({0,0,bottomWeight-.014},.128,.028,enamel,24);
        b.disk({0,0,bottomWeight-.034},.103,.012,brass,24);
        b.place(n,Rigid::rotation({1,0,0},-tau/4,{rack+.018,0,-.511}));
    }
    if(auto w=shaft()) {
        auto &p=gears();
        b.gear(p.driver(),p.shapeA(),w->angle(),0,false,w->winch().ratio()==1?.8:.42);
        b.gear(p.driven(),p.shapeB(),p.accepted().angleB+w->outputAngle(),0,true,
               w->winch().ratio()==1?.8:1.);
        double x=p.driver().mount.frame.origin.x;
        b.plate(x,axle-.189,-.28,.039,.196,.05,.012,enamel);
        b.plate(x,1.046,-.28,.075,.018,.070,.015,steel);
        b.disk({x,axle,-.29},.049,.123,brass,24);
        b.disk({x,axle,-.58},.015,.615,steel,24);
        b.disk({r,axle,-.763},.015,.16,steel,24);
        b.disk({r,axle,-.841},.023,.014,brass,6,w->outputAngle());
        // Cast crank with an inset stripe, raised cheek and turned grip.
        auto n=b.out.items.size();
        b.disk({},.036,.042,w->brakeTorque()?red:enamel,24);
        b.plate(.074,0,0,.074,.021,.014,.011,teal);
        b.plate(.074,0,-.014,.054,.006,.003,.002,brass);
        b.disk({0,0,-.022},.020,.012,brass,6);
        b.disk({.144,0,0},.026,.038,teal,24);
        b.disk({.144,0,-.054},.012,.091,silver,16);
        for(int j=0;j<8;++j)
            b.disk({.144,0,-.075-.013*j},.018+.003*std::sin(j*tau/14),.013,
                   j==0 || j==7?brass:j%2?0x994428:0xb05a2f,20);
        b.place(n,Rigid::rotation({0,0,1},w->angle(),{x,axle,-.88}));
    }
    return std::move(b.out);
}
