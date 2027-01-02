// Maker geology brushes. Freeze the result as editable native shape words.
// The seed drives a small list of supports and a fracture, never the camera.
namespace stone {
enum Form {automatic,fractured,worn,layered,pebble,moss,column};
struct Settings {
    unsigned form,seed,sides,depth,rough,split,sanding;
};
constexpr unsigned primary=12;
constexpr std::array<const char *,primary> names{"Granite","Basalt","Limestone","Sandstone","Slate","Obsidian",
    "Marble","Quartz","Shale","Iron ore","Clay","Sand"};
constexpr Form usual[]{fractured,column,worn,layered,layered,fractured,worn,fractured,layered,fractured,worn,pebble};
Object blank(unsigned scale){
    Object o;o.scale=scale;o.name="Stone";
    o.palette={0,0x918582,0x484856,0xc4b992,0xb97446,0x586778,0x262338,0xe2ded0,0xe5d4cc,0x766a62,0x8d432a,0xbc6246,0xd6af75,
        0x574d51,0x363647,0x978760,0xe3ad72,0x344251,0x504564,0x7a838b,0xfff7ee,0x524844,0xd07940,0x485825,0x889439};
    constexpr unsigned strength[]{68,28,48,52,32,16,23,21,45,69,31,57};
    o.field=clearing::appearance::pack(4,2,46,1,0);
    for(unsigned i=1;i<=primary;++i){
        o.labels[i]=names[i-1];
        auto form=usual[i-1];
        o.paintFields[i]=clearing::appearance::pack(form==layered?3:4,2,strength[i-1],i==1?0:1,form==column?1:0);
        if(i<=10){o.labels[i+12]=o.labels[i]+" II";o.paintFields[i+12]=o.paintFields[i];}
    }
    o.labels[23]="Moss";o.labels[24]="Tips";
    o.paintFields[23]=o.paintFields[24]=clearing::appearance::pack(4,5,65,0,0);
    return o;
}

// Approximate the local boundary by a native 1:1, 2:1 or three-axis
// plane. Quantization makes the stored shape the exact downstream solid.
unsigned facet(unsigned paint,double distance,Vec n){
    std::array<int,3> axes{0,1,2};
    auto weight=[&](int i){return std::abs(n[i]);};
    std::sort(axes.begin(),axes.end(),[&](int i,int j){
        return weight(i)==weight(j)?i<j:weight(i)>weight(j);
    });
    auto sign=[&](int i){return (i+1)*(n[i]<0?-1:1);};
    int a=axes[0],b=axes[1],c=axes[2];
    double x=weight(a),y=weight(b),z=weight(c);
    if(y<.26*x || x<1.e-8)return distance<=0?paint:0;
    bool steep=y<.70*x,third=!steep && z>=.36*x;
    int sum=third?(z<.7*x?5:3):steep?3:2;
    double gap=.5*sum+distance*sum/(x+y+(third?z:0));
    int depth=int(std::floor(gap+.5));
    if(sum==5)return shaping::phase(paint,sign(a),sign(b),sign(c),depth,3);
    return shaping::phase(paint,sign(a),sign(b),sign(c),depth,third?2:steep?1:0);
}

Stroke generate(Key size,Key origin,const Object &target,unsigned slot,Settings s){
    using shaping::require;
    auto [w,h,d]=size;
    require(w>=8 && h>=5 && d>=8 && w<=256 && h<=256 && d<=256 && w*h*d<=131072,"Stone needs at least 8 x 5 x 8 and at most 131072 cells.");
    for(int j=0;j<3;++j)require(origin[j]>=-256 && origin[j]<=256-size[j],"Stone outside editable region.");
    require(slot && slot<=primary && target.labels.size()==25 && target.labels[slot]==names[slot-1] &&
            target.labels[23]=="Moss","Start with New stone and select a mineral from the first row.");
    require(s.form<=column && s.seed && s.seed<=65535 && s.sides>=4 && s.sides<=16 &&
            s.depth<=100 && s.rough<=100 && s.split<=100 && s.sanding<=100,
            "Seed 1-65535, sides 4-16, all percentages 0-100.");
    auto form=s.form?Form(s.form):usual[slot-1];
    bool round=form==worn || form==pebble || form==moss;
    bool stack=form==layered,tower=form==column;
    unsigned state=s.seed;
    auto roll=[&]{state=state*1664525u+1013904223u;return (state>>8)/16777216.;};
    double phase=roll()*6.283185307,wear=.01*s.rough;
    double lean=(roll()-.5)*wear*(tower?.17:.56);
    double slope=(roll()-.5)*wear*(stack?.13:tower?.37:.61);
    double split=(roll()-.5)*.87,skew=(roll()-.5)*1.2;
    double bevel=s.depth*.01, radius=.5*std::min(w,d);
    struct Plane {double u,v,bias,tilt;};
    std::vector<Plane> rim;
    for(unsigned j=0;j<s.sides;++j){
        double a=phase+(j+.46*wear*(roll()-.5))*6.283185307/s.sides;
        rim.push_back({std::cos(a),std::sin(a),.92+wear*(roll()-.64)*(tower?.12:.31),
                       (roll()-.5)*wear*(tower?.06:.38)});
    }
    int bands=std::clamp(h/4,2,9);
    // Normalized axes choose proportions. Distances below use cell units.
    auto field=[&](double i,double j,double k){
        double y=2*j/h-1,x=2*i/w-1+lean*y,z=2*k/d-1;
        double strata=(j+.5*slope*i+.035*k)*bands/h;
        double rift=std::abs(x+skew*z-split+.06*std::sin(5*z+phase));
        double seam=std::max(0.,1.-rift*7.)*s.split*.01;
        double rough=wear*(.54*std::sin(5*x+phase+2*y)*std::cos(4*z-3*y)+.36*std::sin(9*z+7*y+phase));
        double cap=(y+slope*x+.13*lean*z)*.5*h;
        double top=cap-.43*h,bottom=-j;
        double edge=-2.;
        for(auto p:rim)edge=std::max(edge,p.u*x+p.v*z-p.bias+p.tilt*y);
        if(round){
            double e=form==pebble?1.:.81;
            double a=std::sqrt(x*x+z*z+e*(y+.07+slope*x)*(y+.07+slope*x));
            double dist=(a-.954)*std::min(radius,.5*h);
            double cut=(edge-.25+.30*bevel)*radius;
            return std::max({bottom,dist+rough*(form==pebble?.28:1.)+seam*.15*h,cut});
        }
        double bed=stack?std::pow(std::abs(std::cos(strata*3.14159265)),8):0.;
        double side=edge*radius+rough*(tower?.13:stack?.47:.64)+bed*bevel*2.4;
        double shoulder=bevel*std::min(radius,.55*h)*(tower?.21:stack?.28:1.15);
        double crown=top+seam*.34*h;
        // Two differently inclined breaks keep the crown and toe distinct.
        return std::max({side,bottom,crown,side+.83*crown+shoulder,side+bottom+shoulder*.42});
    };
    std::vector<unsigned> words(w*h*d);
    auto at=[&](Key p){return (p[0]*d+p[2])*h+p[1];};
    Key core{};
    double deepest=0;
    for(int i=0;i<w;++i)for(int k=0;k<d;++k)for(int j=0;j<h;++j){
        double x=i+.5,y=j+.5,z=k+.5;
        double f=field(x,y,z);
        if(f>1.1)continue;
        unsigned paint=slot;
        double band=y+.5*slope*x+.035*z;
        double wave=std::sin(.31*x+phase)+std::sin(.54*z+.19*x)+.53*std::cos(.83*y-.4*z);
        if(slot<=10){
            bool accent=stack?std::cos(6.283185307*bands*band/h)>.56:
                slot==7 || slot==8?std::abs(std::sin(.23*x+.36*y+.11*z+.67*wave))<.12:
                slot==10?wave>.52:tower?std::sin(x*.54+z*.43)+.17*wave>.85:
                slot==1?roll()<.089:wave>1.68;
            if(accent)paint+=12;
        }
        if(form==moss && y/h+.17*wave>.74 && f>-2.1)paint=wave>1.06?24:23;
        unsigned word=paint;
        if(f> -1.1){
            constexpr double a=.32;
            Vec n{field(x+a,y,z)-field(x-a,y,z),field(x,y+a,z)-field(x,y-a,z),
                  field(x,y,z+a)-field(x,y,z-a)};
            word=facet(paint,f,n*(.5/a));
        }
        Key p{i,j,k};
        words[at(p)]=word;
        if(word && f<deepest){deepest=f;core=p;}
    }
    require(deepest<0,"Empty stone");

    // Quantization can leave unsupported slivers. Grow from the deepest
    // cell, requiring a shared face interior witness on both sides. Cache
    // 4 x 4 conservative masks by native plane and orientation, ignoring paint.
    using Masks=std::array<unsigned,6>;
    std::map<unsigned,Masks> cache;
    auto masks=[&](unsigned word)->const Masks &{
        auto [it,fresh]=cache.try_emplace(word>>12);
        if(!fresh)return it->second;
        auto &sides=it->second;
        sides.fill(65535);
        constexpr Vec unit[]{{1,0,0},{0,1,0},{0,0,1}};
        for(auto &plane:hull(word))if(plane.side>=6){
            double limit=dot(plane.vertices.front(),plane.normal)-1.e-6;
            for(int side=0;side<6;++side){
                int axis=side/2;
                Vec c=unit[axis]*(side%2?.5:-.5);
                for(int t=0;t<16;++t){
                    auto v=c+unit[(axis+1)%3]*((t%4-1.5)*.25)+unit[(axis+2)%3]*((t/4-1.5)*.25);
                    if(dot(v,plane.normal)>=limit)sides[side]&=~(1u<<t);
                }
            }
        }
        return sides;
    };
    Object block;
    std::vector<Key> queue{core};
    block.put(core,words[at(core)]);
    for(size_t n=0;n<queue.size();++n){
        Key p=queue[n];
        const auto &faces=masks(words[at(p)]);
        for(int side=0;side<6;++side){
            Key q=p;
            int axis=side/2;
            q[axis]+=side%2?1:-1;
            if(q[axis]<0 || q[axis]>=size[axis])continue;
            unsigned word=words[at(q)];
            if(word && !block.at(q) && (faces[side]&masks(word)[side^1])){
                block.put(q,word);
                queue.push_back(q);
            }
        }
    }
    // Sand only eligible exposed radial faces. Axial caps and fractures
    // keep their native normals. Elliptical blanks retain hard facets.
    std::map<Key,unsigned> finishes;
    if(s.sanding && w==d){
        for(auto e:shaping::shape(block,{{},size},shaping::sand)){
            if(e.p[1]*100<h*int(s.sanding))
                finishes[e.p]=art::Finish{1,2*origin[2]+d,2*origin[0]+w,
                    art::Finish::read(e.nextFinish).face,false}.pack();
        }
    }
    Stroke out;
    block.each([&](Key p,unsigned word){
        auto it=finishes.find(p);
        for(int i=0;i<3;++i)p[i]+=origin[i];
        require(!target.at(p),"Move stone clear of existing cells.");
        out.push_back({p,0,word,0,it==finishes.end()?0u:it->second});
    });
    return out;
}
}
