#include "carpentry.hpp"
#include "condensed.hpp"
#include <array>
#include <stdexcept>

namespace clearing {
void Module::fill(int x,int y,int z,int w,int h,int d,unsigned material,bool detail) {
    if(w<=0 || h<=0 || d<=0) throw std::invalid_argument("Empty voxel stamp");
    stock.push_back({{x,y,z},{x+w,y+h,z+d},material,detail});
}
unsigned Module::cell(int x,int y,int z) const {
    for(auto i=stock.rbegin();i!=stock.rend();++i)
        if(i->lo[0]<=x && x<i->hi[0] && i->lo[1]<=y && y<i->hi[1] && i->lo[2]<=z && z<i->hi[2])
            return i->material;
    return 0;
}

namespace {
// A regular voxel field with runs partitioned only at stamp boundaries.
// Merge exposed coplanar cells without expanding interiors at 128 cells/m.
preview::IndexRange extract(Module &m,bool detail,preview::Indexed &mesh) {
    const auto first=uint32_t(mesh.indices.size());
    std::vector<int> edge[3];
    for(auto &s:m.stock) if(detail || !s.detail)
        for(int a=0;a<3;++a) {
            edge[a].push_back(s.lo[a]);
            edge[a].push_back(s.hi[a]);
        }
    int size[3],stride[3];
    int total=1;
    for(int a=0;a<3;++a) {
        auto &e=edge[a];
        std::sort(e.begin(),e.end());
        e.erase(std::unique(e.begin(),e.end()),e.end());
        stride[a]=total;
        size[a]=int(e.size())-1;
        if(size[a]<=0 || size[a]>8000000/total) throw std::length_error("Module scratch limit");
        total*=size[a];
    }
    if(detail) m.bounds={Vec{double(edge[0].front()),double(edge[1].front()),double(edge[2].front())},
                         Vec{double(edge[0].back()),double(edge[1].back()),double(edge[2].back())}};
    std::vector<unsigned> grid(total);
    for(auto &s:m.stock) if(detail || !s.detail) {
        int lo[3],hi[3];
        for(int a=0;a<3;++a) {
            auto &e=edge[a];
            lo[a]=int(std::lower_bound(e.begin(),e.end(),s.lo[a])-e.begin());
            hi[a]=int(std::lower_bound(e.begin(),e.end(),s.hi[a])-e.begin());
        }
        for(int z=lo[2];z<hi[2];++z) for(int y=lo[1];y<hi[1];++y)
            std::fill_n(grid.data()+z*stride[2]+y*stride[1]+lo[0],hi[0]-lo[0],s.material);
    }
    if(detail) {
        for(int i=0;i<total;++i) if(grid[i]) {
            uint64_t volume=1;
            for(int a=0;a<3;++a) {
                int k=(i/stride[a])%size[a];
                volume*=edge[a][k+1]-edge[a][k];
            }
            m.occupied+=volume;
        }
    }
    for(int a=0;a<3;++a) for(int sign:{-1,1}) {
        int u=(a+1)%3,v=(a+2)%3;
        int w=size[u],h=size[v];
        std::vector<unsigned> face(w*h);
        for(int layer=0;layer<size[a];++layer) {
            for(int y=0;y<h;++y) for(int x=0;x<w;++x) {
                int i=layer*stride[a]+x*stride[u]+y*stride[v];
                if(grid[i] && (layer+sign<0 || layer+sign>=size[a] || !grid[i+sign*stride[a]]))
                    face[y*w+x]=grid[i];
            }
            for(int y=0;y<h;++y) for(int x=0;x<w;++x) if(unsigned c=face[y*w+x]) {
                int r=x+1,t=y+1;
                while(r<w && face[y*w+r]==c) ++r;
                while(t<h) {
                    int k=x;
                    while(k<r && face[t*w+k]==c) ++k;
                    if(k<r) break;
                    ++t;
                }
                for(int j=y;j<t;++j) std::fill_n(face.data()+j*w+x,r-x,0u);
                preview::Vertex vert{};
                vert.color=c;
                vert.normal[a]=float(sign);
                vert.point[a]=edge[a][layer+(sign>0)]/128.f;
                auto index=uint32_t(mesh.vertices.size());
                for(int corner:{0,1,3,2}) {
                    vert.point[u]=edge[u][corner&1?r:x]/128.f;
                    vert.point[v]=edge[v][corner&2?t:y]/128.f;
                    mesh.vertices.push_back(vert);
                }
                unsigned i=index+1,j=index+3;
                if(sign<0) std::swap(i,j);
                mesh.indices.insert(mesh.indices.end(),{index,i,index+2,index,index+2,j});
            }
        }
    }
    return {first,uint32_t(mesh.indices.size())-first};
}
constexpr unsigned beam=0x044d2b20,wood=0x04864929,oak=0x04b5743f,honey=0x04d89c54;
constexpr unsigned iron=0x0b303436,bronze=0x0bb57638,gold=0x0be4ae52,plaster=0x08eed4a2;
constexpr unsigned masonry=0x086e635a,stone=0x089a8977,slate=0x084a4444;
constexpr Vec X{1,0,0},Y{0,1,0},Z{0,0,1};
void disk(Module &m,int x,int y,int z,int radius,int depth,unsigned color,bool fine=true) {
    for(int i=-radius;i<=radius;++i) {
        int h=int(std::sqrt(radius*radius-i*i));
        m.fill(x+i,y-h,z,1,h*2+1,depth,color,fine);
    }
}
void beamStock(Module &m,int l,int h,int d) {
    m.fill(0,0,0,l,h,d,beam);
    m.fill(0,2,-1,l,h-4,d+2,wood,true);
    m.fill(0,3,-2,l,2,d+4,oak,true);
    for(int x:{5,l-8}) m.fill(x,h/2-2,-3,4,4,d+6,bronze,true);
}
void siding(Module &m,int w,int h) {
    m.fill(0,0,1,w,h,20,beam);
    for(int y=0;y<h;y+=28) {
        int t=std::min(28,h-y);
        if(t>6) {
            unsigned color=(y/28)%3==0?0x049b512c:(y/28)%3==1?0x04aa6033:0x04955431;
            m.fill(0,y+1,0,w,t-2,22,color);
            m.fill(0,y+3,-1,w,t-6,24,color,true);
            m.fill(0,y+t-4,-1,w,1,24,0x04bf7842,true);
        }
    }
    if(h>=80) {
        m.fill(0,0,-2,w,29,26,slate);
        for(int x=0;x<w;x+=56) {
            int len=std::min(56,w-x);
            if(len>4) m.fill(x+1,2,-4,len-2,26,29,x%112?masonry:stone,true);
        }
        m.fill(0,29,-4,w,7,30,beam);
    }
}
void leaf(Module &m) {
    m.fill(0,0,0,166,279,14,0x04142d30);
    for(int i=0;i<8;++i)
        m.fill(i*20+4,3,-1,19,273,16,i%2?0x0421504c:0x042b615b);
    for(int x:{0,154}) m.fill(x,0,-3,12,279,20,0x04327367);
    for(int y:{0,125,264}) m.fill(0,y,-3,166,15,20,0x04327367);
    for(int y:{38,226}) {
        m.fill(0,y,-5,135,10,24,iron);
        m.fill(0,y-4,-6,22,18,26,iron,true);
        for(int i=0;i<6;++i) m.fill(133+i*2,y+i-1,-5,2,12-2*i,24,iron,true);
        for(int x:{9,42,75,108,130}) disk(m,x,y+5,-8,2,30,bronze);
    }
    // Raised ring pull and an inset brass compass in both faces.
    disk(m,138,119,-8,9,30,iron);
    disk(m,138,120,-12,5,38,gold);
    disk(m,138,111,-13,8,2,gold);
    disk(m,138,111,-13,5,2,0);
    // Keep the dark badge and its bright centre legible at street distance.
    m.fill(60,162,-4,44,44,22,0x04173534);
    m.fill(79,167,-5,6,34,24,gold);
    m.fill(65,181,-5,34,6,24,gold);
    disk(m,82,184,-5,30,24,beam);
    disk(m,82,184,-6,27,26,bronze);
    disk(m,82,184,-7,24,28,0x04173534);
    for(int i=-20;i<=20;++i) {
        int n=std::max(1,7-std::abs(i)/3);
        m.fill(82+i,184-n,-8,1,n*2+1,30,gold,true);
        m.fill(82-n,184+i,-8,n*2+1,1,30,gold,true);
    }
}
void pitched(Module &m,int run,int span) {
    m.fill(0,-20,0,run,20,span,beam);
    for(int z=0;z<span;z+=22) m.fill(0,-21,z,run,1,std::min(21,span-z),wood,true);
    // Staggered courses with bevelled toes and a continuous underlay.
    constexpr unsigned clay[]{0x14a83e26,0x14bc512b,0x14993824,0x14b64726,0x14c05833};
    for(int r=0;r<run;r+=46) {
        int width=std::min(46,run-r);
        m.fill(r,0,0,width,4,span,0x14803424);
        for(int z=(r%92?-17:0);z<span;z+=34) {
            int l=std::max(0,z),h=std::min(z+34,span);
            if(h-l<7) continue;
            auto c=clay[(r+z+20)%5];
            m.fill(r,3,l+1,width,3,h-l-2,c);
            m.fill(r,6,l+2,width,2,h-l-4,c,true);
            m.fill(r,6,l+3,4,3,h-l-6,0x14ce6a3b,true);
        }
    }
}
} // namespace
namespace {
// Resolve stamp precedence once. Colour variants of the same substance can
// collapse for physics even though their visible surfaces remain distinct.
const std::vector<ThermalMaterial> &stockMaterials() {
    static const auto materials=[] {
        Module m;
        siding(m,Panel::width,Panel::height);
        using Field=Condensed<unsigned>;
        Field field({{0,0,-32},{8*Panel::width,8*Panel::height,208}},8);
        for(auto &s:m.stock) {
            GridBox b{};
            for(int i=0;i<3;++i) { b.lo[i]=8*s.lo[i]; b.hi[i]=8*s.hi[i]; }
            field=field.painted(b,Field::Value::solid(s.material>>24));
        }
        std::vector<std::pair<GridBox,unsigned>> runs;
        field.visit([&](GridBox b,auto,const Field::Value *v) {
            if(v && v->payload) runs.emplace_back(b,*v->payload);
            return true;
        });
        // Adjacent strips may belong to different branches after painting.
        // Join full matching faces before creating thermal and collision data.
        size_t prior;
        do {
            prior=runs.size();
            for(int a:{2,0,1}) for(size_t i=0;i<runs.size();++i) {
                auto &[b,kind]=runs[i];
                for(size_t j=i+1;j<runs.size();) {
                    auto &[q,k]=runs[j];
                    int u=(a+1)%3,v=(a+2)%3;
                    if(k==kind && b.lo[u]==q.lo[u] && b.hi[u]==q.hi[u] &&
                       b.lo[v]==q.lo[v] && b.hi[v]==q.hi[v] &&
                       (q.lo[a]==b.hi[a] || b.lo[a]==q.hi[a])) {
                        b.lo[a]=std::min(b.lo[a],q.lo[a]);
                        b.hi[a]=std::max(b.hi[a],q.hi[a]);
                        runs.erase(runs.begin()+j);
                    } else ++j;
                }
            }
        } while(runs.size()!=prior);
        std::vector<ThermalMaterial> out;
        for(auto &[b,kind]:runs) {
            if(kind!=4 && kind!=8) throw std::logic_error("Unclassified panel material");
            out.push_back(kind==4 ? ThermalMaterial{b.bounds(),600,1600,.15,12}
                                  : ThermalMaterial{b.bounds(),2400,840,1.7,12});
        }
        return out;
    }();
    return materials;
}
}
Rigid Panel::socket(bool rack) {
    // Two right-handed local frames in metres, exact at the stock pitch.
    if(rack) return {Vec{152,108,-93}*(1./128),X,Z*-1,Y};
    return {Vec{-384,0,end}*(1./128),Z*-1,Y,X};
}
SolidOwner Panel::make(unsigned plot) {
    auto owner=std::make_shared<MaterialAssembly>(SolidGeometry::boxes,first+plot,socket(false),stockMaterials(),0);
    owner->layers(2,1./128);
    return owner;
}
bool Panel::stored(const SolidPart &p) {
    auto &a=p.body.pose();
    for(bool rack:{false,true}) {
        auto b=socket(rack);
        if(a.origin==b.origin && a.x==b.x && a.y==b.y && a.z==b.z) return rack;
    }
    throw std::invalid_argument("Unknown panel placement");
}
Box Panel::bounds(const SolidPart &p) {
    return p.body.pose().bounds({Vec{0,0,-4}*(1./128),Vec{width,height,26}*(1./128)});
}
const ThermalStencil &Panel::skin() {
    static const ThermalStencil plan(make(0)->solid().body);
    return plan;
}
SolidOwner Panel::restore(std::span<const uint8_t> data,bool legacy) {
    auto part=MaterialCheckpoint::decode(data);
    auto &m=part.material;
    auto &p=m.solid();
    auto &spec=stockMaterials();
    if(part.ticks || !part.application.empty() || !m.pieces().empty() || m.highWater()!=p.body.field().domain ||
       p.body.referenceC()!=0 || m.geometry()!=SolidGeometry::boxes || m.definitions().size()!=spec.size() ||
       p.fragments.size()!=spec.size()) throw std::invalid_argument("Invalid panel owner");
    for(size_t i=0;i<spec.size();++i) {
        auto &a=m.definitions()[i], &b=spec[i];
        if(a.support!=b.support || a.density!=b.density || a.specificHeat!=b.specificHeat ||
           a.conductivity!=b.conductivity || a.initial!=b.initial || a.phase!=b.phase ||
           p.fragments[i].source!=i || p.fragments[i].support!=b.support)
            throw std::invalid_argument("Invalid panel stock");
    }
    stored(p);
    if(legacy) m.layers(2,1./128);
    if(!skin().matches(p.body)) throw std::invalid_argument("Unexpected panel heat layout");
    return std::make_shared<const MaterialAssembly>(std::move(m));
}

Carpentry::Carpentry() {
    auto add=[&](std::string name,Vec at,Vec x=X,Vec y=Y,Vec z=Z,Piece::Motion motion=Piece::fixed) {
        plan.push_back({std::move(name),at,x,y,z,motion});
    };
    auto panel=[&](int w,int h,Vec at,Vec x=X,Vec z=Z) {
        auto key="wall-"+std::to_string(w)+"-"+std::to_string(h);
        if(!library.contains(key)) siding(library[key],w,h);
        add(key,at,x,Y,z);
    };
    auto beamAt=[&](int width,int height,int depth,Vec at,Vec x=X,Vec y=Y,Vec z=Z) {
        auto key="beam-"+std::to_string(width)+"-"+std::to_string(height)+"-"+std::to_string(depth);
        if(!library.contains(key)) beamStock(library[key],width,height,depth);
        add(key,at,x,y,z);
    };
    // Floorboards, stone plinths and perimeter panels. Origins are in cells.
    auto &floor=library["deck"];
    floor.fill(0,0,0,128,9,128,beam);
    for(int i=0;i<4;++i) {
        floor.fill(i*32,9,0,31,1,128,i%2?0x04855133:0x04965e39);
        for(int z:{5,120}) floor.fill(i*32+14,9,z,2,1,2,iron,true);
    }
    for(int x=-384;x<384;x+=128) for(int z=0;z<640;z+=128) add("deck",{double(x),0,double(z)});
    panel(301,338,{-384,0,0});
    panel(166,59,{-83,279,0});
    panel(115,338,{83,0,0});
    panel(38,338,{346,0,0});
    panel(148,168,{198,0,0});
    panel(148,58,{198,280,0});
    for(int x=-384;x<384;x+=256) panel(256,338,{double(x),0,618});
    panel(183,338,{362,0,22},Z,X);
    panel(196,338,{362,0,422},Z,X);
    panel(217,113,{362,0,205},Z,X);
    panel(217,56,{362,282,205},Z,X);
    panel(Panel::width,Panel::height,{-384,0,Panel::start},Z,X);
    plan.back().motion=Piece::removable;
    panel(220,338,{-384,0,241},Z,X);
    panel(93,338,{-384,0,525},Z,X);
    panel(64,28,{-384,0,461},Z,X);
    panel(64,282,{-384,56,461},Z,X);
    beamAt(28,5,22,{-384,28,490},Y,Z,X);
    auto &post=library["post"];
    post.fill(0,0,0,24,341,30,beam);
    post.fill(2,0,-2,20,338,34,wood,true);
    for(int y:{16,302}) {
        post.fill(-2,y,-4,28,14,38,iron);
        post.fill(-3,y+3,-5,30,2,40,bronze,true);
        disk(post,12,y+9,-6,2,42,gold);
    }
    for(double x:{-387.,363.}) for(double z:{-8.,616.}) add("post",{x,0,z});
    for(double x:{-106.,83.}) add("post",{x,0,-13});
    beamAt(224,27,46,{-112,279,-16});
    beamAt(768,24,30,{-384,314,-5});
    beamAt(768,24,30,{-384,314,615});
    for(double z:{24.,307.,466.}) beamAt(768,28,23,{-384,310,z});
    leaf(library["sliding-door"]);
    add("sliding-door",{-83,0,-20},X,Y,Z,Piece::sliding);
    for(double y:{156.,280.}) beamAt(180,12,33,{182,y,-10});
    for(double x:{187.,346.}) beamAt(112,11,30,{x,168,-6},Y,X);
    for(double y:{104.,279.}) beamAt(254,12,52,{348,y,187},Z,Y,X);
    for(double z:{190.,420.}) beamAt(166,15,44,{353,115,z},Y,Z,X);
    auto &awning=library["canopy"];
    awning.fill(0,0,0,211,8,366,wood);
    for(int x=0;x<211;x+=24) awning.fill(x,8,0,std::min(23,211-x),2,366,x%48?oak:wood);
    for(int z:{8,340}) awning.fill(0,-15,z,219,15,18,beam);
    awning.fill(199,-9,0,16,20,366,beam);
    add("canopy",{389,298,133},X,Y,Z,Piece::awning);
    auto &stake=library["fencepost"];
    stake.fill(0,0,0,16,160,22,wood);
    stake.fill(-2,151,-2,20,7,26,iron);
    stake.fill(-3,160,-3,22,5,28,oak);
    for(int i=0;i<6;++i) stake.fill(i,165+i,i,16-2*i,1,22-2*i,oak,true);
    for(Vec p:{Vec{384,0,-192},Vec{548,0,-192},Vec{548,0,-22}}) add("fencepost",p);

    auto &gable=library["gable"];
    for(int x=-384;x<384;x+=2) {
        int h=194-std::abs(x+1)/2;
        gable.fill(x,0,0,2,h,21,plaster);
    }
    for(int x=-320;x<=320;x+=80) {
        int h=188-std::abs(x)/2;
        gable.fill(x-6,0,-4,12,h,29,beam);
        gable.fill(x-4,0,-5,8,h,31,wood,true);
    }
    add("gable",{0,338,0});
    add("gable",{0,338,640},X,Y,Z*-1);
    auto &round=library["rose"];
    round.fill(-33,-33,-3,66,66,5,0x04163638);
    round.fill(-40,-21,-3,80,42,5,0x04163638);
    round.fill(-21,-40,-3,42,80,5,0x04163638);
    round.fill(-5,-28,-5,10,56,2,honey);
    round.fill(-28,-5,-5,56,10,2,honey);
    disk(round,0,0,-7,47,8,beam);
    disk(round,0,0,-9,42,3,oak);
    disk(round,0,0,-11,38,3,0x04163638);
    for(int i=-32;i<=32;++i) {
        int h=std::max(1,10-std::abs(i)/3);
        round.fill(i,-h,-12,1,2*h,2,honey,true);
        round.fill(-h,i,-12,2*h,1,2,honey,true);
    }
    disk(round,0,0,-14,7,2,bronze);
    for(double z:{-8.,648.}) add("rose",{0,414,z},X,Y,z<0?Z:Z*-1);

    for(double side:{-1.,1.}) {
        Vec along=Vec{-side,.5,0}*(1/std::sqrt(1.25));
        Vec normal=Vec{side*.5,1,0}*(1/std::sqrt(1.25));
        for(int z:{-78,122,322,514,614}) {
            int span=z<322?200:z==322?192:z==514?100:94;
            int run=z==514?444:501;
            auto name="tile-slope-"+std::to_string(span);
            if(!library.contains(name)) pitched(library[name],run,span);
            add(name,{448*side,330,double(z)},along,normal);
        }
        for(double z:{-87.,704.}) {
            beamAt(517,30,14,{side*444,302,z},along,normal);
            beamAt(510,10,16,{side*452,323,z-1},along,normal);
        }
        beamAt(795,24,19,{side*460,304,-83},Z,Y,X*(-side));
        Vec diag=Vec{-side,1,0}*(1/std::sqrt(2.));
        for(double z:{-11.,634.})
            beamAt(139,15,17,{side*292,335,z},diag,Vec{side,1,0}*(1/std::sqrt(2.)));
    }
    for(double z:{-92.,614.}) {
        int len=z<0?607:103;
        auto name=z<0?"ridge":"ridge-end";
        auto &r=library[name];
        r.fill(-17,-13,0,34,22,len,beam);
        for(int i=0;i<len;i+=31) {
            r.fill(-19,2,i,38,10,std::min(30,len-i),0x14803827);
            r.fill(-14,12,i,28,5,std::min(30,len-i),0x14b45233,true);
        }
        add(name,{0,554,z});
    }

    auto &flue=library["flue-course"];
    for(int y=0;y<74;y+=37) {
        flue.fill(0,y,0,108,37,99,slate);
        flue.fill(22,y,18,64,37,63,0);
        for(int a=0;a<3;++a) {
            unsigned c=(a+y)%2?stone:masonry;
            for(int z:{-1,96}) flue.fill(36*a+1,y+1,z,34,35,4,c);
            for(int x:{-1,105}) flue.fill(x,y+1,33*a+1,4,35,31,c);
        }
        for(int i:{3,39,75}) flue.fill(i,y+2,-2,30,2,1,0x08bcaa97,true);
    }
    for(int i=0;i<9;++i) add("flue-course",{-54,212.+i*74,515});
    auto &cap=library["crown"];
    cap.fill(-54,0,-49,108,38,99,masonry);
    cap.fill(-67,36,-61,134,21,123,stone);
    cap.fill(-69,43,-63,138,5,127,slate,true);
    cap.fill(-32,0,-31,64,58,63,0);
    add("crown",{0,878,564});

    auto &bracket=library["sconce"];
    bracket.fill(-5,76,-6,10,10,80,beam);
    bracket.fill(-2,41,-2,4,38,4,iron);
    for(int y:{0,40}) bracket.fill(-20,y,-20,40,7,40,iron);
    for(int i=0;i<12;++i) bracket.fill(-20+i,47+i,-20+i,40-i*2,1,40-i*2,bronze,true);
    for(int x:{-16,13}) for(int z:{-16,13}) bracket.fill(x,6,z,3,35,3,iron);
    bracket.fill(-6,-6,-6,12,6,12,gold,true);
    add("sconce",{141,179,-62});
    for(bool on:{false,true}) {
        auto name=on?"lantern-lit":"lantern-unlit";
        library[name].fill(-13,7,-13,26,33,26,on?0x07ffe4a0u:0x08584831u);
        add(name,{141,179,-62},X,Y,Z,on?Piece::glow:Piece::dark);
    }
    for(auto &[_,m]:library) {
        m.fine=extract(m,true,surfaces);
        bool ornament=std::any_of(m.stock.begin(),m.stock.end(),[](const Stamp &s){return s.detail;});
        m.coarse=ornament?extract(m,false,surfaces):m.fine;
        occupied+=m.occupied;
    }
}
std::vector<preview::Instance> Carpentry::place(const World &world,const Village &village) const {
    std::vector<preview::Instance> out;
    unsigned count=village?unsigned(village.lots.size()):1;
    out.reserve(count*plan.size());
    // Keep optional canopies at the tail to avoid shifting other buildings.
    std::vector<preview::Instance> canopies;
    for(unsigned i=0;i<count;++i) {
        auto &state=village?village.house(i):world;
        Vec shift=village?village.lots[i].origin-village.lots[village.focus].origin:Vec{};
        for(auto &p:plan) {
            if((p.motion==Piece::awning && !state.canopy) || (p.motion==Piece::glow && !state.lit) ||
               (p.motion==Piece::dark && state.lit)) continue;
            auto &m=library.at(p.name);
            Rigid frame{p.at*(1./128),p.x,p.y,p.z};
            if(p.motion==Piece::removable && state.panel) frame=state.panel->solid().body.pose();
            Vec base=shift+frame.origin;
            if(p.motion==Piece::sliding && state.opened) base.x-=169./128;
            Vec mid=(m.bounds.lo+m.bounds.hi)*(1./256), ext=(m.bounds.hi-m.bounds.lo)*(1./256);
            Vec centre=base+frame.direction(mid);
            preview::Instance piece{};
            for(int a=0;a<3;++a) {
                piece.origin[a]=float(base[a]);
                piece.x[a]=float(frame.x[a]);
                piece.y[a]=float(frame.y[a]);
                piece.z[a]=float(frame.z[a]);
                piece.centre[a]=float(centre[a]);
                piece.extent[a]=float(std::abs(frame.x[a])*ext.x+std::abs(frame.y[a])*ext.y+std::abs(frame.z[a])*ext.z);
            }
            piece.origin[3]=float((i*3+i/Village::columns)%5);
            piece.first=m.fine.first;
            piece.count=m.fine.count;
            piece.coarse=m.coarse.first;
            piece.lowCount=m.coarse.count;
            (p.motion==Piece::awning?canopies:out).push_back(piece);
        }
    }
    out.insert(out.end(),canopies.begin(),canopies.end());
    return out;
}
} // namespace clearing
