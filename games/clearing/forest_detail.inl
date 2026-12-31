// Local shape-1 cuts for secondary relief. One 16-bit record stores an
// octahedral normal, a plane offset and a recess / pigment grade. Zero is
// empty. A saturated offset fills the subcell. Same representation on leaves.
Word facet(Vec n,double depth,double shade) {
    double norm=std::abs(n.x)+std::abs(n.y)+std::abs(n.z);
    if(depth<=-.5*norm)return 0;
    Word cut=depth>=.5*norm?31:Word(std::clamp(16.+std::round(depth*17.),1.,30.));
    auto axis=[&](double a,double b){
        double v=n.z<0?std::copysign(1.-std::abs(b)/norm,a):a/norm;
        return Word(std::round(7.5+7.5*v));
    };
    return axis(n.x,n.y)|(axis(n.y,n.x)<<4)|(cut<<8)|
           (Word(std::clamp(std::round(7*shade),0.,7.))<<13);
}

// Distort long flutes into broken plates. Across a root fan the same angular
// channels run along the roots. Short cuts separate adjacent scales of bark.
double furrow(Vec p,Species kind) {
    double x=p.x-80,z=p.z-80,y=p.y;
    double a=std::atan2(z,x),h=y-.58*std::hypot(x,z);
    double u=x+.71*z,v=z-.71*x;
    double drift=noise(u,h*.37,3.7,112+kind)+.53*noise(v,h*.44,2.,222);
    double grain=noise(u,v+h*.25,.76,111)+.52*noise(v,h*.33,.43,102);
    if(kind==birch) {
        double split=std::abs(std::sin(y*1.6+drift+1.4*noise(u,y,3.,721)+.22*grain));
        return .025+.39*ramp(.66,0.,split)*ramp(-.12,.23,noise(v,y,1.78,112))+.025*grain;
    }
    double deep=kind==redwood?1.:kind==oak?.91:kind==ash?.65:.77;
    double plate=kind==redwood?.19:kind==pine?.55:.4;
    double around=(kind==redwood?14.:kind==oak?11.:9.)*a;
    double twist=1.57*drift+.17*grain+.042*h;
    double seam=std::abs(std::sin(around+twist));
    double fine=std::abs(std::sin(around*2.+2.1*twist+1.4+.84*drift));
    double crack=std::abs(std::sin(plate*h+1.8*noise(u,v,4.2,534)+.29*grain));
    double trench=ramp(.78,.03,seam)*(.70+.43*noise(u,h,4.1,753));
    double chip=ramp(.57,0.,crack)*ramp(-.5,.31,drift);
    double d=.07+.16*grain+.37*ramp(.68,.0,fine)+std::max(.89*trench,.52*chip);
    return deep*std::clamp(d,0.,1.18);
}

void carve(const Tree &tree,Species kind,Words &out,Words &tiles) {
    std::vector<const sculpt::Limb*> nearby;
    // Surface cells in a brick reuse the same lattice faces. Cache the
    // incision at each node within this brick, independent of limb selection.
    std::vector<double> depths(33*33*33);
    for(int b=0;b<side*side*rows;++b) {
        unsigned base=out[out[kind]+b];
        if(!base || b/(side*side)>14)continue;
        std::fill(depths.begin(),depths.end(),-1.);
        Vec corner{double(b%side*8),double(b/400*8),double(b/side%side*8)};
        for(int j=0;j<512;++j) {
            Word &v=out[base+j];
            if(!v || ((v>>18)&255))continue;
            Vec p=corner+Vec{double(j%8),double(j/64),double(j/8%8)};
            Vec centre=p+Vec{.5,.5,.5};
            if(p.y<8 || p.y>=120)continue;
            double dist=1e3,radius=0;
            nearby.clear();
            for(auto &limb:tree.limbs) {
                double d=limb.distance(centre);
                if(d<dist){dist=d;radius=std::max(limb.r,limb.s);}
                if(d<1.25)nearby.push_back(&limb);
            }
            if(dist< -1.72 || radius<2.24 || nearby.empty())continue;
            int origin=4*(j%8+33*(j/8%8)+1089*(j/64));
            struct Sample {float d,shade;};
            Sample nodes[125];
            for(int y=0;y<=4;y++)for(int z=0;z<=4;z++)for(int x=0;x<=4;x++) {
                Vec q=p+Vec{x*.25,y*.25,z*.25};
                double d=1e3;
                for(auto limb:nearby)d=std::min(d,limb->distance(q));
                double &r=depths[origin+x+33*z+1089*y];
                if(r<0.)r=furrow(q,kind)*ramp(8.,12.,q.y)*ramp(120.,68.,q.y);
                nodes[x+5*z+25*y]={float(d+r),float(r)};
            }
            std::array<Word,barkStride> tile{v};
            for(int y=0;y<4;y++)for(int z=0;z<4;z++)for(int x=0;x<4;x++) {
                auto cell=nodes+x+5*z+25*y;
                Vec g{};
                double mean=0,tone=0;
                for(int k=0;k<8;k++) {
                    auto [d,shade]=cell[(k&1)+5*((k>>1)&1)+25*(k>>2)];
                    mean+=d;tone+=shade;
                    g=g+Vec{k&1?1.:-1.,k&4?1.:-1.,k&2?1.:-1.}*d;
                }
                double len=sculpt::norm(g);
                Vec n=len>1e-7?g*(1./len):Vec{0,1,0};
                Word micro=facet(n,-mean*.5/std::max(.35,len),tone*.14);
                tile[1+8*y+2*z+x/2]|=micro<<(16*(x&1));
            }
            if(std::all_of(tile.begin()+1,tile.end(),[](Word w){
                return (w&0x1f001f00u)==0x1f001f00u;
            }))continue;
            // A normalized unit vector can never encode both X and Y as
            // -1. Reserve that pair as a one-based relative block reference.
            valid((v&4095u)!=0 && tiles.size()/barkStride<1048575);
            v=Word(1+tiles.size()/barkStride)<<12;
            tiles.insert(tiles.end(),tile.begin(),tile.end());
        }
    }
}


// A 4x4x4 cell canopy patch references a small stand of folded leaf blades.
// Wrap the stamps through every face so the border gets the same coverage
// as the middle. Otherwise horizontal slices show through a stand of trees.
struct SprayPatch {
    Words &out;
    size_t offset;
    std::array<float,32768> best;
    explicit SprayPatch(Words &data):out(data),offset(out.size()) {
        best.fill(99.f);
        out.resize(offset+sprayStride);
    }
    template<class Shape>
    void stamp(Vec a,Vec b,double extent,double pigment,Shape sdf){
        int low[3],high[3];
        for(int k=0;k<3;k++){
            low[k]=int(std::floor(std::min(a[k],b[k])-extent-1));
            high[k]=int(std::ceil(std::max(a[k],b[k])+extent+1));
        }
        for(int y=low[1];y<high[1];y++)for(int z=low[2];z<high[2];z++)for(int x=low[0];x<high[0];x++) {
            int i=(x&31)+32*(z&31)+1024*(y&31);
            Vec p{x+.5,y+.5,z+.5};
            double d=sdf(p);
            if(d>.87 || d>=best[i])continue;
            auto slope=[&](Vec step){return sdf(p+step)-sdf(p-step);};
            Vec g{slope({.11,0,0}),slope({0,.11,0}),slope({0,0,.11})};
            Vec n=dot(g,g)>1.e-10?g*(1./sculpt::norm(g)):Vec{0,1,0};
            Word v=facet(n,-d,pigment);
            if(!v)continue;
            best[i]=float(d);
            unsigned shift=(i&1)*16;
            auto &pair=out[offset+i/2];
            pair=(pair&~(65535u<<shift))|(v<<shift);
        }
    }
    // At intermediate distances a single slanted slab represents a group
    // of blades. Retain an actual leaf orientation and pigment per group.
    void reduce() {
        for(int b=0;b<64;b++) {
            int start=8*(b%4)+256*((b/4)%4)+8192*(b/16);
            double nearest=1e3;
            Word pick=0;
            for(int j=0;j<512;j++) {
                int x=j%8,z=j/8%8,y=j/64;
                int i=start+x+z*32+y*1024;
                Word v=(out[offset+i/2]>>(16*(i&1)))&65535;
                if(!v || (v>>13)==0)continue;
                double r=sq(x-3.5)+sq(y-3.5)+sq(z-3.5);
                if(r<nearest){pick=v;nearest=r;}
            }
            out[offset+16384+b]=pick;
        }
    }
};

void bakeSprays(Words &out) {
    auto unit=[](Vec v){return v*(1./sculpt::norm(v));};
    for(unsigned species=0;species<reed;species++)for(int id=0;id<8;id++) {
        SprayPatch patch(out);
        bool needles=species==pine || species==fir || species==redwood;
        bool weeping=species==willow;
        Random rng{mix(193u+species*119u+id)};
        for(int k=0;k<8;k++) {
            double az=tau*rng();
            Vec axis=unit(radial(az,weeping?.27:1.,weeping?-1.:needles?-.6+.85*rng():-.44+1.32*rng()));
            Vec side=radial(az+tau*.25,1.,0.);
            Vec lift=cross(side,axis);
            Vec centre{16.*((k&1)+rng()),16.*(((k>>1)&1)+rng()),16.*((k>>2)+rng())};
            Vec start=centre-axis*10.,tip=centre+axis*6.;
            sculpt::Limb stem{start,tip,.65,.29};
            patch.stamp(start,tip,1.,0.,[&](Vec p){return stem.distance(p);});
            int blades=needles?17:weeping?8:6;
            for(int j=0;j<blades;j++) {
                double f=(j+rng()*.65)/blades;
                Vec a=start+axis*(f*15.);
                double roll=(j%2)*tau*.5+(rng()-.5)*(needles?2.9:1.45);
                Vec dir=unit(axis*(.45+.95*f)+side*std::cos(roll)+lift*std::sin(roll));
                Vec span=unit(cross(dir,lift+axis*(rng()-.5)));
                Vec n=cross(span,dir);
                double len=(12.+2.4*rng())*(1.-f*.37);
                double width=(needles?1.08:weeping?1.63:species==ash?2.49:3.24)*(.86+.31*rng());
                double bow=(rng()-.65)*3.8;
                patch.stamp(a,a+dir*len,width+2.,.22+.78*rng(),[&](Vec p) {
                    Vec r=p-a;
                    double u=dot(r,dir)/len,v=std::abs(dot(r,span));
                    double edge=4*u*(1.-u);
                    double w=width*edge;
                    if(species==oak)w*=.87+.13*std::cos(22.*u);
                    // A folded sheet with a raised central rib and a pointed tip.
                    double h=dot(r,n)-.28*v-bow*u*(1.-u);
                    return std::max({v-w,std::abs(h)-(.21+.18*ramp(.43,0.,v)),-u*len,(u-1.)*len});
                });
            }
        }
        patch.reduce();
    }
}
