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
    for(int b=0;b<side*side*rows;++b) {
        unsigned base=out[out[kind]+b];
        if(!base || b/(side*side)>9)continue;
        Vec corner{double(b%side*8),double(b/400*8),double(b/side%side*8)};
        for(int j=0;j<512;++j) {
            Word &v=out[base+j];
            if(!v || ((v>>18)&255))continue;
            Vec p=corner+Vec{double(j%8),double(j/64),double(j/8%8)};
            Vec centre=p+Vec{.5,.5,.5};
            if(p.y<8 || p.y>=80)continue;
            double dist=1e3,radius=0;
            nearby.clear();
            for(auto &limb:tree.limbs) {
                double d=limb.distance(centre);
                if(d<dist){dist=d;radius=std::max(limb.r,limb.s);}
                if(d<1.25)nearby.push_back(&limb);
            }
            if(dist< -1.72 || radius<2.24 || nearby.empty())continue;
            struct Sample {float d,shade;};
            Sample nodes[125];
            for(int y=0;y<=4;y++)for(int z=0;z<=4;z++)for(int x=0;x<=4;x++) {
                Vec q=p+Vec{x*.25,y*.25,z*.25};
                double d=1e3;
                for(auto limb:nearby)d=std::min(d,limb->distance(q));
                double r=furrow(q,kind)*ramp(8.,12.,q.y)*ramp(80.,61.,q.y);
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
