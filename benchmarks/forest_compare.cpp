// Standalone WQ7 visual qualification. Include the production generator here
// to read its private authoring primitives without exporting a game API.
// Link only landscape_fixture. The reference below never calls Field, the
// generator's distance functions, or its cell-centre projection code.
#include "../game/vegetation/forest.cpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string_view>

namespace {
using namespace clearing::forest;
constexpr int rays=4, pixels=2, span=224, sidePixels=span*pixels, samples=span*rays;
static_assert(rays%pixels==0 && width==160 && height==224 && brick==8);
constexpr int ground=12;
constexpr double empty=-1.e6;
struct Surface {
    double front=empty;
    Vec normal{};
    unsigned pigment{};
};
using Image=std::vector<Surface>;
struct Camera {
    const char *name;
    int u,v,w;
    Vec project(Vec p) const {return {p[u],p[v],p[w]};}
    int bottom() const {return v==1?ground:-32;}
};
constexpr Camera views[]={{"front",0,1,2},{"side",2,1,0},{"top",0,2,1}};
Vec unit(Vec p){return p*(1./std::sqrt(dot(p,p)+1.e-30));}

// The eye is at positive infinity along w. Solve the visible surface
// analytically per primitive before taking the frontmost hit of the union.
Image reference(Camera view,const Tree &tree) {
    Image image(samples*samples);
    auto raster=[&](Vec a,Vec b,Vec r,unsigned hue,auto intersect) {
        int x0=int(std::floor((std::min(a.x,b.x)-r.x+32)*rays));
        int x1=int(std::ceil((std::max(a.x,b.x)+r.x+32)*rays));
        int y0=int(std::floor((std::min(a.y,b.y)-r.y-view.bottom())*rays));
        int y1=int(std::ceil((std::max(a.y,b.y)+r.y-view.bottom())*rays));
        if(x0<0 || x1>samples || (view.v!=1 && y0<0) || y1>samples)
            throw std::runtime_error("Model reaches outside the comparison frame");
        for(int j=std::max(0,y0);j<y1;++j)for(int i=x0;i<x1;++i) {
            auto &s=image[i+j*samples];
            auto accept=[&](double z,Vec n) {
                if(z>s.front && (view.w!=1 || z>=ground))s={z,unit(n),hue};
            };
            intersect(Vec{(i+.5)/rays-32.,(j+.5)/rays+view.bottom(),0},accept);
        }
    };
    for(auto &spray:tree.leaves) {
        Vec c=view.project(spray.centre),r=view.project(spray.radius);
        raster(c,c,r,spray.hue,[&](Vec p,auto accept){
            double u=(p.x-c.x)/r.x,v=(p.y-c.y)/r.y,h=1-u*u-v*v;
            if(h>=0)accept(c.z+r.z*std::sqrt(h),{u/r.x,v/r.y,std::sqrt(h)/r.z});
        });
    }
    for(auto &limb:tree.limbs) {
        Vec a=view.project(limb.a),b=view.project(limb.b),axis=unit(b-a);
        double len=dot(b-a,axis),k=(limb.s-limb.r)/len,R=std::max(limb.r,limb.s);
        raster(a,b,{R,R,R},0,[&](Vec p,auto accept){
            // For a taper, the radial distance at axial height h is r+k*h.
            // Solve |p-a|^2 - h^2 = (r+k*h)^2 with z as the unknown.
            Vec v{p.x-a.x,p.y-a.y,0};
            double h=dot(v,axis),r=limb.r+k*h;
            double A=1-axis.z*axis.z*(1+k*k),B=-axis.z*(h+r*k),C=dot(v,v)-h*h-r*r;
            auto sideHit=[&](double z) {
                double t=h+axis.z*z;
                if(t>=0 && t<=len)accept(a.z+z,Vec{v.x,v.y,z}-axis*(t+k*(limb.r+k*t)));
            };
            double disc=B*B-A*C;
            if(std::abs(A)<1.e-12) {
                if(std::abs(B)>1.e-12)sideHit(-C/(2*B));
            } else if(disc>=0) {
                sideHit((-B+std::sqrt(disc))/A);
                sideHit((-B-std::sqrt(disc))/A);
            }
            for(int end=0;end<2;end++) {
                Vec c=end?b:a;
                double x=p.x-c.x,y=p.y-c.y,radius=end?limb.s:limb.r;
                double d=radius*radius-x*x-y*y;
                if(d<0)continue;
                for(double z:{std::sqrt(d),-std::sqrt(d)}) {
                    Vec n{x,y,z};
                    if(dot(axis,n)*(end?1:-1)>=0)accept(c.z+z,n);
                }
            }
        });
    }
    return image;
}

// Decode the published sparse directory. Each near-view boundary voxel is
// a unit cube intersected with one oriented, quantized half-space.
Image decoded(Camera view,Species species,const Library &lib) {
    Image image(samples*samples);
    const auto &w=lib.words;
    unsigned count=0;
    for(int block=0;block<20*20*28;++block) {
        auto base=w.at(w.at(species)+block);
        if(!base)continue;
        for(int q=0;q<512;++q) {
            auto word=envelope(w,species,w.at(base+q));
            if(!word)continue;
            ++count;
            int y=block/400*8+q/64;
            if(y<ground)continue;
            int x=(block%20)*8+q%8,z=(block/20%20)*8+q/8%8;
            Vec pos=view.project({double(x),double(y),double(z)});
            auto normal=[&](int shift){return double((word>>shift)&63)-31.5;};
            Vec n=unit(view.project({normal(0),normal(6),normal(12)}));
            int code=int(word>>26);
            int start=rays*(int(pos.x)+32+samples*(int(pos.y)-view.bottom()));
            for(int j=0;j<rays;++j)for(int i=0;i<rays;++i) {
                double depth=1.;
                if(code) {
                    double bound=(code-32)/36.-n.x*((i+.5)/rays-.5)-n.y*((j+.5)/rays-.5);
                    // No component of a decoded half-integral normal is zero.
                    if(bound<-.5*std::abs(n.z))continue;
                    if(n.z>0)depth=std::min(1.,.5+bound/n.z);
                }
                auto &s=image[start+i+j*samples];
                if(pos.z+depth>s.front)s={pos.z+depth,n,(word>>18)&255};
            }
        }
    }
    auto &report=lib.report[species];
    if(count!=unsigned(report.wood+report.leaves))throw std::runtime_error("Cell count mismatch");
    return image;
}

// Check the authored skeleton, separately from coverage after clipping.
// A shoot may emerge partway along a limb. Terminal leaves must have an
// actual stem endpoint and each stem must trace back to the trunk.
void checkBranches(const Tree &tree) {
    size_t trunk=2*tree.tips.size();
    if(tree.limbs.at(trunk).a!=Vec{80,1,80})throw std::runtime_error("Missing trunk");
    auto first=tree.limbs.begin()+trunk;
    for(auto it=first;it!=tree.limbs.end();++it) {
        if(it->a==it->b || it->r<=0. || it->s<=0.)throw std::runtime_error("Invalid branch");
        if(it==first)continue;
        auto supports=[&](const sculpt::Limb &l) {
            Vec axis=l.b-l.a;
            double t=std::clamp(dot(it->a-l.a,axis)/dot(axis,axis),0.,1.);
            return length(it->a-(l.a+axis*t))<1.e-8;
        };
        if(std::none_of(first,it,supports))throw std::runtime_error("Disconnected branch");
    }
    for(auto &spray:tree.leaves) {
        if(std::none_of(first,tree.limbs.end(),[&](auto &l){return l.b==spray.centre;}))
            throw std::runtime_error("Unsupported spray");
    }
}

// Hold the view and the original leaf-facing rays fixed. A newly uncovered
// shoot and a newly unobstructed opening are distinct observations. Measure
// the same parent surfaces as --check, before near leaf perforation.
int densityStudy() {
    using Clock=std::chrono::steady_clock;
    std::cout<<"model,species,quarters,limbs,sprays,wood_cells,leaf_cells,blocks,"
               "library_B,bake_ms,view,silhouette,wood_visible,legacy_leaf_rays,"
               "now_clear,now_wood\n";
    std::array<std::vector<bool>,3*reed> canopy;
    auto trial=[&](Crown level,const char *label) {
        auto start=Clock::now();
        Library lib(false,level);
        double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        unsigned i=0;
        for(auto view:views)for(int k=0;k<reed;++k) {
            auto &mask=canopy.at(i++);
            auto image=decoded(view,Species(k),lib);
            auto &s=lib.report[k];
            if(level==Crown::legacy)mask.resize(image.size());
            unsigned silhouette=0,wood=0,prior=0,gaps=0,revealed=0;
            for(size_t j=0;j<image.size();++j) {
                bool hit=image[j].front!=empty;
                bool leaf=image[j].pigment!=0;
                if(level==Crown::legacy)mask[j]=leaf;
                silhouette+=hit;
                wood+=hit && !leaf;
                if(!mask.at(j))continue;
                ++prior;gaps+=!hit;revealed+=hit && !leaf;
            }
            Tree tree(Species(k),level);
            if(view.w==2 && !tree.legacy)checkBranches(tree);
            std::cout<<label<<','<<names[k]<<','<<(tree.legacy?0:tree.quarters)
                     <<','<<s.limbs<<','<<s.sprays<<','<<s.wood<<','<<s.leaves<<','<<s.blocks
                     <<','<<lib.words.size()*sizeof(Word)<<','<<ms<<','<<view.name<<','<<silhouette
                     <<','<<wood<<','<<prior<<','<<gaps<<','<<revealed<<'\n';
        }
    };
    trial(Crown::legacy,"legacy");
    for(auto q:{Crown::quarter,Crown::half,Crown::threeQuarters,Crown::full})trial(q,"forks");
    trial(Crown::selected,"selected");
    return 0;
}

constexpr Vec paper{248,248,243},both{188,204,199},loss{201,67,27},gain{0,93,176};
Vec shade(Surface s,Species kind) {
    if(s.front==empty)return paper;
    constexpr Vec foliage[]={{103,150,54},{178,164,55},{41,116,86},{117,161,53},
                              {57,128,83},{223,127,31},{43,107,95},{161,144,54}};
    Vec base=s.pigment?foliage[kind]*(.87+.29*s.pigment/220.)
                       :kind==birch?Vec{199,191,164}:Vec{131,81,48};
    double sun=std::max(0.,dot(s.normal,{-.48,.72,.5}));
    return base*(.53+.13*s.normal.y+.61*sun);
}
// Minimal uncompressed 24-bit BMP for the optional Windows sheet formatter.
struct Plate {
    static constexpr int width=3*sidePixels,height=8*sidePixels;
    std::vector<unsigned char> bgr=std::vector<unsigned char>(width*height*3);
    void set(int x,int y,Vec c){
        for(int i=0;i<3;++i)bgr[(x+width*y)*3+2-i]=
            static_cast<unsigned char>(std::clamp(std::round(c[i]),0.,255.));
    }
    void save(const std::filesystem::path &file) const {
        std::ofstream out(file,std::ios::binary);
        out.exceptions(std::ios::failbit|std::ios::badbit);
        auto emit=[&](unsigned word,int n=4){for(int i=0;i<n;++i)out.put(char(word>>(8*i)));};
        out<<"BM";emit(54+bgr.size());emit(0);emit(54);emit(40);emit(width);emit(height);
        emit(1,2);emit(24,2);emit(0);emit(bgr.size());emit(0);emit(0);emit(0);emit(0);
        out.write(reinterpret_cast<const char*>(bgr.data()),bgr.size());
    }
};
// Independent integer octahedron decode and a complete census of the
// subcell samples. In particular, sharing a parent cell need not mean a hit.
bool verifyLeafSamples() {
    for(int code=1;code<=31;code++)for(int i=0;i<256;i++) {
        int x=(i%16)*2-15,y=(i/16)*2-15,z=15-std::abs(x)-std::abs(y);
        if(z<0){x+=x>0?z:-z;y+=y>0?z:-z;}
        double length=std::sqrt(double(x*x+y*y+z*z));
        auto mask=bladeSamples((code<<8)|i);
        for(int k=0;k<64;k++) {
            int d=x*(k%4*2-3)+z*((k/4)%4*2-3)+y*(k/16*2-3);
            if(((mask>>k)&1)!=(code==31 || 17*d<=8*(code-16)*length))return false;
        }
    }
    return true;
}

int sprayStudy() {
    if(!verifyLeafSamples())return 1;
    using Clock=std::chrono::steady_clock;
    std::cout<<"fit,species,accepted,adjusted,removed,shaded,intersecting,overlap_samples,samples,crowded_samples,"
                "cells,clear_columns,layered_columns,bank_ms\n";
    std::vector<Word> bank,selected;
    std::array<LeafCounts,reed> baseline{};
    std::array<int,reed> layers{};
    const char *labels[]={"original","ordered","prune","turn","space","sun"};
    for(auto fit:{Fit::original,Fit::ordered,Fit::prune,Fit::turn,Fit::space,Fit::sun}) {
        std::array<LeafCounts,reed> stats{};
        bank.clear();
        auto begin=Clock::now();
        bakeSprays(bank,fit,&stats);
        double ms=std::chrono::duration<double,std::milli>(Clock::now()-begin).count();
        if(fit==Fit::space)selected=bank;
        for(unsigned s=0;s<reed;s++) {
            auto c=stats[s];
            int cells=0,clear=0,layered=0;
            for(int id=0;id<8;id++)for(int col=0;col<1024;col++) {
                int runs=0;bool last=false;
                for(int y=0;y<32;y++) {
                    int q=col+1024*y;
                    unsigned v=(bank.at((s*8+id)*sprayStride+q/2)>>(16*(q&1)))&65535;
                    cells+=(v>>13)!=0;
                    runs+=v && !last;last=v!=0;
                }
                clear+=!runs;layered+=runs>1;
            }
            int count=(s==pine || s==fir || s==redwood?17:s==willow?8:6)*64;
            if(c.blades+c.removed+c.shaded!=count || !cells || !layered || !clear)return 2;
            if(fit>=Fit::prune && c.touched)return 3;
            if(fit==Fit::original){baseline[s]=c;layers[s]=layered;}
            if(fit==Fit::space) {
                // Keep the layered appearance. Thinning alone must not
                // qualify a crowded spray or make a species disappear.
                auto old=baseline[s];
                if(c.blades<count*.90 || !c.adjusted || layered*4<layers[s]*3 ||
                   double(c.overlap)/c.volume>=double(old.overlap)/old.volume)return 4;
            }
            std::cout<<labels[int(fit)]<<','<<names[s]<<','<<c.blades<<','<<c.adjusted<<','<<c.removed<<','
                     <<c.shaded<<','<<c.touched<<','<<c.overlap<<','<<c.volume<<','<<c.crowded<<','
                     <<cells<<','<<clear<<','<<layered<<','<<ms<<'\n';
        }
    }
    bank.clear();
    bakeSprays(bank);
    return selected==bank?0:5;
}
}

int main(int argc,char **argv) {
    if(argc!=2){std::cerr<<"Usage: forest_compare OUTPUT_DIRECTORY | --check | --density | --sprays\n";return 2;}
    if(std::string_view(argv[1])=="--sprays")return sprayStudy();
    if(std::string_view(argv[1])=="--density")return densityStudy();
    bool check=std::string_view(argv[1])=="--check",failed=false;
    std::filesystem::path dir(argv[1]);
    std::ofstream file;
    if(!check) {
        std::filesystem::create_directories(dir);
        file.exceptions(std::ios::failbit|std::ios::badbit);
        file.open(dir/"forest-compare.csv");
    }
    std::ostream &csv=check?std::cout:file;
    csv<<"view,species,samples_per_cell,common,source_only,packed_only,iou\n"<<std::setprecision(10);
    const auto &lib=library();
    for(auto view:views) {
        Plate sheet;
        for(int k=0;k<8;++k) {
            Species kind=Species(k);
            Tree tree(kind);
            if(view.w==2)checkBranches(tree);
            // A small clipped tip can pass the overlap threshold. Test the
            // exact extents of every ellipsoid before taking any samples.
            if(view.w==2)for(const auto &spray:tree.leaves)for(int axis=0;axis<3;++axis) {
                double lo=spray.centre[axis]-spray.radius[axis],hi=spray.centre[axis]+spray.radius[axis];
                if(!(lo>=0 && hi<=(axis==1?height:width))) {
                    std::cerr<<names[k]<<" foliage outside cell grid on "<<"XYZ"[axis]
                             <<" ["<<lo<<", "<<hi<<"]\n";
                    failed=true;
                }
            }
            Image before=reference(view,tree),after=decoded(view,kind,lib);
            int shared=0,missing=0,added=0;
            for(int y=0;y<sidePixels;++y)for(int x=0;x<sidePixels;++x) {
                Vec colours[3]{};
                constexpr int sub=rays/pixels;
                for(int j=0;j<sub;++j)for(int i=0;i<sub;++i) {
                    int q=x*sub+i+samples*(y*sub+j);
                    bool a=before[q].front!=empty,b=after[q].front!=empty;
                    shared+=a && b;missing+=a && !b;added+=!a && b;
                    if(check)continue;
                    if((a || b) && (x<36 || x>=sidePixels-36))
                        throw std::runtime_error("Sheet crop would cut the silhouette");
                    colours[0]=colours[0]+shade(before[q],kind);
                    colours[1]=colours[1]+shade(after[q],kind);
                    colours[2]=colours[2]+(a?(b?both:loss):(b?gain:paper));
                }
                if(!check)for(int i=0;i<3;i++)
                    sheet.set(x+sidePixels*i,(7-k)*sidePixels+y,colours[i]*(1./(sub*sub)));
            }
            if(!shared)throw std::runtime_error("Empty silhouette");
            if(100*shared<99*(shared+missing+added)) {
                std::cerr<<names[k]<<' '<<view.name<<" silhouette overlap below 99%\n";
                failed=true;
            }
            csv<<view.name<<','<<names[k]<<','<<rays*rays<<','<<shared<<','<<missing<<','<<added
               <<','<<double(shared)/(shared+missing+added)<<'\n';
        }
        if(!check)sheet.save(dir/(std::string("forest-")+view.name+".bmp"));
    }
    return check && failed?1:0;
}
