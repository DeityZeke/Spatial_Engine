// More brushes over the same lattice clips. A profile describes boundary
// radii at consecutive horizontal grid planes, read from bottom to top.
namespace shaping {
class Turned {
    std::vector<std::pair<int,int>> knots;
    int a,b,r;
    unsigned skin(int x,int z,int u,int v,int lo,int hi,bool inside,unsigned slot) const {
        // One octant. Its support changes from axial to 2:1 to diagonal
        // at fixed integer stations. These interfaces are grid lines.
        int slope=hi-lo,s=inside?-1:1;
        int y=slope>0?-2:2;
        if(z<a){
            int gap=s*(x-lo)+(s>0)+std::max(0,-s*slope);
            return slope?phase(slot,s*u,s*y,0,gap,0):gap>0?0:slot;
        }
        if(z<b){
            int gap=s*(2*x+z-2*lo-a)+(s>0?3:0)+std::max(0,-2*s*slope);
            return slope?phase(slot,s*u,s*y,s*v,gap,3):phase(slot,s*u,s*v,0,gap,1);
        }
        int gap=s*(x+z-lo-(a+b)/2)+(s>0?2:0)+std::max(0,-s*slope);
        return slope?phase(slot,s*u,s*v,s*y,gap,2):phase(slot,s*u,s*v,0,gap,0);
    }
public:
    Turned(Key dims,int station,bool eight,std::wstring_view text):a(station),b(station+(eight?0:2)),r(dims[0]/2) {
        require(dims[0]==dims[2] && !(dims[0]%2) && a>0 && a<=r,"Turn needs even matching X/Z. Wall sets the first flat run.");
        auto read=[&] {
            int n=0;
            require(!text.empty() && text.front()>=L'0' && text.front()<=L'9',"Enter outer/inner radii, e.g. 9/0 10/0 11/7 12/8");
            while(!text.empty() && text.front()>=L'0' && text.front()<=L'9'){
                n=10*n+int(text.front()-L'0');text.remove_prefix(1);
                require(n<=r,"Radius exceeds half the section width.");
            }
            return n;
        };
        int minRadius=b+(b-a)/2;
        while(!text.empty()){
            if(text.front()==L' '){text.remove_prefix(1);continue;}
            int outer=read();
            require(!text.empty() && text.front()==L'/',"Separate radii with /");
            text.remove_prefix(1);
            int inner=read();
            require(outer>=minRadius && (!inner || (inner>=minRadius && outer-inner>=2)),
                "Reduce Wall (flat run) or increase radii. A hollow wall needs two cells.");
            if(!knots.empty()){
                auto [o,i]=knots.back();
                require(std::abs(o-outer)<=1 && (!i || (inner && std::abs(i-inner)<=1)),
                    "Change by at most one cell per layer. Keep the bore open.");
            }
            knots.emplace_back(outer,inner);
        }
        require(knots.size()==size_t(dims[1]+1),"Enter Y + 1 radius pairs from bottom to top.");
    }
    unsigned operator()(Key p,unsigned slot) const {
        int x=p[0]-r,z=p[2]-r,u=x<0?-1:1,v=z<0?-3:3;
        if(x<0)x=-1-x;
        if(z<0)z=-1-z;
        if(z>x){std::swap(x,z);std::swap(u,v);}
        auto [o,i]=knots[p[1]];
        auto [next,hole]=knots[p[1]+1];
        auto word=skin(x,z,u,v,o,next,false,slot);
        if(!i || !word)return word;
        return intersect(word,skin(x,z,u,v,i,hole,true,slot));
    }
};
// Crown cuts start with the exact same section operations as a manual
// stroke. A crossing that cannot be represented cancels that trial only.
inline Stroke weather(Key size,Key origin,const Object &target,unsigned slot,unsigned seed) {
    require(size[0]>=12 && size[1]>=8 && size[2]>=12 && seed && seed<=65535,"Rock needs at least 12 x 8 x 12 and seed 1-65535.");
    Object block;
    auto [w,h,d]=size;
    for(int x=0;x<w;++x)for(int y=0;y<h;++y)for(int z=0;z<d;++z)block.put({x,y,z},slot);
    auto random=[&](int n){seed=1664525u*seed+1013904223u;return int((seed>>8)%n);};
    auto trim=[&](int plane,int corner,int depth,int op) {
        try {
            auto edits=shape(block,{{},size,corner,depth,plane},op);
            for(auto &e:edits)block.put(e.p,e.after);
        } catch(const std::invalid_argument &){return false;}
        return true;
    };
    int span=std::min(w,d);
    for(int i=1;i<=4;++i) {
        int depth=span/6+random(span/4);
        trim(0,i,depth,diagonal);
        // Keep the shared edges diagonal for native two-plane corners.
    }
    for(int p:{1,2})for(int i:{3,4,1,2}){
        int bound=std::min(p==1?w:d,h);
        int depth=i>=3?bound/3+random(bound/3):1+random(bound/4);
        for(;depth>0;--depth)if(trim(p,i,depth,diagonal))break;
    }
    require(block.cells>size_t(w*h*d/4),"Excessive material removal.");
    Stroke out;
    block.each([&](Key p,unsigned word) {
        for(int i=0;i<3;++i)p[i]+=origin[i];
        require(!target.at(p),"Move the blank away from existing cells.");
        out.push_back({p,0,word});
    });
    return out;
}
// Rising ribbon. Each slope uses complementary lower and upper wedges.
// The tip narrows on a straight run, away from the folding planes.
inline unsigned ribbon(Key p,Key size,unsigned slot) {
    auto [x,y,z]=p;auto [l,h,w]=size;
    require(w>=4 && !(w%2) && h>=3 && l>=h+w+3,"Blade needs even Z >= 4, Y >= 3 and X >= Y + Z + 3.");
    int edge=std::min(z,w-1-z),k=x-w/2;
    if(x<w/2-1-edge || l-1-x<2*(w/2-1-edge))return 0;
    if(k<0)return !y?slot:0;
    if(k>=h-1)return y==h-1?slot:0;
    if(y==k)return phase(slot,1,-2,0,1,0);
    if(y==k+1)return phase(slot,-1,2,0,1,0);
    return 0;
}
// One eighth of a rosette is repeated with alternating cardinal and
// diagonal grid fits. An explicit hub connects the eight tapered blades.
inline unsigned rosette(Key p,Key size,unsigned slot) {
    auto [w,h,d]=size;
    require(w==d && w>=18 && w<=60 && !(w%2) && h==2,"Rosette needs even X = Z (18..60), Y = 2.");
    int a=std::abs(2*p[0]+1-w),b=std::abs(2*p[2]+1-w);
    int u=p[0]*2<w?-1:1,v=p[2]*2<w?-3:3;
    if(a<b){std::swap(a,b);std::swap(u,v);}
    int r=w/2,half=std::max(2,r/5);
    bool diagonal=a-b<2*b;
    int along=diagonal?int((a+b)*.353553):a/2;
    int side=diagonal?int((a-b)*.353553):b/2;
    int end=r-(diagonal?1:0);
    if(along>=end || (along>=r/3 && side>=std::min({half,1+along/4,1+end-along})))return 0;
    if(!p[1]) {
        if(!diagonal && along==end-1 && side==1)return phase(slot,u,v,0,1,0);
        return slot;
    }
    if(along<r/2 || along>=end-1 || side!=half-1)return 0;
    return phase(slot,-v,2,0,1,0);
}
}
