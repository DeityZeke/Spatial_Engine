// Non-uniform projected grid. One 9-word record per shared vertex.
// Use the same low-low to high-high diagonal as Strata::column and emit.
struct StrataHit {float t;int root;int part;vec2 uv;vec3 n;};
vec2 station(int i) {
    return uintBitsToFloat(uvec2(words[i],words[i+1]));
}
vec3 levels(int i) {
    return uintBitsToFloat(uvec3(words[i+2],words[i+3],words[i+4]));
}
int stationIndex(float q,int start,int stride,int count) {
    int a=0,b=count-1;
    while(a+1<b) {
        int m=(a+b)>>1;
        if(uintBitsToFloat(words[start+stride*m])<=q)a=m;else b=m;
    }
    return a;
}
// The district carries material beds and two cell-derived shoulder
// profiles, packed once alongside the physical station heights.
int header(){return int(abs(district));}
float datum(int k){return uintBitsToFloat(words[header()+k]);}
int bedRock(float y) {
    int h=header(),m=0;
    for(int i=0;i<int(words[h+2]);++i){
        if(y<datum(4+2*i))break;
        m=int(words[h+5+2*i]);
    }
    return m;
}
vec3 boreOrigin(){return vec3(datum(104),datum(105),datum(106));}
bool hollow(vec3 p){
    vec3 v=p-boreOrigin();
    if(v.y<0. || abs(v.x)>datum(107) || abs(v.z)>datum(56))return false;
    int offset=abs(v.x)<datum(108)?80:56;
    if(offset==80) {
        v.z-=datum(109);
        v.y-=datum(110)+datum(111)*v.z;
        if(district>0. || v.y<0. || abs(v.z)>datum(80))return false;
    }
    int count=int(words[header()+offset+1]);
    for(int i=0;i<count;++i)
        if(v.y>=datum(offset+3+2*i)+datum(offset+2+2*i)*abs(v.z))return false;
    return true;
}
ivec3 shapeGrid(bool basin){
    if(basin)return ivec3(header()+128,int(words[header()]),int(words[header()+1]));
    return ivec3(int(chartStart),int(cols),int(rows));
}
ivec2 chartIndex(vec2 p,ivec3 grid) {
    return ivec2(stationIndex(p.x,grid.x,9,grid.y),
                 stationIndex(p.y,grid.x+1,9*grid.y,grid.z));
}
int faceCode(int root,int part) {
    return int((words[root+5]>>(part==0?0u:4u))&15u);
}
int strataSample(vec3 p) {
    bool basin=basinAt(p.xz);
    if(basin && hollow(p))return 0;
    ivec3 grid=shapeGrid(basin);
    ivec2 k=chartIndex(p.xz,grid);
    int row=9*grid.y,a=grid.x+9*k.x+row*k.y;
    vec2 uv=(p.xz-station(a))/(station(a+row+9)-station(a));
    vec3 h=levels(a)*(1.-max(uv.x,uv.y))+levels(a+row+9)*min(uv.x,uv.y)
          +levels(a+(uv.x<=uv.y?row:9))*abs(uv.x-uv.y);
    if(p.y<h.x || (p.y>=h.y && p.y<h.z))return basin?bedRock(p.y):faceCode(a,p.y<h.x?0:2);
    return 0;
}
struct BoreClip {vec2 range;vec3 front;vec3 back;};
void planeCut(inout BoreClip c,vec3 o,vec3 d,vec3 n,float bound) {
    float rate=dot(n,d),delta=bound-dot(n,o);
    if(abs(rate)<1.e-9) {if(delta<0.)c.range.x=1.e20;return;}
    float t=delta/rate;
    if(rate<0. && t>c.range.x) {c.range.x=t;c.front=-n;}
    if(rate>0. && t<c.range.y) {c.range.y=t;c.back=-n;}
}
// Analytic clipping of the two mouths and, after a cut, the connecting
// wedge. Only expose faces that separate rock from void.
StrataHit passageHit(vec3 o,vec3 d,float limit,StrataHit hit) {
    vec3 v=o-boreOrigin();
    vec3 inv=1./mix(d,vec3(1.e-12),lessThan(abs(d),vec3(1.e-12)));
    vec3 a=(vec3(-datum(107),0,-datum(56))-v)*inv,b=(vec3(datum(107),datum(59),datum(56))-v)*inv;
    vec3 lo=min(a,b),hi=max(a,b);
    if(max(max(lo.x,lo.z),max(0.,lo.y))>min(min(hi.x,hi.z),min(limit,hi.y)))return hit;
    [[dont_unroll]] for(int part=0;part<(district<0.?3:2);++part) {
        int offset=part==2?80:56;
        float left=part==0?-datum(107):part==1?datum(108):-datum(108);
        float right=part==0?-datum(108):part==1?datum(107):datum(108);
        BoreClip c=BoreClip(vec2(-1.e18,1.e18),vec3(0),vec3(0));
        planeCut(c,v,d,vec3(-1,0,0),-left);planeCut(c,v,d,vec3(1,0,0),right);
        vec3 local=v;
        float sill=0.,grade=0.;
        if(part==2){local.z-=datum(109);sill=datum(110);grade=datum(111);}
        planeCut(c,local,d,vec3(0,-1,grade),-sill);
        [[dont_unroll]] for(int side=-1;side<=1;side+=2){
            planeCut(c,local,d,vec3(0,0,side),datum(offset));
            for(int j=0;j<int(words[header()+offset+1]);++j)
                planeCut(c,local,d,vec3(0,1,-grade-side*datum(offset+2+j*2)),sill+datum(offset+3+j*2));
        }
        if(c.range.x>=c.range.y)continue;
        [[dont_unroll]] for(int j=0;j<2;++j) {
            float t=c.range[j];
            if(t<.0002 || t>limit || (hit.t>=0. && t>=hit.t))continue;
            vec3 p=o+t*d,n=normalize(j==0?c.front:c.back);
            if(strataSample(p-n*.001)!=0)
                hit=StrataHit(t,header()+128,4,vec2(0),n);
        }
    }
    return hit;
}
StrataHit traceRegion(vec3 o,vec3 d,float limit,bool basin) {
    StrataHit miss=StrataHit(-1.,0,0,vec2(0),vec3(0));
    if(chartStart<=0.)return miss;
    vec3 inv=1./mix(d,vec3(1.e-12),lessThan(abs(d),vec3(1.e-12)));
    vec3 minimum=basin?vec3(-160,-18,608):vec3(-128,-12,544);
    vec3 maximum=basin?vec3(-32,34,736):vec3(-64,16,608);
    vec3 l=(minimum-o)*inv,h=(maximum-o)*inv;
    vec3 lo=min(l,h),hi=max(l,h);
    float t=max(.0002,max(lo.x,max(lo.z,lo.y)));
    float end=min(limit,min(hi.x,min(hi.z,hi.y)));
    if(t>end)return miss;
    ivec3 grid=shapeGrid(basin);
    ivec2 k=chartIndex(o.xz+t*d.xz,grid),stepDir=ivec2(sign(d.xz));
    int row=9*grid.y;
    for(int pass=0;pass<grid.y+grid.z;++pass) {
        int a=grid.x+9*k.x+row*k.y;
        vec2 xy=station(a),opp=station(a+row+9),scale=1./(opp-xy);
        vec2 edge=(mix(xy,opp,greaterThanEqual(d.xz,vec2(0)))-o.xz)*inv.xz;
        float finish=min(end,min(edge.x,edge.y));
        vec3 A=levels(a),D=levels(a+row+9);
        StrataHit hit=miss;
        if(pass==0 && t>.0002 && t==max(lo.x,lo.z)) {
            vec2 uv=clamp((o.xz+d.xz*t-xy)*scale,0.,1.);
            float floorY=A.x*(1.-max(uv.x,uv.y))+D.x*min(uv.x,uv.y)+
                levels(a+(uv.x<=uv.y?row:9)).x*abs(uv.x-uv.y);
            if(o.y+d.y*t<floorY)return StrataHit(t,a,3,uv,
                lo.x>lo.z?vec3(-sign(d.x),0,0):vec3(0,0,-sign(d.z)));
        }
        [[dont_unroll]] for(int halfId=0;halfId<2;++halfId) {
            bool left=halfId==0;
            vec3 M=levels(a+(left?row:9));
            bool roof=A.y<A.z || D.y<D.z || M.y<M.z;
            bool gap=A.x<A.y || D.x<D.y || M.x<M.y;
            if(min(o.y+d.y*t,o.y+d.y*finish)>max(A.z,max(D.z,M.z))+.001)continue;
            vec3 dx=(left?D-M:M-A)*scale.x,dz=(left?M-A:D-M)*scale.y;
            vec3 slope=vec3(d.y)-dx*d.x-dz*d.z;
            vec3 time=(A-vec3(o.y)+dx*(o.x-xy.x)+dz*(o.z-xy.y))/slope;
            for(int j=roof && !gap?2:0;j<(roof?3:1);++j) {
                float q=time[j];
                if(!(q>=t-.00015 && q<=finish+.00015 && q>.0001) || (hit.t>=0. && q>=hit.t))continue;
                vec2 uv=clamp((o.xz-xy+d.xz*q)*scale,0.,1.);
                if(left?uv.x>uv.y+.0002:uv.x<uv.y-.0002)continue;
                vec3 n=normalize(vec3(-dx[j],1.,-dz[j]))*(j==1?-1.:1.);
                if(basin && hollow(o+d*q))continue;
                hit=StrataHit(q,a,j,uv,n);
            }
        }
        if(hit.t>=0.)return hit;
        if(finish>=end)break;
        if(edge.x<=edge.y)k.x+=stepDir.x;
        if(edge.y<=edge.x)k.y+=stepDir.y;
        if(k.x<0 || k.y<0 || k.x>=grid.y-1 || k.y>=grid.z-1)break;
        t=finish;
    }
    return miss;
}
StrataHit strataTrace(vec3 o,vec3 d,float limit){
    StrataHit best=StrataHit(-1.,0,0,vec2(0),vec3(0));
    if(chartStart<=0.)return best;
    // Inside the protected central rock all exposed faces are from
    // the subtraction. No chart triangle can cut this ray before its
    // first exit. The portals still need the full regional comparison.
    bool firstBore=district!=0. && airTime!=-4. && abs(o.x+96.)<12. && hollow(o);
    if(firstBore) {
        best=passageHit(o,d,limit,best);
        // Only a confirmed face bounds the ray. A grazing miss may
        // leave the gallery vertically within this same X interval.
        if(best.t>=0.) {
            limit=best.t;
            if(abs(o.x+96.+d.x*limit)<12.)return best;
        }
    }
    [[dont_unroll]] for(int i=0;i<(district==0.?1:2);++i){
        StrataHit q=traceRegion(o,d,limit,i==1);
        if(q.t>=0. && q.t<limit){best=q;limit=q.t;}
    }
    if(district!=0. && !firstBore)best=passageHit(o,d,limit,best);
    return best;
}
vec3 cornerNormal(int i,int j,vec3 n,int materialId) {
    int bits=int(words[i+6+j]);
    vec3 v=vec3(bitfieldExtract(bits,0,10),bitfieldExtract(bits,10,10),bitfieldExtract(bits,20,10))/511.;
    if(faceCode(i,j)!=materialId)return n;
    return mix(n,v,smoothstep(.30,.74,dot(n,v)));
}
vec3 strataShade(StrataHit hit,vec3 d) {
    int i=hit.root,j=hit.part,m=faceCode(i,j==3?0:j);
    float t=hit.t;
    vec3 n=hit.n,p=eye+d*t;
    bool basin=district!=0. && i>=header()+128;
    if(flatLight==0. && j<3 && (words[i+5]&(j==0?256u:512u))!=0u) {
        int row=9*shapeGrid(basin).y;
        vec2 uv=hit.uv;
        n=normalize(cornerNormal(i,j,n,m)*(1.-max(uv.x,uv.y))+
            cornerNormal(i+row+9,j,n,m)*min(uv.x,uv.y)+
            cornerNormal(i+(uv.x<=uv.y?row:9),j,n,m)*abs(uv.x-uv.y));
    }
    if(basin)m=bedRock(p.y-.0001*hit.n.y);
    // Preview only on the actual web face under the survey tool. The
    // local dry view can borrow the two unused wet-area components.
    if(basin && j==4 && district>0. && probe.z==0. && wetArea.y==1. && inspectMode==0.
       && abs(abs(p.x-datum(104))-datum(108))<.001) {
        float z=p.z-datum(106)-wetArea.x;
        float y=p.y-datum(105)-datum(110)-datum(111)*z;
        float edge=min(y,datum(80)-abs(z));
        for(int k=0;k<int(words[header()+81]);++k){
            float slope=datum(82+2*k);
            edge=min(edge,(datum(83+2*k)+slope*abs(z)-y)*inversesqrt(1.+slope*slope));
        }
        float line=max(.009,t*.0018);
        if(abs(edge)<line)return vec3(.59,1.,.84);
    }
    vec2 uv=vec2(p.x+.58*p.z,p.y+.19*p.z);
    float detail=1.-smoothstep(18.,120.,t);
    float lintel=p.y+.43*noise2(p.xz*.123)+.11*noise2(uv*.49);
    float bed=noise2(vec2(dot(p.xz,vec2(.07,.04)),lintel*2.2));
    float band=1.-smoothstep(.018,.064+.002*t,abs(fract(lintel*.83)-.50));
    float footprint=t/974./max(.25,abs(dot(d,n)));
    vec2 faceUV=abs(n.y)>.76?p.xz:vec2(p.x+.57*p.z,p.y-.32*p.z);
    float grains=.28*grain(faceUV,.031,footprint)+.22*grain(faceUV,.11,footprint)+.17*grain(faceUV,.37,footprint);
    vec3 albedo=pigment(m);
    albedo*=1.+.32*(bed-.5)-.21*band*detail+.31*(noise2(p.xz*.39)-.5)+grains;
    if(m==7)albedo*=vec3(1.10,.91,.79);
    if(m==6)albedo*=vec3(1.01,1.04,1.12);
    if(m==8)albedo*=vec3(.73,.84,.97);
    // Fine alluvium on flatter ground, with exposed edges and veins.
    float dust=smoothstep(.70,.97,n.y)*(.45+.27*noise2(.69*p.xz)+.18*grains);
    if(m==1 || m==2 || m==3)albedo=mix(albedo,vec3(.81,.623,.398)*(1.+grains),dust);
    if(inspectMode==1.)return albedo;
    if(inspectMode==2.)return n*.5+.5;
    if(inspectMode==3.)return mix(pigment(m)*.43,pigment(m),max(n.y,0.));
    vec3 origin=p+.006*hit.n;
    float skyLight=0.,sunlight=0.;
    // Trace against the physical faces for both sun and sky. A point
    // under the lintel sees a different hemisphere than the crest.
    vec3 toward=beacon.xyz-p;
    float dist=length(toward);
    bool placed=dist<beacon.w && dist>.01 && dot(n,toward)>0.;
    float visible=0.;
    // Negative times select ablations in the dry lighting study only.
    int rays=airTime==-1.?0:airTime==-2.?1:(placed?5:4);
    [[dont_unroll]] for(int ray=0;ray<rays;++ray) {
        vec3 dir=ray==0?sun:normalize((ray==1?vec3(.07,1,.13):ray==2?
                    vec3(.43,.5,-.63):vec3(-.53,.4,.58))+.65*n);
        float reach=ray==0?50.:12.;
        if(ray==4){dir=toward/dist;reach=dist-.01;}
        float block=dot(dir,hit.n)<=0.?0.:strataTrace(origin,dir,reach).t;
        if(ray==4)visible=block<0.?1.:0.;
        else if(ray==0)sunlight=block<0.?max(dot(n,sun),0.):0.;
        else skyLight+=block<0.?.333:.22*smoothstep(0.,reach,block);
    }
    float ao=.48+.52*skyLight;
    if(inspectMode==4.)return vec3(skyLight);
    if(inspectMode==5.)return vec3(sunlight);
    if(inspectMode==6.)return vec3(.03,.79,.56);
    if(inspectMode==7.)return vec3(smoothstep(0.,35.,t));
    if(inspectMode==8.)return vec3(.16,.78,.88);
    if(inspectMode==9.)return pigment(m);
    vec3 light=vec3(.35,.25,.21)*(1.-.46*n.y)+vec3(.31,.48,.68)*skyLight+
        vec3(.93,.76,.55)*sunlight;
    if(lamp>0.)light+=vec3(1.,.87,.62)*lamp*6.*max(0.,dot(n,-d))/(2.+t*t);
    if(visible>0.)
        light+=vec3(10.,5.4,2.3)*dot(n,toward/dist)*pow(1.-dist*dist/(beacon.w*beacon.w),2.)/(.3+dist*dist);
    return mix(displayRange(albedo*light*ao),mist,1.-exp(-.00087*t));
}
