// World replay for the western metre window. Run with the separate
// survey_rays target. All light and camera changes stay in this process.
void surveyLight(Game &g,Display &display,Vulkan &renderer,
                 const std::filesystem::path &input,const std::filesystem::path &root) {
    auto check=[](bool ok,const char *why) {if(!ok)throw std::runtime_error(why);};
    namespace site=terrain_air_site;
    std::filesystem::create_directories(root);
    auto &t=*g.terrain;
    auto &w=g.player;
    t=Terrain::restore(save::read(input),w);
    g.show=false;
    g.paused=true;
    t.streams=false;
    t.torch=0;
    using Frame=std::vector<unsigned char>;
    auto draw=[&](int mode,std::string label="") {
        t.diagnostic=mode;
        display.draw(g,renderer);
        t.diagnostic=0;
        if(!label.empty())display.save(root/(label+".ppm"));
        auto start=static_cast<unsigned char *>(display.data);
        return Frame(start,start+4*width*height);
    };
    auto compare=[&](std::string label) {
        auto current=draw(0,label);
        auto state=t.checkpoint(w);
        bool grid=t.exact;
        t=Terrain::restore(state,w);
        t.exact=grid;
        t.streams=false;
        t.torch=0;
        auto fresh=draw(0);
        check(current==fresh,"incremental and full survey light differ");
        check(t.checkpoint(w)==state,"lighting changed saved state");
        return current;
    };
    // Direct classification over every interval of the line segment.
    // Unlike the GPU cell walk, intersect all grid planes independently,
    // sort, then ask the geology provider at each midpoint.
    auto clear=[&](Vec from,Vec to) {
        std::array<double,24> crossings{0,1};
        unsigned n=2;
        for(int j=0;j<3;++j) {
            for(double a=std::floor(std::min(from[j],to[j]))+1;a<std::max(from[j],to[j]);++a)
                crossings.at(n++)=(a-from[j])/(to[j]-from[j]);
        }
        std::sort(crossings.begin(),crossings.begin()+n);
        for(unsigned i=1;i<n;++i)if(crossings[i]>crossings[i-1]) {
            auto p=from+(to-from)*(.5*(crossings[i]+crossings[i-1]));
            if(t.materialAt(p)!=Rock::air)return false;
        }
        return true;
    };
    auto probes=[&](double shift) {
        w={{site::aim.x+shift,46.875,site::aim.z},0,0};
        t.exact=true;
        t.lantern=site::aim+Vec{.0625,1.125,-.03125};
        check(t.materialAt(*t.lantern)==Rock::air,"buried light");
        auto data=draw(10);
        int open=0,lit=0,miss=0,skyError=0,cornerError=0;
        for(int z=0;z<128;z++)for(int x=0;x<128;x++) {
            auto p=w.eye+Vec{(x-63.5)/32.,0,(z-63.5)/32.};
            const auto b=data.data()+4*(width*z+x);
            // The cell renderer biases the origin along the normal.
            Vec bias{0,.002,0};
            bool expected=clear(p+bias,*t.lantern+bias);
            lit+=expected;
            miss+=expected!=(b[2]>127);
            bool sky=p.y>=t.world().surface(int(std::floor(p.x)),int(std::floor(p.z)));
            open+=sky;
            skyError+=sky!=(b[1]>127);
            Vec o{std::floor(p.x-.5)+.5,std::floor(p.y-.5)+.5,std::floor(p.z-.5)+.5};
            double sum=0;
            for(int i=0;i<8;++i) {
                auto q=o+Vec{double(i&1),double((i>>1)&1),double(i>>2)};
                double high=t.world().column(int(std::floor(q.x)),int(std::floor(q.z))).top-.5;
                Vec at{q.x,std::min(q.y,high),q.z};
                if(t.materialAt(at)!=Rock::air)
                    sum+=(1-std::abs(p.x-q.x))*(1-std::abs(p.y-q.y))*(1-std::abs(p.z-q.z));
            }
            cornerError+=std::abs(sum*255-b[0])>1;
        }
        std::cout<<"lit "<<lit<<" sky "<<open<<" error lamp/sky/corners "<<miss<<' '<<skyError<<' '<<cornerError<<std::endl;
        check(!skyError && !cornerError && !miss,"dense cave comparison");
        t.lantern.reset();
        return std::pair{lit,open};
    };
    auto cave=[&](std::string label) {
        t.visit(w,19);
        t.exact=false;
        w.eye=site::inside;
        w.pitch=.29;
        w.yaw=.37;
        return compare(label);
    };
    t.visit(w,18);
    auto before=probes(0);
    auto dark=cave("roof");
    t.visit(w,18);
    auto hit=t.target(w);
    check(hit && hit->cell==site::cut,"missing shaft");
    t.excavate(w);
    check(t.materialAt(site::aim)==Rock::air,"roof cut refused");
    auto after=probes(0);
    check(after.first>before.first && after.second==before.second+1024,"blocked aperture");
    auto daylight=cave("open");
    int changed=0,brighter=0;
    for(size_t i=0;i<dark.size();i+=4) {
        changed+=std::abs(int(dark[i])-daylight[i])>2;
        brighter+=int(daylight[i])>dark[i]+2;
    }
    std::cout<<"changed "<<changed<<" brighter "<<brighter<<std::endl;
    check(brighter>100,"no visible sky response");
    for(double delta:{-1.,1.})probes(delta);
    // Move the edge over one more metre, then return that stone from
    // stock. Leave the first cut open during the window eviction trip.
    t.visit(w,18);
    w.eye.x+=1.;
    hit=t.target(w);
    check(hit && hit->cell==Terrain::Cell{-255,47,1269},"second roof cell");
    t.excavate(w);
    auto wide=probes(0);
    check(wide.first>after.first && wide.second==after.second+1024,"second shadow");
    auto expanded=cave("wide");
    check(expanded!=daylight,"unchanged indirect sky");
    t.visit(w,18);
    t.replace(w);
    check(probes(0)==after && cave("")==daylight,"moving boundary left a shadow");
    for(double dx:{-9.,-36.,-138.,-28.,-1.}) {
        w={{site::eye.x+dx,72,site::eye.z},1.55,-.4};
        t.exact=false;
        draw(0);
    }
    check(cave("")==daylight,"revisited shaft changed");
    t.visit(w,18);
    t.replace(w);
    check(probes(0)==before && cave("")==dark,"unrepaired shadow");
    for(int view:{1,2}) {
        t.visit(w,view);
        t.exact=false;
        auto start=w;
        for(int dx:{0,3,10}) {
            w=start;
            w.eye.x+=dx;
            if(t.materialAt(w.eye)!=Rock::air)w.eye.y=t.world().surface(int(std::floor(w.eye.x)),int(std::floor(w.eye.z)))+2.;
            compare((view==1?"high":"mouth")+std::to_string(dx));
            auto pixels=draw(10+view);
            double raw=0,selective=0;
            int mixed=0;
            for(int y=1;y<height;y+=4)for(int x=1;x<width;x+=4) {
                auto b=pixels.data()+4*(width*y+x);
                raw+=std::abs(int(b[2])-b[0])/255.;
                selective+=std::abs(int(b[1])-b[0])/255.;
                mixed+=b[0]>0 && b[0]<255;
            }
            std::cout<<"view "<<view<<" offset "<<dx<<" fractional "<<mixed
                     <<" primary "<<raw<<" selective "<<selective<<std::endl;
            check(mixed>0 && raw<55 && (view==1?selective<raw*.6:selective==raw),
                  "sampled edge coverage outside measured bounds");
        }
    }
}
