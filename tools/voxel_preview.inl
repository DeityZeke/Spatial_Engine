// Derive convex faces from the same rotated half spaces used by the game.
// The preview, thumbnails and pick buffer all use these polygons.
namespace art=clearing::authored;
struct Facet {
    Vec normal;
    std::vector<Vec> vertices;
    int side;
};
using Hull=std::vector<Facet>;
const Hull &hull(unsigned word) {
    static const auto planes=[] {
        Object seed;
        seed.put({0,0,0},1);
        return seed.inspection().words;
    }();
    static std::array<Hull,360> cache;
    auto &faces=cache.at(((word>>12)&255)*24+(word>>20));
    if(!faces.empty())return faces;
    struct Plane {Vec n;double d;};
    std::vector<Plane> cuts;
    for(Vec n:{Vec{1,0,0},Vec{0,1,0},Vec{0,0,1}})for(double s:{-1.,1.})cuts.push_back({n*s,.5});
    auto at=clearing::inspection::planes(planes,word);
    auto real=[&]{return std::bit_cast<float>(planes.at(at++));};
    for(unsigned j=planes.at(at++);j;--j)cuts.push_back({{real(),real(),real()},real()});
    for(int i=0;i<int(cuts.size());++i) {
        auto [n,h]=cuts[i];
        auto u=cross(n,std::abs(n.x)<.8?Vec{1,0,0}:Vec{0,1,0});
        u=u*(2/length(u));
        auto v=cross(n,u),c=n*h;
        std::vector<Vec> poly{c-u-v,c+u-v,c+u+v,c-u+v};
        for(int j=0;j<int(cuts.size()) && !poly.empty();++j)if(i!=j) {
            auto [m,r]=cuts[j];
            std::vector<Vec> out;
            Vec a=poly.back();
            double da=dot(m,a)-r;
            for(auto b:poly) {
                double db=dot(m,b)-r;
                if((da>0)!=(db>0))out.push_back(a+(b-a)*(da/(da-db)));
                if(db<=0)out.push_back(b);
                a=b;da=db;
            }
            poly.swap(out);
        }
        if(poly.size()>=3)faces.push_back({n,std::move(poly),i});
    }
    return faces;
}
struct Skin {
    Key cell;
    const Facet *face;
    unsigned colour;
};
using SkinList=std::vector<Skin>;
SkinList boundary(const Object &m) {
    SkinList result;
    auto solid=[](unsigned v){return v && !(v&0xff000);};
    for(auto &[key,block]:m.chunks) {
        // Resolve six adjacent chunk addresses once. The source map is
        // immutable during a build, so these pointers never outlive it.
        const Block *adjacent[6]{};
        for(int side=0;side<6;++side) {
            auto k=key;
            k[side/2]+=(side&1)?1:-1;
            auto it=m.chunks.find(k);
            if(it!=m.chunks.end())adjacent[side]=&it->second;
        }
        for(int i=0;i<4096;++i)if(auto word=block[i]) {
            unsigned covered=0;
            for(int axis=0,stride=1;axis<3;++axis,stride*=16) {
                int side=2*axis,local=(i/stride)&15;
                auto lo=adjacent[side],hi=adjacent[side+1];
                if(local?solid(block[i-stride]):lo && solid((*lo)[i+15*stride]))covered|=1u<<side;
                if(local<15?solid(block[i+stride]):hi && solid((*hi)[i-15*stride]))covered|=2u<<side;
            }
            // Keep interior cut faces even when all six neighbours are full.
            if(covered==63 && solid(word))continue;
            Key p{key[0]*16+i%16,key[1]*16+i/16%16,key[2]*16+i/256};
            auto colour=m.palette.at(word&4095);
            if(m.variation)colour=art::shade(colour,p);
            for(auto &face:hull(word)) {
                if(face.side<6 && (covered&(1u<<face.side)))continue;
                if(result.size()>=1500000)throw std::runtime_error("Preview exceeds 1.5 million faces. Reduce the resolution.");
                result.push_back({p,&face,colour});
            }
        }
    }
    return result;
}
struct Canvas {
    int w{},h{};
    std::vector<unsigned> rgb,id;
    std::vector<float> depth;
    Vec center{},toward{},right{},up{};
    double scale{};
    void start(int width,int height,double yaw,double tilt,double pixels,Vec focus,unsigned background) {
        w=width;h=height;scale=pixels;center=focus;
        toward={std::sin(yaw)*std::cos(tilt),std::sin(tilt),std::cos(yaw)*std::cos(tilt)};
        right={std::cos(yaw),0,-std::sin(yaw)};up=cross(toward,right);
        rgb.assign(w*h,background);id.assign(w*h,0);depth.assign(w*h,-1.e8f);
    }
    void render(const Skin &s,unsigned index,bool overlay=false) {
        auto n=s.face->normal;
        double facing=dot(n,toward);
        if(facing<=1.e-8)return;
        auto &k=s.cell;
        Vec base=Vec{k[0]+.5,k[1]+.5,k[2]+.5}-center;
        double bx=w*.5+scale*dot(base,right),by=h*.5-scale*dot(base,up);
        if(bx<-scale || bx>w+scale || by<-scale || by>h+scale)return;
        Vec points[64];
        int count=0;
        double bottom=0,top=h;
        for(auto v:s.face->vertices) {
            Vec p{bx+scale*dot(v,right),by-scale*dot(v,up),dot(base+v,toward)};
            points[count++]=p;
            top=std::min(top,p.y);bottom=std::max(bottom,p.y);
        }
        double light=.68+.15*facing+.37*dot(n,Vec{-.39,.82,.43});
        unsigned colour=0;
        for(int j:{0,8,16})colour|=std::min(255u,unsigned(((s.colour>>j)&255)*light))<<j;
        for(int y=std::max(0,int(std::ceil(top-.5)));y<std::min(h,int(std::ceil(bottom-.5)));++y) {
            double l=1.e9,r=-1.e9,dl=0,dr=0;
            auto a=points[count-1];
            for(int j=0;j<count;++j) {
                auto b=points[j];
                if((a.y<=y+.5)!=(b.y<=y+.5)) {
                    auto cut=a+(b-a)*((y+.5-a.y)/(b.y-a.y));
                    if(cut.x<l){l=cut.x;dl=cut.z;}
                    if(cut.x>r){r=cut.x;dr=cut.z;}
                }
                a=b;
            }
            if(l>=r)continue;
            int finish=std::min(w,int(std::ceil(r-.5)));
            for(int x=std::max(0,int(std::ceil(l-.5)));x<finish;++x) {
                int i=y*w+x;
                float d=float(dl+(dr-dl)*((x+.5-l)/(r-l)));
                if(d<depth[i]-.00001f)continue;
                depth[i]=d;
                if(overlay)rgb[i]=((colour&0xfefefe)>>1)+((rgb[i]&0xfefefe)>>1);
                else {rgb[i]=colour;id[i]=index;}
            }
        }
    }
#ifndef VOXEL_PREVIEW_HEADLESS
    void display(HDC dc,int x,int y) const {
        BITMAPINFO info{};
        info.bmiHeader={sizeof(BITMAPINFOHEADER),w,-h,1,32,BI_RGB,0,0,0,0,0};
        SetDIBitsToDevice(dc,x,y,w,h,0,0,0,h,rgb.data(),&info,DIB_RGB_COLORS);
    }
#endif
};
