// VIEW-11. Directed regular strips plus an explicit sloping cap over a
// survey window. Compare a suffix upload with complete expanded vertices.
void surveyTrial(Raster &r,const fs::path &file,const fs::path &output) {
    clearing::Walker observer;
    auto saved=spatial::save::read(file);
    auto site=clearing::Terrain::restore(saved,observer);
    site.visit(observer,18);
    auto hit=site.target(observer);
    check(bool(hit));
    auto [cx,cy,cz]=hit->cell;
    auto &g=site.world();
    Source land;
    land.centre={64,double(cy),64};
    land.span=66;
    auto pack=[](Vec n,unsigned id) {
        auto v=[](double a){return uint32_t(std::lround(127*a))&255;};
        n=n*(1./length(n));
        return v(n.x)|(v(n.y)<<8)|(v(n.z)<<16)|(id<<24);
    };
    for(int z=-64;z<=64;z++)for(int x=-64;x<=64;x++){
        auto at=[&](int u,int v){return ren_window::read(g,cx+x+u,cz+z+v);};
        auto sample=at(0,0);
        check(sample.material!=Rock::unknown);
        Vec n{at(-1,0).y-at(1,0).y,2.,at(0,-1).y-at(0,1).y};
        land.heights.push_back({sample.y,pack(n,unsigned(sample.material))});
    }
    // Two triangular gables, each with its own material. Same winding
    // and nonintegral ridgeline on both paths. One changes under load.
    auto append=[&](Input &in,bool lowered) {
        while(in.data.size()%4)in.data.push_back(0);
        in.firstException=unsigned(in.data.size()/4);
        auto point=[&](Vec p,unsigned label) {
            for(int j=0;j<3;j++)in.data.push_back(std::bit_cast<uint32_t>(float(p[j])));
            in.data.push_back(label);
            ++in.exceptionCount;
        };
        for(int i:{0,1}){
            double x=58.+11*i,y=land.heights[64*grid+unsigned(x)].height;
            double peak=y+(lowered && i?1.25:5.75);
            auto triangle=[&](Vec a,Vec b,Vec c) {
                unsigned label=pack(cross(b-a,c-a),i?(lowered?1:4):2);
                point(a,label);point(b,label);point(c,label);
            };
            Vec a{x-4,y-1,61},b{x,peak,61},c{x+4,y-1,61},d{0,0,7};
            triangle(a,b,c);triangle(a+d,c+d,b+d);
            for(auto [u,v]:{std::pair{a,b},std::pair{b,c},std::pair{c,a}}) {
                triangle(u,u+d,v);triangle(u+d,v+d,v);
            }
        }
    };
    std::array<Words,6> expanded;
    for(int mode:{3,4,5}) {
        auto base=prepare(land,mode);
        size_t patch=0;
        std::cout<<"mode "<<mode<<" terrain "<<base.bytes();
        for(int state:{0,1}){
            auto in=base;
            append(in,state);
            if(!state)r.reserve(in);
            else patch=in.exceptionCount/2*16;
            r.stage(in);
            for(int i=0;i<3;i++){
                Words pixels;
                auto frame=camera(land,-1.5+i*1.4,false);
                r.draw(in,mode,frame,i==0,&pixels,i==0?patch:0);
                if(mode==3)expanded[3*state+i]=pixels;
                auto compare=[&](const Words &a,const Words &b){
                    for(size_t k=0;k<a.size();k++)if(a[k]!=b[k])for(int shift=0;shift<32;shift+=8)
                        check(std::abs(int((a[k]>>shift)&255)-int((b[k]>>shift)&255))<=1);
                };
                compare(expanded[3*state+i],pixels);
                if(state){
                    Words full;
                    r.draw(in,mode,frame,true,&full);
                    check(full==pixels);
                    unsigned changed=0;
                    for(size_t j=0;j<pixels.size();j++)changed+=pixels[j]!=expanded[i][j];
                    check(changed>100);
                    std::cout<<" changed "<<changed;
                }
                if(!state && mode==3 && i==1) {
                    std::ofstream out(output,std::ios::binary);
                    out<<"P6\n"<<side<<" "<<side<<"\n255\n";
                    for(auto pixel:pixels)out.write(reinterpret_cast<const char *>(&pixel),3);
                    check(bool(out));
                }
            }
        }
        std::cout<<" patch bytes "<<patch<<std::endl;
    }
}
