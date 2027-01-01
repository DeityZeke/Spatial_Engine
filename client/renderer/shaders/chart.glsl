// Non-uniform projected grid. One 9-word record per shared vertex.
// Mirrored cells exchange the two ends of both rows before interpolation.
struct StrataHit {float t;int root;int part;vec2 uv;vec3 n;};
vec2 station(int i) {
    return uintBitsToFloat(uvec2(words[i],words[i+1]));
}
vec3 levels(int i) {
    return uintBitsToFloat(uvec3(words[i+2],words[i+3],words[i+4]));
}
// Composed cells carry the selected knot height and both contributors.
// The columns, sections, shadow rays and primary rays all take the
// envelope *after* interpolation. Unsplit triangles use the first word.
bool splitFloor(vec3 a,vec3 m,vec3 d) {
    vec3 delta=vec3(a.y-a.z,m.y-m.z,d.y-d.z);
    return min(delta.x,min(delta.y,delta.z))<0. && max(delta.x,max(delta.y,delta.z))>0.;
}
bool lowerFloor(int i){return (words[i+5]&8192u)!=0u;}
bool composedFloor(int i){
#ifdef FORMATION_LAB
    return true;
#else
    return (words[i+5]&16384u)!=0u;
#endif
}
float floorHeight(int i,int row,vec2 uv) {
    vec2 h=levels(i).yz*(1.-max(uv.x,uv.y))+levels(i+row+9).yz*min(uv.x,uv.y)
           +levels(i+(uv.x<=uv.y?row:9)).yz*abs(uv.x-uv.y);
    return lowerFloor(i)?min(h.x,h.y):max(h.x,h.y);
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
    int row=9*grid.y,z=stationIndex(p.y,grid.x+1,row,grid.z);
#ifndef FORMATION_LAB
    int start=grid.x+z*row;
    if((words[start+5]&1024u)!=0u) {
        float y=station(start).y;
        float v=clamp((p.y-y)/(station(start+row).y-y),0.,1.);
        int lo=0,hi=grid.y-1;
        while(lo+1<hi) {
            int m=(lo+hi)>>1,i=start+9*m;
            if(mix(station(i).x,station(i+row).x,v)<=p.x)lo=m;else hi=m;
        }
        return ivec2(lo,z);
    }
#endif
    return ivec2(stationIndex(p.x,grid.x,9,grid.y),z);
}
#ifndef FORMATION_LAB
bool mirrored(int i){return (words[i+5]&4096u)!=0u;}
// In a trapezoid the two halves can have unequal bases. The signed
// offset from the diagonal uses the base on the same triangle.
vec2 cellUV(vec2 point,vec2 origin,vec2 opposite,vec2 widths) {
    float v=clamp((point.y-origin.y)/(opposite.y-origin.y),0.,1.);
    float gap=point.x-mix(origin.x,opposite.x,v);
    float u=v+gap/(gap*widths.x>0.?widths.x:widths.y);
    return vec2(clamp(u,0.,1.),v);
}
#endif
int faceCode(int root,int part) {
    return int((words[root+5]>>(part==0?0u:4u))&15u);
}
#ifdef STRATA_BASIN_CUTS
bool removedFace(vec3 o,vec3 d,float t,bool entering);
#else
bool hollow(vec3 p);
#endif
ivec3 shapeGrid(bool basin);
StrataHit traceRegion(vec3 o,vec3 d,float limit,bool basin
#ifdef STRATA_BASIN_CUTS
                      ,inout bool crossedVoid
#endif
                      ) {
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
    // A changing edge slope can reverse the X march in a new row.
    // Each trapezoid is convex and can be traversed at most once.
    for(int pass=0;pass<grid.y*grid.z;++pass) {
        int a=grid.x+9*k.x+row*k.y;
        vec2 xy=station(a),opp=station(a+row+9);
        vec2 edge=(mix(xy,opp,greaterThanEqual(d.xz,vec2(0)))-o.xz)*inv.xz;
        int first=a,stride=9;
#ifndef FORMATION_LAB
        bool warped=(words[a+5]&2048u)!=0u;
        vec2 widths=vec2(opp.x-xy.x);
        if(warped) {
            vec2 low=vec2(xy.x,station(a+9).x),high=vec2(station(a+row).x,opp.x);
            vec2 skew=(high-low)/(opp.y-xy.y);
            vec2 rate=d.x-skew*d.z;
            vec2 times=(low-o.x+skew*(o.z-xy.y))/rate;
            float west=rate.x<0.?times.x:1.e25,east=rate.y>0.?times.y:1.e25;
            edge.x=min(west,east);
            stepDir.x=west<east?-1:1;
            widths=vec2(low.y-low.x,high.y-high.x);
            if(mirrored(a)) {
                first=a+9;stride=-9;
                xy.x=low.y;opp.x=high.x;
                widths=-widths;
            }
        } else stepDir.x=int(sign(d.x));
#endif
        vec2 scale=1./(opp-xy);
        float finish=min(end,min(edge.x,edge.y));
        float tolerance=.00015;
#ifdef FORMATION_LAB
        // Close-range specimens can have a 4 mm bevel. Extending the
        // bevel's steep plane by the world tolerance creates false hits.
        tolerance=min(tolerance,max(1.e-7,finish*2.e-6));
#endif
        vec3 A=levels(first),D=levels(first+row+stride);
        StrataHit hit=miss;
        if(pass==0 && t>.0002 && t==max(lo.x,lo.z)) {
            vec2 uv=clamp((o.xz+d.xz*t-xy)*scale,0.,1.);
#ifdef FORMATION_LAB
            float floorY=floorHeight(a,row,uv);
#else
            float floorY=A.x*(1.-max(uv.x,uv.y))+D.x*min(uv.x,uv.y)+
                levels(a+(uv.x<=uv.y?row:9)).x*abs(uv.x-uv.y);
#endif
            if(o.y+d.y*t<floorY)return StrataHit(t,a,3,uv,
                lo.x>lo.z?vec3(-sign(d.x),0,0):vec3(0,0,-sign(d.z)));
        }
        [[dont_unroll]] for(int halfId=0;halfId<2;++halfId) {
            bool left=halfId==0;
            vec3 M=levels(first+(left?row:stride));
            bool composed=composedFloor(a);
            bool fold=composed && splitFloor(A,M,D);
            bool roof=!composed && (A.y<A.z || D.y<D.z || M.y<M.z);
            bool gap=A.x<A.y || D.x<D.y || M.x<M.y;
            float high=composed?max(A.x,max(M.x,D.x)):max(A.z,max(D.z,M.z));
            if(fold && lowerFloor(a))high=max(A.y,max(M.y,D.y));
            if(min(o.y+d.y*t,o.y+d.y*finish)>high+.001)continue;
            vec3 dx=(left?D-M:M-A)*scale.x,dz=(left?M-A:D-M)*scale.y;
#ifndef FORMATION_LAB
            if(warped) {
                dx=(left?D-M:M-A)/(left?widths.y:widths.x);
                dz=(D-A-dx*(opp.x-xy.x))*scale.y;
            }
#endif
            vec3 slope=vec3(d.y)-dx*d.x-dz*d.z;
            vec3 time=(A-vec3(o.y)+dx*(o.x-xy.x)+dz*(o.z-xy.y))/slope;
            for(int j=fold?1:roof && !gap?2:0;j<(fold || roof?3:1);++j) {
                float q=time[j];
                if(!(q>=t-tolerance && q<=finish+tolerance && q>.0001) || (hit.t>=0. && q>=hit.t))continue;
                vec2 uv=clamp((o.xz-xy+d.xz*q)*scale,0.,1.);
#ifndef FORMATION_LAB
                if(warped)uv=cellUV(o.xz+d.xz*q,xy,opp,widths);
#endif
                if(left?uv.x>uv.y+.0002:uv.x<uv.y-.0002)continue;
                if(fold) {
                    vec2 heights=A.yz*(1.-max(uv.x,uv.y))+D.yz*min(uv.x,uv.y)+M.yz*abs(uv.x-uv.y);
                    float diff=(heights.x-heights.y)*(j==1?1.:-1.);
                    if(lowerFloor(a)?diff>.00001:diff<-.00001)continue;
                }
                int part=fold?0:j;
                vec3 n=normalize(vec3(-dx[j],1.,-dz[j]))*(part==1?-1.:1.);
#ifdef STRATA_BASIN_CUTS
                if(basin && removedFace(o,d,q,part==1?slope[j]>0.:slope[j]<0.)) {
                    crossedVoid=true;
                    continue;
                }
#else
                if(basin && hollow(o+d*q))continue;
#endif
                hit=StrataHit(q,a,part,uv,n);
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
    int slot=j;
#ifdef FORMATION_LAB
    // Only the floor is exposed. A nonzero j requests the other
    // contributor's normal at this station.
    j=0;
#else
    // Slot 3 denotes the second normal fan of a composed floor.
    if(j==3){j=0;slot=1;}
#endif
    int bits=int(words[i+6+slot]);
    vec3 v=vec3(bitfieldExtract(bits,0,10),bitfieldExtract(bits,10,10),bitfieldExtract(bits,20,10))/511.;
    if(faceCode(i,j)!=materialId)return n;
    return mix(n,v,smoothstep(.30,.74,dot(n,v)));
}
