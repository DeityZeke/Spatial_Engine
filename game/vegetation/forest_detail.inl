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

// Stage only changed cells. Blocks are interleaved across workers because
// the dense root fan concentrates most of the work at the bottom.
struct Incision {unsigned index;std::array<Word,barkStride> tile;};
using Incisions=std::vector<Incision>;
void carveBlocks(const Tree &tree,Species kind,const Words &out,std::vector<Incisions> &changes,
                 unsigned first,unsigned stride) {
    std::vector<const sculpt::Limb*> nearby,candidates;
    // Surface cells in a brick reuse the same lattice faces. Cache the
    // incision at each node within this brick, independent of limb selection.
    std::vector<double> depths(33*33*33);
    for(unsigned b=first;b<changes.size();b+=stride) {
        unsigned base=out[out[kind]+b];
        if(!base)continue;
        std::fill(depths.begin(),depths.end(),-1.);
        Vec corner{double(b%side*8),double(b/400*8),double(b/side%side*8)};
        // The leaf-bearing twigs vastly outnumber the carved limbs. An
        // expanded segment box rejects any that cannot reach this brick's
        // cell centres, including the 1.25-cell collar used below.
        candidates.clear();
        for(auto &l:tree.limbs) {
            double pad=std::max(l.r,l.s)+1.25;
            bool beyond=false;
            for(int a=0;a<3;++a) {
                if(std::max(l.a[a],l.b[a])+pad<corner[a] || std::min(l.a[a],l.b[a])-pad>corner[a]+8.) {
                    beyond=true;break;
                }
            }
            if(!beyond)candidates.push_back(&l);
        }
        if(candidates.empty())continue;
        for(int j=0;j<512;++j) {
            Word v=out[base+j];
            if(!v || ((v>>18)&255))continue;
            Vec p=corner+Vec{double(j%8),double(j/64),double(j/8%8)};
            Vec centre=p+Vec{.5,.5,.5};
            if(p.y<8 || p.y>=120)continue;
            double dist=1e3,radius=0;
            nearby.clear();
            for(auto limb:candidates) {
                double d=limb->distance(centre);
                if(d<dist){dist=d;radius=std::max(limb->r,limb->s);}
                if(d<1.25)nearby.push_back(limb);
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
            valid((v&4095u)!=0);
            changes[b].push_back({base+j,tile});
        }
    }
}
void carve(const Tree &tree,Species kind,Words &out,Words &tiles,bool parallel) {
    // Carved support is 8 <= y < 120. The qualification build takes one lane.
    static_assert(brick==8 && height>=120);
    std::vector<Incisions> changes(side*side*15);
    coldJobs(parallel,[&](unsigned first,unsigned stride){
        carveBlocks(tree,kind,out,changes,first,stride);
    });
    // Publish relative references in the original brick and cell order.
    for(const auto &block:changes) {
        for(const auto &change:block) {
            valid(tiles.size()/barkStride<1048575);
            out[change.index]=Word(1+tiles.size()/barkStride)<<12;
            tiles.insert(tiles.end(),change.tile.begin(),change.tile.end());
        }
    }
}


// A patch repeats through all six faces. Fit in that same periodic space,
// before unioning the leaves (which only keeps one facet per fine cell).
using Samples=std::uint64_t;
Samples bladeSamples(Word facetCode) {
    // 4^3 interior test points per fine cell. These are volume estimates.
    // An empty mask does not exclude slivers thinner than the sample spacing.
    static const auto masks=[] {
        std::array<Samples,8192> lut{};
        for(int c=256;c<8192;++c) {
            double u=double(c&15)/7.5-1.,v=double((c>>4)&15)/7.5-1.;
            double w=1.-std::abs(u)-std::abs(v);
            Vec n=w<0.?Vec{std::copysign(1.-std::abs(v),u),std::copysign(1.-std::abs(u),v),w}:Vec{u,v,w};
            double cut=((c>>8)-16)/17.*sculpt::norm(n);
            for(int i=0;i<64;++i) {
                Vec p{(i%4-1.5)*.25,(i/16-1.5)*.25,(i/4%4-1.5)*.25};
                if(c>=31*256 || dot(p,n)<=cut)lut[c]|=Samples(1)<<i;
            }
        }
        return lut;
    }();
    return masks[facetCode&8191];
}
enum class Fit { original, ordered, prune, turn, space, sun };
struct LeafCounts {
    int blades{},adjusted{},removed{},shaded{},touched{},volume{},overlap{},crowded{};
};
struct Fragment {int index; Word value; double distance;};
struct Blade {
    std::vector<Fragment> cells;
    int volume{},overlap{},crowded{};
    void reset() {cells.clear();volume=overlap=crowded=0;}
    // Allow small contacts at the attachment and ignore sub-sample grazes.
    bool crosses() const {return overlap>32 && 20*overlap>volume;}
    int score(bool spacing) const {return overlap*4+(spacing?crowded:0);}
};

struct SprayPatch {
    Words &out;
    size_t offset;
    std::vector<Samples> occupied;
    std::array<float,32768> best;
    explicit SprayPatch(Words &data):out(data),offset(out.size()),occupied(32768) {
        best.fill(99.f);
        out.resize(offset+sprayStride);
    }
    void put(const Fragment &f) {
        int i=f.index;
        if(f.distance>=best[i])return;
        best[i]=float(f.distance);
        unsigned shift=(i&1)*16;
        auto &pair=out[offset+i/2];
        pair=(pair&~(65535u<<shift))|(f.value<<shift);
    }
    template<class Shape>
    void stamp(Vec a,Vec b,Vec extent,double pigment,Shape sdf,Blade *candidate=nullptr) {
        int low[3],high[3];
        for(int k=0;k<3;k++) {
            low[k]=int(std::floor(std::min(a[k],b[k])-extent[k]-1));
            high[k]=int(std::ceil(std::max(a[k],b[k])+extent[k]+1));
        }
        for(int y=low[1];y<high[1];y++)for(int z=low[2];z<high[2];z++)for(int x=low[0];x<high[0];x++) {
            int i=(x&31)+32*(z&31)+1024*(y&31);
            Vec p{x+.5,y+.5,z+.5};
            double d=sdf(p);
            if(d>.87)continue;
            auto slope=[&](Vec step){return sdf(p+step)-sdf(p-step);};
            Vec g{slope({.11,0,0}),slope({0,.11,0}),slope({0,0,.11})};
            Vec n=dot(g,g)>1.e-10?g*(1./sculpt::norm(g)):Vec{0,1,0};
            Word v=facet(n,-d,pigment);
            if(!v)continue;
            if(candidate) {
                Samples m=bladeSamples(v);
                candidate->volume+=std::popcount(m);
                candidate->overlap+=std::popcount(m&occupied[i]);
                if(occupied[i])candidate->crowded+=std::popcount(m);
                candidate->cells.push_back({i,v,d});
            } else put({i,v,d});
        }
    }
    // Optional experiment. Check the upper half of the local neighbourhood
    // against earlier leaves. A blocked sample biases selection only.
    bool shaded(const Blade &blade) const {
        int covered=0;
        for(size_t j=0;j<blade.cells.size();j+=7) {
            int i=blade.cells[j].index;
            for(int dy=2;dy<=9;++dy) {
                if(occupied[(i+1024*dy)&32767]) {++covered;break;}
            }
        }
        return covered*7>.84*blade.cells.size();
    }
    void accept(const Blade &blade,LeafCounts &s) {
        ++s.blades;
        s.volume+=blade.volume;
        s.overlap+=blade.overlap;
        s.crowded+=blade.crowded;
        s.touched+=blade.crosses();
        for(auto &f:blade.cells) {
            occupied[f.index]|=bladeSamples(f.value);
            put(f);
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

void bakeSprays(Words &out,Fit fit=Fit::space,std::array<LeafCounts,reed> *results=nullptr,
                unsigned only=reed,const Outline *outline=nullptr,Sprays *ledger=nullptr) {
    auto unit=[](Vec v){return v*(1./sculpt::norm(v));};
    Blade blade,trial;
    for(unsigned species=0;species<reed;species++)for(int id=0;id<8;id++) {
        if(only!=reed && species!=only)continue;
        SprayPatch patch(out);
        LeafCounts sink;
        auto &counts=results?(*results)[species]:sink;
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
            patch.stamp(start,tip,{1.,1.,1.},0.,[&](Vec p){return stem.distance(p);});
            if(ledger)ledger->source.push_back({start,axis,side,16.,.65,0.,0});
            auto parent=ledger?unsigned(ledger->source.size()):0;
            int blades=needles?17:weeping?8:6;
            for(int j=0;j<blades;j++) {
                double f=(j+rng()*.65)/blades;
                double scatter=rng()-.5,tilt=rng()-.5;
                double roll=(j%2)*tau*.5+scatter*(needles?2.9:1.45);
                double len=(12.+2.4*rng())*(1.-f*.37);
                double width=(needles?1.08:weeping?1.63:species==ash?2.49:3.24)*(.86+.31*rng());
                double bow=(rng()-.65)*3.8,ink=.22+.78*rng();
                double lean=.45+.95*f;
                if(fit!=Fit::original) {
                    // Flat, alternating redwood combs, radial pine tufts,
                    // and two staggered ranks of shorter fir needles.
                    if(species==redwood) {
                        roll=(j%2)*tau*.5+.43*scatter;width*=.74;len*=.81;lean*=.66;
                    } else if(species==pine) {
                        roll=j*2.39996+.38*scatter;width*=.49;len*=1.14;lean+=.58;
                    } else if(species==fir) {
                        roll=(j%2)*tau*.5+(j%4<2?.49:-.49)+.51*scatter;
                        width*=.65;len*=.78;
                    } else if(species==acacia || species==ash) {
                        roll=(j%2)*tau*.5+.65*scatter;
                        width*=species==acacia?.78:.88;len*=.9;
                    } else if(species==birch) {width*=.82;len*=.8;}
                    if(needles)bow*=.21;
                }
                // Fitting never draws from the generator. Retried blades
                // stay attached to their twig and cannot perturb later buds.
                Shoot chosen{},alternate{};
                auto pose=[&](Blade &b,double turn,double slide) {
                    b.reset();
                    Vec a=start+axis*std::clamp(f*15.+slide,0.,15.9);
                    Vec dir=unit(axis*lean+side*std::cos(roll+turn)+lift*std::sin(roll+turn));
                    Vec span=unit(cross(dir,lift+axis*tilt)),n=cross(span,dir);
                    if(ledger)(&b==&blade?chosen:alternate)={a,dir,span,len,width,bow,parent};
                    auto margin=[&](int i){return std::abs(span[i])*(width+.87)+std::abs(n[i])*(.28*(width+.87)+.27*std::abs(bow)+1.26);};
                    Vec pad{margin(0),margin(1),margin(2)};
                    patch.stamp(a,a+dir*len,pad,ink,[&](Vec p) {
                        Vec r=p-a;
                        double u=dot(r,dir)/len,v=std::abs(dot(r,span));
                        double w=width*4*u*(1.-u);
                        if(outline)w=width*outline->width(u);
                        else if(species==oak)w*=.87+.13*std::cos(22.*u);
                        double h=dot(r,n)-.28*v-bow*u*(1.-u);
                        return std::max({v-w,std::abs(h)-(.21+.18*ramp(.43,0.,v)),-u*len,(u-1.)*len});
                    },&b);
                };
                pose(blade,0,0);
                bool spacing=fit>=Fit::space;
                if(fit>=Fit::turn && (blade.crosses() || (spacing && 4*blade.crowded>blade.volume))) {
                    bool moved=false;
                    for(double sign:{1.,-1.}) {
                        pose(trial,sign*(needles?.43:.63),sign*(needles?.33:.89));
                        if(trial.score(spacing)<blade.score(spacing)) {
                            std::swap(trial,blade);moved=true;
                            if(ledger)chosen=alternate;
                        }
                        if(!blade.score(spacing))break;
                    }
                    counts.adjusted+=moved;
                }
                if(fit>=Fit::prune && blade.crosses()){++counts.removed;continue;}
                if(fit==Fit::sun && blade.crowded && patch.shaded(blade)){++counts.shaded;continue;}
                if(ledger)ledger->source.push_back(chosen);
                patch.accept(blade,counts);
            }
        }
        patch.reduce();
    }
}
