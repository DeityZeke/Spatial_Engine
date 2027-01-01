// Sectional bench. The short cutaway race represents elapsed travel time.
Scene WheelLab::scene(Style style,bool overlay) const {
    Bench b{{},style==Style::grid};
    b.wideRoom();
    auto &g=wheel.gate();
    constexpr double bed=.115,axis=.605,xGate=-.61;
    double gap=g.lift(),theta=wheel.angle();
    auto bolt=[&](Vec p) {
        b.disk(p,.016,.012,ink,12);
        b.disk(p-Vec{0,0,.009},.010,.014,brass,6);
    };
    b.plate(0,.034,0,1.575,.03,.632,.104,ink);
    b.plate(0,.073,0,1.555,.009,.61,.10,brass);
    b.plate(0,.098,0,1.531,.017,.596,.09,enamel);
    // Mirrored gauge tanks, with an exposed front and water-level marks.
    for(int sign:{-1,1}) {
        double h=wheel.tank(sign==1).kg/(1000*g.setup().area),x=sign*1.074;
        b.box({x,bed+.5,.44},{.784,1,.04},0x173046);
        b.box({x,bed+h*.5,0},{.777,h,.84},0x116ba2);
        for(int i=0;i<10;++i) {
            b.mark({x,bed+h*(i+.5)/10,-.422},0,-.388,.388,h/20,0x0e5080+0x030b09*i);
        }
        b.mark({x,bed+h-.004,-.423},0,-.388,.388,.004,0x93fff3);
        b.quad({x-.389,bed+h+.001,-.42},{x+.389,bed+h+.001,-.42},
               {x+.389,bed+h+.001,.42},{x-.389,bed+h+.001,.42},0x46cfd3);
        for(int edge:{-1,1}) {
            double post=x+.392*edge;
            double y=edge==sign?0:.156;
            b.box({post,bed+.5+y*.5,0},{.024,1-y,.844},0x455460);
            for(double z:{-.44,.44}) {
                b.plate(post,bed+.5+y*.5,z,.033,.5-y*.5,.035,.013,teal);
                b.plate(post,bed+.5+y*.5,z-.036,.013,.5-y*.5,.004,.004,ink);
                for(double yy:{.19,.91}) bolt({post,bed+yy,z-.046});
            }
        }
        for(int j=1;j<20;++j)
            b.mark({x+sign*.337,bed+.05*j,-.427},0,-.026,.026,j%2?.0014:.003,j%5?cream:brass);
        for(double z:{-.44,.44}) {
            b.plate(x,bed+1,z,.434,.024,.034,.011,enamel);
            b.plate(x,bed+1.028,z,.435,.005,.034,.011,brass);
        }
        for(double xx:{x-.39,x+.39}) b.plate(xx,bed+1,0,.038,.024,.46,.01,teal);
    }
    // Open race and stream. A deeper ribbon indicates larger discharge.
    b.plate(0,bed+.06,.255,.71,.06,.022,.01,steel);
    b.plate(0,bed+.012,-.281,.71,.012,.024,.009,brass);
    double flow=g.rate();
    double direction=flow>0?1.:-1.;
    auto [slots,hz]=wheel.channel();
    if(slots) {
        // Aggregate the real packets into slices, newest at the inlet.
        // Keep the tail visible when the gate closes upstream.
        direction=wheel.destination()?1.:-1.;
        auto ribbon=[&](double left,double right,double rate,bool foam) {
            if(!rate) return;
            double h=std::min(.14,.012+.0026*rate);
            double x=direction*(left+right)*.5;
            b.box({x,bed+h*.5,0},{right-left,h,.461},0x148ec2);
            b.quad({x-(right-left)*.5,bed+h+.001,-.23},{x+(right-left)*.5,bed+h+.001,-.23},
                   {x+(right-left)*.5,bed+h+.001,.23},{x-(right-left)*.5,bed+h+.001,.23},0x45d5dd);
            if(foam) for(double z:{-.16,0.,.16}) {
                auto p=Vec{x,bed+h+.003,z};
                b.triangle(p+Vec{direction*.013,0,0},p+Vec{-direction*.01,0,.012},
                           p-Vec{direction*.01,0,.012},cream);
            }
        };
        for(unsigned i=0;i<30;++i) {
            double kg=0;
            unsigned lo=slots*i/30,hi=slots*(i+1)/30;
            for(unsigned j=lo;j<hi;++j) kg+=wheel.packet(j).water.kg;
            bool foam=(i+unsigned(std::fmod(g.seconds()*hz*30/slots,6.)))%6==0;
            ribbon(-.7*(i+1)/30,-.7*i/30,kg*hz/(hi-lo),foam);
        }
        // The short tailrace represents the latest receipt, with no
        // additional storage. The receiving tank already owns this water.
        ribbon(0,.70,std::abs(arrivalRate()),false);
    } else if(flow) {
        double height=std::min(gap,.018+.0023*std::abs(flow));
        b.box({0,bed+height*.5,0},{1.40,height,.461},0x20a3c9);
        for(int lane=-2;lane<=2;++lane) for(int j=0;j<9;++j) {
            double t=std::fmod(g.ledger().grossKg*.017+.033*lane+.15*j+1.35,1.35);
            double x=direction*(t-.675);
            double z=lane*.086;
            b.quad({x-.03,bed+height+.001,z},{x,bed+height+.001,z-.004},
                   {x+.03,bed+height+.001,z},{x,bed+height+.001,z+.004},0x9cfff4);
        }
        if(overlay) for(int i=-3;i<=3;++i) {
            auto p=Vec{i*.17,bed+.029,-.32};
            b.triangle(p+Vec{direction*.027,0,0},p+Vec{-direction*.014,.014,0},
                       p-Vec{direction*.014,.014,0},cream);
        }
    }
    // Flared bearing castings and a shaft carried above the race.
    for(double z:{-.365,.365}) {
        b.plate(0,.157,z,.232,.042,.092,.018,enamel);
        b.plate(0,.206,z,.225,.009,.089,.012,steel);
        b.bearing({0,axis,z});
    }
    b.disk({0,axis,0},.037,1.02,steel,24,theta);
    auto n=b.out.items.size();
    // Twelve iron-bound oak paddles and two spoked rims with open centres.
    for(int i=0;i<12;++i) {
        auto first=b.out.items.size();
        for(int j=0;j<3;++j) {
            b.plate(.324+.053*j,0,0,.026,.013,.208,.009,j==1?0xd4853d:0xb56230);
            b.plate(.324+.053*j,.014,0,.021,.002,.194,.004,0xe49149);
        }
        b.plate(.46,0,0,.009,.017,.22,.007,brass);
        for(int side:{-1,1}) {
            b.plate(.39,0,side*.211,.075,.022,.009,.007,enamel);
            if(i%2==0) {
                b.plate(.199,0,side*.205,.134,.024,.018,.012,teal);
                b.plate(.18,0,side*.225,.095,.008,.003,.003,brass);
            }
            bolt({.353,0,side*.227});
        }
        b.place(first,Rigid::rotation({0,0,1},i*tau/12,{}));
    }
    for(double z:{-.226,.226}) {
        Vec p{0,0,z};
        for(auto sign:{-1,1}) {
            b.band(p,.288,sign*.012,.317,sign*.012,enamel,72);
            b.band(p,.317,sign*.012,.323,sign*.007,brass,72);
            b.band(p,.288,sign*.012,.283,sign*.007,brass,72);
        }
        b.band(p,.323,-.007,.323,.007,steel,72);
        b.band(p,.283,-.007,.283,.007,ink,72);
        b.disk(p,.116,.071,enamel,36);
        b.disk(p,.097,.079,brass,36);
        b.disk(p,.076,.096,steel,24);
        for(int i=0;i<6;++i) bolt(p+polar(i*tau/6,.084,-.042));
    }
    b.place(n,Rigid::rotation({0,0,1},theta,{0,axis,0}));
    // Guided gate with a pointer on the exposed slide.
    b.plate(xGate,bed+gap+.321,0,.025,.321,.266,.012,0xa75326);
    b.plate(xGate,bed+gap+.012,0,.032,.012,.28,.01,brass);
    b.plate(xGate,bed+gap+.32,-.289,.026,.32,.022,.007,teal);
    b.plate(xGate+.055,.49,-.31,.014,.37,.019,.008,steel);
    for(int j=0;j<=7;++j)
        b.mark({xGate+.055,bed+.02*j,-.331},0,-.017,.017,.002,cream);
    b.mark({xGate+.02,bed+gap+.004,-.334},0,-.036,.023,.005,brass);
    if(wheel.linked()) {
        // Open belt drives a rack on the left of the output pinion.
        // Opposing ballast rises as the gate descends.
        double r=wheel.train().winch().radius,x=xGate+r;
        for(double y:{axis-r,axis+r}) b.plate(x*.5,y,-.43,-x*.5,.006,.014,.004,ink);
        b.disk({x,axis,-.381},.026,.26,steel,20);
        b.plate(x,axis,-.27,.124,.035,.025,.015,teal);
        for(double xx:{0.,x}) {
            Vec p{xx,axis,-.449};
            b.disk(p,r,.049,brass,36,theta);
            b.disk(p,r*.84,.059,enamel,36,theta);
            b.mark(p-Vec{0,0,.031},theta,.022,r*.81,.007,cream);
        }
        double t=-gap/r;
        b.disk({x,axis,-.50},.094,.031,steel,36,t);
        b.disk({x,axis,-.518},.081,.008,brass,36,t);
        b.disk({x,axis,-.524},.071,.008,enamel,36,t);
        for(int j=0;j<6;++j) {
            double a=t+tau*j/6;
            b.mark({x,axis,-.529},a,.02,.068,.007,j?teal:cream);
        }
        b.disk({x,axis,-.534},.027,.021,brass,6,t);
        for(int i=0;i<20;++i) {
            auto first=b.out.items.size();
            b.plate(.101,0,0,.010,.007,.015,.004,brass);
            b.place(first,Rigid::rotation({0,0,1},t+tau*i/20,{x,axis,-.5}));
        }
        for(int side:{-1,1}) {
            double xx=x+side*(r+.017),base=axis-.22-side*gap;
            b.plate(xx,base+.21,-.5,.012,.21,.015,.005,steel);
            for(int j=-6;j<6;++j)
                b.plate(xx-side*.01,axis-side*gap+(j+.5)*.032,-.5,.012,.007,.014,.004,silver);
            if(side<0) b.plate(xx,base,-.395,.015,.015,.118,.01,brass);
            else {
                auto first=b.out.items.size();
                for(int j=0;j<int(g.drive().counterKg);++j)
                    b.disk({0,0,-.0023*j},.066,.0022,j%5?steel:brass,18);
                b.disk({0,0,-.0023*g.drive().counterKg},.069,.012,enamel,24);
                b.place(first,Rigid::rotation({1,0,0},-tau/4,{xx,base,-.5}));
            }
        }
    }
    if(wheel.governed()) {
        // Two opposed weights slide along rotating guides. The cam sleeve
        // travels towards the observer as the blade goes down.
        auto rod=[&](Vec a,Vec d,double r,unsigned color) {
            auto mid=(a+d)*.5;
            double span=length(a-d);
            auto z=(d-a)*(1/span);
            auto x=cross(std::abs(z.y)<.9?Vec{0,1,0}:Vec{1,0,0},z);
            x=x*(1/length(x));
            auto start=b.out.items.size();
            b.disk({},r,span,color,10);
            b.place(start,{mid,x,cross(z,x),z});
        };
        double travel=g.setup().travel-gap,collar=-.51-travel;
        double r=wheel.radiusAt(gap),tip=wheel.radiusAt(0)+.035;
        b.disk({0,axis,-.658},.032,.36,steel);
        b.disk({0,axis,collar},.069,.057,enamel);
        for(double dz:{-.029,.029}) b.disk({0,axis,collar+dz},.075,.009,brass);
        b.plate(-.24,axis,collar,.21,.016,.016,.007,wheel.obstructed()?red:teal);
        // Diagonal follower slot and fixed compression spring seat.
        double y=axis-travel;
        for(double dz:{-.022,.022})
            rod({-.444,y-.02,-.49+dz},{-.444,y+.16,-.67+dz},.01,brass);
        b.disk({-.444,axis,collar},.024,.036,wheel.obstructed()?red:silver,16);
        b.plate(-.53,y,-.49,.101,.019,.019,.009,enamel);
        b.plate(xGate,y,-.394,.023,.021,.12,.008,steel);
        b.plate(-.54,.22,-.493,.043,.012,.041,.008,teal);
        b.plate(-.54,.166,-.493,.016,.054,.016,.005,steel);
        rod({-.54,.23,-.493},{-.54,y,-.493},.009,ink);
        auto coil=[&](int i) {
            double t=i/100.;
            return Vec{-.54+.029*std::cos(10*t*tau),.232+t*(y-.25),-.493+.029*std::sin(10*t*tau)};
        };
        for(int i=0;i<100;++i) rod(coil(i),coil(i+1),.005,silver);
        // The blade and opening weight travel in opposite directions.
        // Show the fixed sheaves and the changing free length of each run.
        for(double x:{xGate,-.82}) {
            b.plate(x,.994,-.45,.014,.056,.066,.01,enamel);
            b.disk({x,1.04,-.52},.047,.033,steel,28);
            b.disk({x,1.04,-.54},.036,.011,brass,28);
            b.mark({x,1.04,-.547},-gap/.047,-.031,.031,.004,ink);
            bolt({x,1.04,-.55});
        }
        rod({xGate,1.087,-.52},{-.82,1.087,-.52},.005,ink);
        rod({xGate+.047,1.04,-.52},{xGate+.047,y,-.52},.005,ink);
        double top=.74-gap;
        rod({-.867,1.04,-.52},{-.867,top,-.52},.005,ink);
        auto ballast=b.out.items.size();
        b.disk({0,0,0},.029,.04,brass,16);
        for(int j=0;j<11;++j)
            b.disk({0,0,-.022-j*.011},.062,.011,j%5?steel:brass,20);
        b.place(ballast,Rigid::rotation({1,0,0},-tau/4,{-.867,top,-.52}));
        for(double t:{theta,theta+tau/2}) {
            auto start=b.out.items.size();
            b.plate(tip*.5,0,-.769,tip*.5,.023,.018,.01,enamel);
            for(double side:{-.024,.024})
                b.plate(tip*.5,side,-.785,tip*.5,.004,.008,.004,brass);
            b.plate(tip,0,-.778,.011,.037,.028,.006,steel);
            // A sloping groove travels with the collar. The radial slide
            // pin follows its intersection with the fixed guide plane.
            double base=wheel.governor().radius;
            rod({base,0,collar},{wheel.radiusAt(0),0,collar+.14},.011,brass);
            rod({.047,0,collar},{base,0,collar},.016,teal);
            b.disk({r,0,-.649},.015,.28,silver,12);
            b.plate(r,0,-.782,.032,.036,.026,.008,ink);
            double size=wheel.governor().kg>12?.067:.057;
            for(int i=0;i<12;++i) {
                double a=tau*i/24,v=tau*(i+1)/24;
                b.band({r,0,-.847},size*std::sin(a),size*std::cos(a),
                       i==11?0:size*std::sin(v),size*std::cos(v),
                       i==5 || i==6?brass:0xca632c,24);
            }
            b.disk({r,0,-.847-size},.018,.008,brass,12);
            b.place(start,Rigid::rotation({0,0,1},t,{0,axis,0}));
        }
        b.disk({0,axis,-.803},.058,.087,wheel.braking()?red:brass,32);
        b.disk({0,axis,-.85},.041,.016,enamel,24);
        b.disk({0,axis,-.868},.026,.023,steel,6,theta);
        b.mark({0,axis,-.881},theta,.005,.026,.004,cream);
        return std::move(b.out);
    }
    b.disk({0,axis,-.52},.063,.034,wheel.braking()?red:brass,24,theta);
    b.disk({0,axis,-.542},.038,.024,steel,6,theta);
    b.mark({0,axis,-.555},theta,.006,.035,.006,cream);
    return std::move(b.out);
}
