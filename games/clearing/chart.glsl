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
ivec2 chartIndex(vec2 p,ivec3 grid) {
    return ivec2(stationIndex(p.x,grid.x,9,grid.y),
                 stationIndex(p.y,grid.x+1,9*grid.y,grid.z));
}
int faceCode(int root,int part) {
    return int((words[root+5]>>(part==0?0u:4u))&15u);
}
bool hollow(vec3 p);
ivec3 shapeGrid(bool basin);
StrataHit traceRegion(vec3 o,vec3 d,float limit,bool basin) {
    StrataHit miss=StrataHit(-1.,0,0,vec2(0),vec3(0));
    if(chartStart<=0.)return miss;
    vec3 inv=1./mix(d,vec3(1.e-12),lessThan(abs(d),vec3(1.e-12)));
#ifdef FORMATION_LAB
    vec3 minimum=vec3(-24,-8,-24),maximum=vec3(24,20,24);
#else
    vec3 minimum=basin?vec3(-160,-18,608):vec3(-128,-12,544);
    vec3 maximum=basin?vec3(-32,34,736):vec3(-64,16,608);
#endif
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
vec3 cornerNormal(int i,int j,vec3 n,int materialId) {
    int bits=int(words[i+6+j]);
    vec3 v=vec3(bitfieldExtract(bits,0,10),bitfieldExtract(bits,10,10),bitfieldExtract(bits,20,10))/511.;
    if(faceCode(i,j)!=materialId)return n;
    return mix(n,v,smoothstep(.30,.74,dot(n,v)));
}
