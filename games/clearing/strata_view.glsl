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
ivec2 chartIndex(vec2 p) {
    return ivec2(stationIndex(p.x,int(chartStart),9,int(cols)),
                 stationIndex(p.y,int(chartStart)+1,9*int(cols),int(rows)));
}
int faceCode(int root,int part) {
    return int((words[root+5]>>(part==0?0u:4u))&15u);
}
int strataSample(vec3 p) {
    ivec2 k=chartIndex(p.xz);
    int row=9*int(cols),a=int(chartStart)+9*k.x+row*k.y;
    vec2 uv=(p.xz-station(a))/(station(a+row+9)-station(a));
    vec3 h=levels(a)*(1.-max(uv.x,uv.y))+levels(a+row+9)*min(uv.x,uv.y)
          +levels(a+(uv.x<=uv.y?row:9))*abs(uv.x-uv.y);
    return p.y<h.x?faceCode(a,0):p.y>=h.y && p.y<h.z?faceCode(a,2):0;
}
StrataHit strataTrace(vec3 o,vec3 d,float limit) {
    StrataHit miss=StrataHit(-1.,0,0,vec2(0),vec3(0));
    if(chartStart<=0.)return miss;
    vec3 inv=1./mix(d,vec3(1.e-12),lessThan(abs(d),vec3(1.e-12)));
    vec3 l=(vec3(-128,-12,544)-o)*inv,h=(vec3(-64,16,608)-o)*inv;
    vec3 lo=min(l,h),hi=max(l,h);
    float t=max(.0002,max(lo.x,max(lo.z,lo.y)));
    float end=min(limit,min(hi.x,min(hi.z,hi.y)));
    if(t>end)return miss;
    ivec2 k=chartIndex(o.xz+t*d.xz),stepDir=ivec2(sign(d.xz));
    int row=9*int(cols);
    for(int pass=0;pass<int(rows+cols);++pass) {
        int a=int(chartStart)+9*k.x+row*k.y;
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
        for(int halfId=0;halfId<2;++halfId) {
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
                hit=StrataHit(q,a,j,uv,n);
            }
        }
        if(hit.t>=0.)return hit;
        if(finish>=end)break;
        if(edge.x<=edge.y)k.x+=stepDir.x;
        if(edge.y<=edge.x)k.y+=stepDir.y;
        if(k.x<0 || k.y<0 || k.x>=int(cols)-1 || k.y>=int(rows)-1)break;
        t=finish;
    }
    return miss;
}
vec3 cornerNormal(int i,int j,vec3 n,int materialId) {
    int bits=int(words[i+6+j]);
    vec3 v=vec3(bitfieldExtract(bits,0,10),bitfieldExtract(bits,10,10),bitfieldExtract(bits,20,10))/511.;
    return faceCode(i,j)==materialId && dot(n,v)>.66?v:n;
}
vec3 strataShade(StrataHit hit,vec3 d) {
    int i=hit.root,j=hit.part,m=faceCode(i,j==3?0:j);
    float t=hit.t;
    vec3 n=hit.n,p=eye+d*t;
    if(flatLight==0. && j!=3 && (words[i+5]&(j==0?256u:512u))!=0u) {
        int row=9*int(cols);
        vec2 uv=hit.uv;
        n=normalize(cornerNormal(i,j,n,m)*(1.-max(uv.x,uv.y))+
            cornerNormal(i+row+9,j,n,m)*min(uv.x,uv.y)+
            cornerNormal(i+(uv.x<=uv.y?row:9),j,n,m)*abs(uv.x-uv.y));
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
    for(int ray=0;ray<4;++ray) {
        vec3 dir=ray==0?sun:normalize((ray==1?vec3(.07,1,.13):ray==2?
                    vec3(.43,.5,-.63):vec3(-.53,.4,.58))+.65*hit.n);
        float reach=ray==0?50.:12.;
        float block=dot(dir,hit.n)<=0.?0.:strataTrace(origin,dir,reach).t;
        if(ray==0)sunlight=block<0.?max(dot(n,sun),0.):0.;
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
    vec3 toward=beacon.xyz-p;
    float dist=length(toward);
    if(dist<beacon.w && dist>.01 && dot(n,toward)>0. && strataTrace(origin,toward/dist,dist-.01).t<0.)
        light+=vec3(10.,5.4,2.3)*dot(n,toward/dist)*pow(1.-dist*dist/(beacon.w*beacon.w),2.)/(.3+dist*dist);
    return mix(displayRange(albedo*light*ao),mist,1.-exp(-.00087*t));
}
