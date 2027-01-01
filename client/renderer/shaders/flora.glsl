// Garden packets are local to Studio. Slot 7 of each node packs the
// first section and a count (up to six). All lengths use specimen metres.
vec3 gardenVec(uint i){return uintBitsToFloat(uvec3(words[i],words[i+1],words[i+2]));}
vec2 gardenTurn(vec2 p,vec2 cs){return vec2(dot(p,cs),dot(p,vec2(-cs.y,cs.x)));}
bool gardenPart(uint b,vec3 o,vec3 d,inout float t,out vec3 normal,out vec3 local){
    vec3 u=gardenVec(b+8),w=gardenVec(b+4),v=cross(w,u);
    mat3 basis=mat3(u,v,w);
    vec3 size=uintBitsToFloat(uvec3(words[b+11],words[b+12],words[b+7]));
    vec3 at=((o-gardenVec(b))*basis)/size,ray=(d*basis)/size;
    float tip=uintBitsToFloat(words[b+13]);
    // Rods taper linearly. The pointed blade reaches its widest part at
    // 40 percent of its length and closes to a fine tip at the far socket.
    float lo=0.,hi=t;
    vec3 n=vec3(0.);
    if(tip>0.){
        float inv=1./safeDirection(ray).z;
        float start=-at.z*inv,end=(1.-at.z)*inv;
        lo=max(lo,min(start,end));hi=min(hi,max(start,end));
        if(hi<=lo)return false;
        n=vec3(0,0,-sign(ray.z));
    }
    for(int i=0;i<8;++i){
        vec2 side=vec2((i&1)==0?1.:-1.,(i&2)==0?1.:-1.);
        vec3 plane;
        float limit;
        if(tip>0.){
            plane=vec3(i<2?vec2(side.x,0.):i<4?vec2(0.,side.x):side*.70710678,1.-tip);
            limit=1.;
        }else{
            plane=vec3(side,i<4?-2.5:1.6666667);
            limit=i<4?0.:1.6666667;
        }
        float speed=dot(ray,plane),dist=limit-dot(plane,at);
        if(abs(speed)<1e-8){if(dist<0.)return false;continue;}
        float e=dist/speed;
        if(speed<0. && e>lo){lo=e;n=plane;}
        if(speed>0.)hi=min(e,hi);
        if(hi<=lo)return false;
    }
    if(lo<=0.)return false;
    t=lo;normal=normalize(basis*(n/size));
    local=((at+lo*ray)*size).zxy;
    return true;
}
vec3 gardenSurface(vec3 behind,vec3 d,inout float depth){
    uint flags=words[words.length()-8];
    if((flags&32u)==0u)return behind;
    uint base=words[words.length()-2]-fieldWords-720000u;
    float t=depth<0.?1e6:depth;
    vec3 n=vec3(0.),uv=vec3(0.);
    uint colour=0u;
    [[dont_unroll]] for(uint i=0;i<words[base];++i){
        uint entry=base+1u+8u*i;
        vec3 o=eye-siteOrigin-gardenVec(entry),ray=d;
        vec2 cs=uintBitsToFloat(uvec2(words[entry+4],words[entry+5]));
        float scale=uintBitsToFloat(words[entry+3]);
        o.xz=gardenTurn(o.xz,cs);ray.xz=gardenTurn(ray.xz,cs);
        o/=scale;
        vec3 inv=1./safeDirection(ray);
        uint head=base+words[entry+6],count=words[head];
        uint start=head+2u+count*8u;
        float bound=t/scale;
        [[dont_unroll]] for(uint j=0;j<count;){
            uint a=head+2u+8u*j;
            vec3 l=(gardenVec(a)-o)*inv,r=(gardenVec(a+4u)-o)*inv;
            if(max(0.,largest(min(l,r)))>=min(bound,smallest(max(l,r)))){j=words[a+3];continue;}
            ++j;
            uint span=words[a+7];
            [[dont_unroll]] for(uint k=0;k<(span&7u);++k){
                uint b=start+((span>>3)+k)*16u;
                vec3 normal,local;
                if(gardenPart(b,o,ray,bound,normal,local)){
                    n=normal;n.xz=gardenTurn(n.xz,cs*vec2(1,-1));
                    uv=local*scale;t=bound*scale;colour=words[b+3];
                }
            }
        }
    }
    if(colour==0u)return behind;
    depth=t;
    uint role=colour>>24,mode=flags&15u;
    vec3 albedo=vec3(uvec3(colour>>16,colour>>8,colour)&255u)/255.;
    float fp=t*.0008/max(.12,abs(dot(n,d)));
    if(mode==2u)albedo*=.92+.16*noise2(floor(uv.xy*128.));
    else if(mode!=1u){
        uint cfg=role<4u?((1u<<16)|(67u<<8)|16u):((41u<<8)|80u);
        albedo*=modulation(cfg|(mode==0u?3u:mode),0u,uv,fp);
    }
    float direct=max(0.,dot(n,sun));
    float light=.63+.14*n.y+.44*direct-.09*n.x;
    if(role>=5u)light+=.14*abs(dot(n,sun));
    return albedo*light*(words[words.length()-7]==0u?vec3(1.):vec3(.23,.29,.43));
}
