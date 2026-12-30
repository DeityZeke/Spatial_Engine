// Sparse voids in the basin projection. Each piece removes the part of
// its support occupied by the original chart. It contributes no new rock.
vec3 cutVector(int i) {
    return uintBitsToFloat(uvec3(words[i],words[i+1],words[i+2]));
}
// 7 bits per extent, in 1/128 m steps. The largest piece spans one
// 0.5 m block. These records describe disjoint support, in block order.
vec3 cutExtent(int i) {
    return vec3((uvec3(words[i+3])>>uvec3(0,7,14))&127u)*(1./128.);
}
// Bit 21 clips a piece above the diagonal of its square YZ section.
bool cutRamp(int i) {return (words[i+3]&(1u<<21))!=0u;}
bool cutContains(vec3 p,vec3 lo,vec3 hi) {
    return all(greaterThanEqual(p,lo)) && all(lessThan(p,hi));
}
// Above 32 pieces a sparse directory follows the boxes. One entry
// per occupied block, high 16 bits key and low 16 bits first box.
ivec2 cutRange(int index,int block,int blocks,int count) {
    int i=index+4+block;
    return ivec2(int(words[i]&65535u),block+1<blocks?int(words[i+1]&65535u):count);
}
bool cutAt(vec3 o,vec3 d,float t,float bias,int start,int count) {
    vec3 step=sign(d)*bias;
    ivec2 range=ivec2(0,count);
    if(count>32) {
        int index=start+4*count,blocks=int(words[index+3]);
        // Apply contact bias in patch coordinates. Adding it to world Z
        // first can lose the bias on a shared block boundary.
        vec3 p=fma(d,vec3(t),o-cutVector(index))+step;
        ivec3 k=ivec3(floor(p*2.));
        if(any(lessThan(k,ivec3(0))) || any(greaterThanEqual(k,ivec3(16,20,16))))return false;
        uint key=uint(k.x+16*(k.z+16*k.y));
        int a=0,b=blocks;
        while(a+1<b) {
            int m=(a+b)>>1;
            if((words[index+4+m]>>16)<=key)a=m;else b=m;
        }
        if((words[index+4+a]>>16)!=key)return false;
        range=cutRange(index,a,blocks,count);
    }
    [[dont_unroll]] for(int j=range.x;j<range.y;++j) {
        int i=start+4*j;
        vec3 local=o-cutVector(i);
        vec3 offset=fma(d,vec3(t),local)+step;
        if(!cutContains(offset,vec3(0.),cutExtent(i)))continue;
        if(!cutRamp(i))return true;
        // Bias the diagonal by its own crossing direction. The component
        // offsets cancel when Y and Z have the same sign but unequal rates.
        float rate=d.y-d.z;
        if(fma(rate,t,local.y-local.z)+sign(rate)*bias>=0.)return true;
    }
    return false;
}
bool chiseled(vec3 p) {
    int h=header(),count=int(words[h+112]);
    if(count==0 || !cutContains(p,cutVector(h+114),cutVector(h+117)))return false;
    return cutAt(p,vec3(0.),0.,0.,h+int(words[h+113]),count);
}

// Carry a parametric position to the page. Adding a small displacement
// in world float precision can round it onto the next cut's boundary.
bool chiseledAlong(vec3 o,vec3 d,float t,float bias) {
    int h=header(),count=int(words[h+112]);
    if(count==0)return false;
    vec3 p=o+d*t;
    if(any(lessThan(p,cutVector(h+114)-.000125)) || any(greaterThan(p,cutVector(h+117)+.000125)))return false;
    int start=h+int(words[h+113]);
    return cutAt(o,d,t,bias,start,count);
}
// A chart hit on a cut's upper face enters that box when travelling
// down. For a parallel ray, ordinary half-open ownership still applies.
bool chiseledContact(vec3 o,vec3 d,float t,bool entering) {
    return chiseledAlong(o,d,t,(entering?1.:-1.)*clamp(t*3.e-7,1.e-6,.000125));
}

// Slabs parallel to a ray use the same half-open ownership as a point
// query. An edge or corner touched at a single instant removes no length.
bool cutSpan(vec3 o,vec3 inv,bvec3 parallel,vec3 lo,vec3 hi,float limit,
             out float enter,out float leave,out vec3 ends) {
    if(any(bvec3(parallel.x && (o.x<lo.x || o.x>=hi.x),
                 parallel.y && (o.y<lo.y || o.y>=hi.y),
                 parallel.z && (o.z<lo.z || o.z>=hi.z))))return false;
    vec3 a=(lo-o)*inv,b=(hi-o)*inv;
    vec3 begin=mix(min(a,b),vec3(-1.e25),parallel);
    ends=mix(max(a,b),vec3(1.e25),parallel);
    leave=min(ends.x,min(ends.y,ends.z));
    enter=max(max(begin.x,begin.y),max(begin.z,0.));
    return enter<min(leave,limit);
}
ivec3 shapeGrid(bool basin);
// The editable footprint has rectangular stations and a single floor.
// Work in station coordinates. A world-space nudge along the normal can
// jump out of a thin wedge on the sloping face.
bool retainedAtExit(vec3 o,vec3 d,float t) {
    if(chiseledContact(o,d,t,true))return false;
    ivec3 grid=shapeGrid(true);
    ivec2 k=chartIndex(o.xz+d.xz*t,grid);
    int row=9*grid.y,a=grid.x+9*k.x+row*k.y;
    int stride=mirrored(a)?-9:9,first=a+(stride<0?9:0);
    vec2 base=station(first),extent=station(first+row+stride)-base;
    vec2 uv=clamp(fma(d.xz,vec2(t),o.xz-base)/extent,0.,1.);
    float ground=levels(first).x*(1.-max(uv.x,uv.y))+levels(first+row+stride).x*min(uv.x,uv.y)
                 +levels(first+(uv.x<=uv.y?row:stride)).x*abs(uv.x-uv.y);
    return o.y+d.y*t<ground;
}
StrataHit chiselHit(vec3 o,vec3 d,float limit,StrataHit hit) {
    int h=header(),count=int(words[h+112]);
    if(count==0)return hit;
    if(hit.t>=0.)limit=min(limit,hit.t);
    bvec3 parallel=equal(d,vec3(0));
    vec3 inv=1./mix(d,vec3(1.),parallel);
    vec3 ends;
    float enter,t;
    if(!cutSpan(o,inv,parallel,cutVector(h+114),cutVector(h+117),limit,enter,t,ends))return hit;
    int start=h+int(words[h+113]),index=start+count*4;
    int blocks=count>32?int(words[index+3]):1;
    [[dont_unroll]] for(int b=0;b<blocks;++b) {
        ivec2 range=ivec2(0,count);
        if(count>32) {
            uint k=words[index+4+b]>>16;
            vec3 base=cutVector(index)+.5*vec3(k&15u,k>>8,(k>>4)&15u);
            if(!cutSpan(o,inv,parallel,base,base+.5,limit,enter,t,ends))continue;
            range=cutRange(index,b,blocks,count);
        }
        [[dont_unroll]] for(int j=range.x;j<range.y;++j) {
            int i=start+j*4;
            vec3 lo=cutVector(i),hi=lo+cutExtent(i);
            if(!cutSpan(o,inv,parallel,lo,hi,limit,enter,t,ends))continue;
            int axis=t==ends.x?0:t==ends.y?1:2;
            vec3 n=vec3(0.);
            n[axis]=-sign(d[axis]);
            if(cutRamp(i)) {
                vec3 v=o-lo;
                float rate=d.y-d.z,side=v.y-v.z;
                if(rate==0. && side<0.)continue;
                if(rate>0.)enter=max(enter,-side/rate);
                if(rate<0. && -side/rate<t) {
                    t=-side/rate;
                    n=normalize(vec3(0.,1.,-1.));
                }
                if(enter>=t)continue;
            }
            if(t>=limit || !retainedAtExit(o,d,t))continue;
            hit=StrataHit(t,h+128,5,vec2(0),n);
            limit=t;
        }
    }
    return hit;
}
