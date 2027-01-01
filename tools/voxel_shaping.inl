// Included beside voxel_preview.inl by Maker and the headless controls.
// Signed axes use the same basis convention as inspection::oriented.
namespace shaping {
enum Tool { diagonal,refine,firstSlope,secondSlope,bevel,sand,bore,flat };
struct Selection {
    Key low,size;
    int corner=0,depth=1,plane=0; // all or --,+-,-+,++ in XZ, XY or ZY
    bool contains(Key p) const {
        for(int i=0;i<3;++i)if(p[i]<low[i] || p[i]>=low[i]+size[i])return false;
        return true;
    }
};
inline void require(bool ok,const char *why) {if(!ok)throw std::invalid_argument(why);}
int crossAxis(int a,int b) {
    int c=6-std::abs(a)-std::abs(b);
    return ((std::abs(a)%3+1==std::abs(b))==(a*b>0))?c:-c;
}
// Retain the part with weighted inward distance >= depth from the
// outward corner. Axis signs and weights are permuted, never resampled.
unsigned phase(unsigned slot,int a,int b,int c,int depth,int family) {
    if(depth<=0)return slot;
    using clearing::inspection::oriented;
    if(family==0)return depth>=2?0:slot|oriented(2,-a,b);
    if(family==1)return depth>=3?0:slot|oriented(depth==1?15:7,-b,a);
    if(crossAxis(a,b)!=c)std::swap(a,b);
    if(family==2)return depth>=3?0:slot|oriented(depth==1?8:19,a,b);
    return depth>=5?0:slot|oriented(25-depth,a,b);
}
bool subset(unsigned x,unsigned y) {
    if(!x || x==y || !(y&0xff000))return true;
    for(auto &plane:hull(y))if(plane.side>=6) {
        double h=dot(plane.vertices.front(),plane.normal);
        for(auto &face:hull(x))for(auto v:face.vertices)
            if(dot(v,plane.normal)>h+2e-6)return false;
    }
    return true;
}
unsigned intersect(unsigned old,unsigned clip) {
    if(!old || !clip)return 0;
    if(subset(old,clip))return old;
    if(subset(clip,old))return clip;
    if(((old>>12)&255)==2 && ((clip>>12)&255)==2) {
        // Two diagonal cuts sharing one axis have a native corner ramp.
        auto axes=[](unsigned word) {
            auto n=hull(word).back().normal;
            Key axes{};
            for(int i=0;i<3;++i)if(std::abs(n[i])>.5)axes[i]=n[i]>0?i+1:-i-1;
            return axes;
        };
        auto l=axes(old),r=axes(clip);
        for(int i=0;i<3;++i)if(l[i] && l[i]==r[i]) {
            int a=l[(i+1)%3]+l[(i+2)%3],b=r[(i+1)%3]+r[(i+2)%3];
            if(std::abs(a)==std::abs(b))continue;
            if(crossAxis(-a,l[i])!=-b)std::swap(a,b);
            return (old&4095)|clearing::inspection::oriented(3,-a,l[i]);
        }
    }
    throw std::invalid_argument("Cuts cross inside one cell. Move the depth to a grid junction.");
}
struct Top {
    int k=512,h=768;
    // Recover supports of a centred solid extrusion from occupied vertices.
    // Refuse a different footprint instead of silently replacing the top.
    Top(const Object &m,Selection box) {
        int d=box.size[0];
        require(d==box.size[2] && d>=8 && box.size[1]==1,"Rim needs a single square XZ layer, diameter >= 8.");
        double diag=1024,shallow=1024;
        for(int x=0;x<d;++x)for(int z=0;z<d;++z) {
            auto word=m.at({box.low[0]+x,box.low[1],box.low[2]+z});
            if(!word)continue;
            for(auto &face:hull(word))for(auto v:face.vertices) {
                double a=d*.5-std::abs(x+.5+v.x-d*.5),b=d*.5-std::abs(z+.5+v.z-d*.5);
                diag=std::min(diag,a+b);
                shallow=std::min(shallow,a+b+std::min(a,b));
            }
        }
        k=int(std::round(diag));h=int(std::round(shallow));
        require(h<d*.5 && k>=2 && h>=k && 3*k>=2*h+1,"Use a complete eight or sixteen sided top layer.");
    }
    unsigned section(unsigned slot,int x,int z,int d,bool trim) const {
        int a=x*2<d?-1:1,b=z*2<d?-3:3;
        x=std::min(x,d-1-x);z=std::min(z,d-1-z);
        if(x>z){std::swap(x,z);std::swap(a,b);}
        if(z>=h)return trim?phase(slot,a,2,0,1-x,0):slot;
        if(z>=2*k-h)return trim?phase(slot,a,2,b,h+2-2*x-z,3):phase(slot,a,b,0,h-2*x-z,1);
        return trim?phase(slot,a,b,2,k+1-x-z,2):phase(slot,a,b,0,k-x-z,0);
    }
};
Stroke shape(const Object &model,Selection box,int tool) {
    auto size=box.size;
    for(int i=0;i<3;++i)require(size[i]>0 && size[i]<=256 && box.low[i]>=-256 &&
            box.low[i]<=256-size[i],"Selection outside the editable volume.");
    require(tool>=0 && tool<=flat && box.corner>=0 && box.corner<=4 && box.plane>=0 && box.plane<=2 &&
            box.depth>=1 && box.depth<=256 && size[0]*size[1]*size[2]<=131072,"Invalid tool or selection over 131072 cells.");
    int a=box.plane==2?2:0,b=box.plane==0?2:1;
    Stroke delta;
    if(tool==sand || tool==bore) {
        require(size[a]==size[b] && size[a]>=4,"Sand needs the whole round diameter on both section axes.");
        int axis=3-a-b,u=(axis+1)%3,v=(axis+2)%3;
        art::Finish f{axis,box.low[u]*2+size[u],box.low[v]*2+size[v],0,tool==bore};
        // Only original, exposed, nearly radial faces in the selected
        // quadrant. Keep axial caps and unrelated fractures sharp.
        for(int i=0;i<size[0];++i)for(int j=0;j<size[1];++j)for(int k=0;k<size[2];++k) {
            Key p{box.low[0]+i,box.low[1]+j,box.low[2]+k};
            auto word=model.at(p);
            if(!word)continue;
            auto x=2*(p[a]-box.low[a])+1-size[a],z=2*(p[b]-box.low[b])+1-size[b];
            if(box.corner && box.corner!=1+(x>0)+2*(z>0))continue;
            double l=std::hypot(x,z);
            if(l<1)continue;
            for(auto &facet:hull(word)) {
                auto n=facet.normal;
                if(std::abs(n[axis])>.0001 || (x*n[a]+z*n[b])*(tool==bore?-1.:1.)<.86*l)continue;
                if(facet.side<6) {
                    // A cut can leave a zero-area axial cap at a lattice
                    // junction. Never let it steal the real inclined face.
                    if(word&0xff000)continue;
                    auto q=p;
                    q[facet.side/2]+=facet.side%2?1:-1;
                    if(model.at(q))continue;
                }
                f.face=std::min(6,facet.side);
                auto id=f.pack();
                if(id!=model.treatment(p))delta.push_back({p,word,word,model.treatment(p),id});
                break;
            }
        }
        return delta;
    }
    std::optional<Top> rim;
    if(tool==bevel)rim.emplace(model,box);
    for(int x=0;x<size[0];++x)for(int y=0;y<size[1];++y)for(int z=0;z<size[2];++z) {
        Key r{x,y,z},p{box.low[0]+x,box.low[1]+y,box.low[2]+z};
        auto old=model.at(p),slot=old&4095u,next=old;
        auto prior=model.treatment(p);
        if(rim) {
            auto expected=rim->section(1,x,z,size[0],false);
            require(bool(old)==bool(expected) && subset(old,expected) && subset(expected,old),
                    "Rim needs an unbroken, matching extrusion. Check the layer and its centre.");
            if(old)next=intersect(old,rim->section(slot,x,z,size[0],true));
        } else if(!old)continue;
        else if(tool==flat) {
            if(prior)delta.push_back({p,old,old,prior,0});
            continue;
        } else for(int i=0;i<4;++i)if(!box.corner || box.corner==i+1) {
            int u=i&1?size[a]-1-r[a]:r[a],v=i&2?size[b]-1-r[b]:r[b];
            int A=(a+1)*(i&1?1:-1),B=(b+1)*(i&2?1:-1);
            if(tool==diagonal)next=intersect(next,phase(slot,A,B,0,box.depth-u-v,0));
            if(tool==refine || tool==firstSlope)next=intersect(next,phase(slot,A,B,0,box.depth-2*u-v,1));
            if(tool==refine || tool==secondSlope)next=intersect(next,phase(slot,B,A,0,box.depth-u-2*v,1));
        }
        if(next!=old)delta.push_back({p,old,next,prior,0});
    }
    return delta;
}
// A faceted sweep. Each transition translates the diamond section half
// a cell per layer. The next straight run begins at the exact endpoint.
inline unsigned sweep(Key p,Key size,unsigned slot,bool tapered=false) {
    auto [x,y,z]=p;
    auto [w,h,d]=size;
    require(w>=6 && w<=16 && w%2==0 && h>=4*w && d==2,
            "Curved rod needs even X from 6 to 16, Y at least 4 times X, Z = 2.");
    int run=w-4;
    auto centre=[&](int t) {
        int first=h/4-run/2,last=h-first-run;
        return w+std::clamp(t-first,0,run)-std::clamp(t-(h/2-run),0,2*run)+std::clamp(t-last,0,run);
    };
    int mid=centre(y),step=centre(y+1)-mid;
    unsigned result=slot;
    for(int sign:{-1,1}) {
        int end=h/4-run/2,tip=h-end;
        int gap=sign*(2*x+1+sign-mid)-std::min(0,sign*step)+2-4;
        if(tapered && y>=tip){
            int depth=gap/2+1;
            auto cut=y==tip?phase(slot,sign,z?3:-3,2,depth,2):phase(slot,sign,z?3:-3,0,depth,0);
            result=intersect(result,cut);
            continue;
        }
        int axis=z?3:-3;
        auto cut=step?phase(slot,sign,axis,-sign*step*2,gap,3):phase(slot,sign,axis,0,gap/2,0);
        result=intersect(result,cut);
    }
    return result;
}
// A thin pointed section with a paired slope at each end. Only a
// fully supported run receives the raised flanks or central ridge.
inline unsigned blade(Key p,Key size,unsigned slot,bool ridge) {
    auto [x,y,z]=p;
    auto [l,h,w]=size;
    require(w>=4 && w%2==0 && l>=2*w && h<=2,
            "Blade needs even Z >= 4, X at least twice Z, Y = 1 flat or 2 folded.");
    int edge=std::min(z,w-1-z),sign=z*2<w?-3:3;
    int tip=w-1,base=w-(ridge && w>=6?4:2);
    if(!y) {
        auto a=phase(slot,sign,-1,0,base-x-2*edge,1);
        auto b=phase(slot,sign,1,0,tip-(l-1-x)-2*edge,1);
        return intersect(a,b);
    }
    if(ridge) {
        if(edge!=w/2-1 || x<1 || x>=l-2)return 0;
        return phase(slot,2,sign,0,2,1); // sloped centre vein
    }
    if(edge || x<base || x>=l-tip)return 0;
    return phase(slot,-sign,2,0,1,0);
}
} // namespace shaping
