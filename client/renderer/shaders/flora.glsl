// Garden packets are local to Studio. Slot 7 of each node packs the
// first section and a count (up to six). All lengths use specimen metres.
vec3 gardenVec(uint i){return uintBitsToFloat(uvec3(words[i],words[i+1],words[i+2]));}
vec2 gardenTurn(vec2 p,vec2 cs){return vec2(dot(p,cs),dot(p,vec2(-cs.y,cs.x)));}
int orchardStart(){return int(words[words.length()-2]-fieldWords-720000u-4500000u);}
// Fold a centred, sampled Maker section along its vein. Two sloping halves
// retain the original notches even on a petal much smaller than a world cell.
bool gardenSheet(uint role,int profile,vec3 at,vec3 ray,inout float t,out vec3 normal){
    int offset=orchardStart()+1+33*profile;
    float slope=role==7u?.66:.43;
    bool found=false;
    for(int i=0;i<2;i++){
        float signX=i==0?1.:-1.;
        vec3 plane=vec3(-signX*slope,1.,0.);
        float speed=dot(plane,ray);
        if(abs(speed)<1.e-7)continue;
        float a=-dot(plane,at)/speed;
        if(a<=0. || a>=t)continue;
        vec3 p=at+ray*a;
        if(p.x*signX<0. || p.z<0. || p.z>=1.)continue;
        float u=p.z*32.;
        int k=min(31,int(u));
        float w=mix(uintBitsToFloat(words[offset+k]),uintBitsToFloat(words[offset+k+1]),u-float(k));
        if(abs(p.x)>w)continue;
        normal=plane*(-sign(speed));t=a;found=true;
    }
    return found;
}
// The Maker X axis runs along the stem. Preserve authored thickness,
// rotation, finishes and paint using the ordinary MVX ray in its own frame.
bool gardenNative(uint table,uint b,vec3 at,vec3 ray,mat3 basis,vec3 size,
                  inout float t,out vec3 normal,out vec3 albedo){
    uint profile=uint(-uintBitsToFloat(words[b+13]))-1u;
    uint image=words[words.length()-2]-fieldWords-720000u+words[table+profile];
    float x=float(words[image]),z=.5*float(words[image+1]),y=float(words[image+2]);
    vec3 origin=at.zyx;
    origin=origin*vec3(x,1.,z)+vec3(.0,.5,z);
    vec3 direction=safeDirection(ray.zyx*vec3(x,1.,z));
    vec3 a=-origin/direction,c=(vec3(x,y,2.*z)-origin)/direction;
    if(max(0.,largest(min(a,c)))>=min(t,smallest(max(a,c))))return false;
    mvxOffset=image+29u;cutDirectory=0u;
    appearanceMode=words[image+3];
    uint forced=words[words.length()-8]&15u;
    if(forced!=0u)appearanceMode=(appearanceMode<3u?0x11800u:appearanceMode&~15u)|forced;
    Hit hit;hit.t=t;
    float pitch=1./float(words[mvxOffset+3]);
    if(!volume(origin*pitch,direction*pitch,vec4(0),false,hit))return false;
    t=hit.t;
    normal=normalize(basis*(hit.normal.zyx*vec3(z,1.,x)/size));
    uint tint=words[b+3]&0xffffffu;
    albedo=hit.albedo;
    if(tint!=0xffffffu)albedo*=rgb(tint)/rgb(profile==3u?0xf0dfbcu:0x77a540u);
    return true;
}
bool gardenPart(uint table,uint b,vec3 o,vec3 d,inout float t,out vec3 normal,out vec3 local,out vec3 paint){
    vec3 u=gardenVec(b+8),w=gardenVec(b+4),v=cross(w,u);
    mat3 basis=mat3(u,v,w);
    vec3 size=uintBitsToFloat(uvec3(words[b+11],words[b+12],words[b+7]));
    vec3 at=((o-gardenVec(b))*basis)/size,ray=(d*basis)/size;
    float tip=uintBitsToFloat(words[b+13]);
    uint role=words[b+3]>>24;
    local=vec3(0);paint=vec3(-1.);
    if(tip<0. && (words[words.length()-8]&128u)!=0u){
        vec3 plane;
        int profile=int(-tip)-1;
        if(!gardenSheet(role,profile,at,ray,t,plane))return false;
        normal=normalize(basis*(plane/size));
        paint=rgb(profile==3?0xf0dfbcu:0x77a540u);
        return true;
    }
    if(tip<0.)return gardenNative(table,b,at,ray,basis,size,t,normal,paint);
    if((words[words.length()-8]&64u)!=0u && (role==5u || role==7u || role==9u)){
        vec3 plane;
        if(!gardenSheet(role,role==7u?3:role==9u?4:1,at,ray,t,plane))return false;
        normal=normalize(basis*(plane/size));local=((at+t*ray)*size).zxy;
        return true;
    }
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
vec3 facetNormal(uint v);
// Non-repeating 32^3 local twig. Rebase at box entry to keep the distances
// short. A clipped, double-sided plane represents the nearest blade sample.
bool gardenSpray(uint b,vec3 point,vec3 dir,float enter,float leave,
                 inout float bound,out vec3 normal,out vec3 paint){
    vec3 low=gardenVec(b+2u),res=32./(gardenVec(b+6u)-low);
    vec3 q=(point+dir*enter-low)*res,d=dir*res;
    vec3 inv=1./safeDirection(d);
    ivec3 k=clamp(ivec3(floor(q)),ivec3(0),ivec3(31));
    vec3 next=(vec3(k)+step(vec3(0),d)-q)*inv;
    ivec3 inc=ivec3(sign(inv));
    float a=0.;
    [[dont_unroll]] for(int i=0;i<97;++i){
        float z=min(smallest(next),leave-enter);
        uint idx=uint(k.x+32*(k.z+32*k.y));
        uint f=(words[b+18u+(idx>>1)]>>(16u*(idx&1u)))&65535u;
        if(f!=0u){
            vec3 n=facetNormal(f);
            uint cut=(f>>8)&31u;
            float speed=dot(n,d);
            float offset=(float(cut)-16.)/17.-dot(n,q-vec3(k)-.5);
            float hit=clamp(offset/(abs(speed)<1.e-7?1.e-7:speed),a,max(z,a));
            uvec3 halfCell=uvec3(greaterThanEqual(q+d*hit-vec3(k),vec3(.5)));
            uint child=halfCell.x+2u*halfCell.y+4u*halfCell.z;
            uint mask=words[b+16402u+(idx>>2)]>>(8u*(idx&3u));
            if(z>a && (cut==31u || (abs(offset-speed*hit)<.065 && (mask&(1u<<child))!=0u))){
                bound=enter+(cut==31u?a:hit);
                normal=normalize(n*res)*(speed<0.?1.:-1.);
                paint=rgb(words[b+10u+(f>>13)]);
                return true;
            }
        }
        if(z>=leave-enter)break;
        bvec3 move=lessThanEqual(next,vec3(z));
        k+=mix(ivec3(0),inc,move);
        if(any(greaterThanEqual(uvec3(k),uvec3(32))))break;
        next+=mix(vec3(0),abs(inv),move);
        a=z;
    }
    return false;
}
vec3 gardenSurface(vec3 behind,vec3 d,inout float depth){
    uint flags=words[words.length()-8];
    if((flags&32u)==0u)return behind;
    uint base=words[words.length()-2]-fieldWords-720000u;
    float t=depth<0.?1e6:depth;
    vec3 n=vec3(0.),uv=vec3(0.);
    uint colour=0u;
    float radius=0.;
    uint table=base+1u+8u*words[base];
    vec3 pigment=vec3(-1.);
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
        // One bounded level of shared twig instances. The continuation
        // resumes the very next primitive in the parent's leaf node.
        uint mainHead=head,j=0u,cursor=0u,last=0u,resume=0u,after=0u,nextNode=0u;
        mat3 frame=mat3(1.);
        vec3 point=o,dir=ray;
        float factor=1.;
        [[dont_unroll]] while(true){
            if(cursor<last){
                uint b=cursor;cursor+=16u;
                float tag=uintBitsToFloat(words[b+13]);
                if(tag<=-10.){
                    // Reject an entire shoot with its root box before saving
                    // a continuation or traversing its component hierarchy.
                    uint shoot=base+words[table+5u+uint(-tag-10.)];
                    vec3 u=gardenVec(b+8),w=gardenVec(b+4);
                    mat3 axes=mat3(u,cross(w,u),w);
                    float extent=uintBitsToFloat(words[b+7]);
                    vec3 localPoint=((o-gardenVec(b))*axes)/extent;
                    vec3 localRay=(ray*axes)/extent;
                    vec3 rcp=1./safeDirection(localRay);
                    vec3 lo=(gardenVec(shoot+2)-localPoint)*rcp;
                    vec3 hi=(gardenVec(shoot+6)-localPoint)*rcp;
                    if(max(0.,largest(min(lo,hi)))>=min(bound,smallest(max(lo,hi))))continue;
                    if(words[shoot]==0xffffffffu){
                        vec3 hitNormal,hitPaint;
                        if(gardenSpray(shoot,localPoint,localRay,max(0.,largest(min(lo,hi))),
                                       min(bound,smallest(max(lo,hi))),bound,hitNormal,hitPaint)){
                            n=axes*hitNormal;
                            n.xz=gardenTurn(n.xz,cs*vec2(1,-1));
                            colour=5u<<24; pigment=hitPaint;t=bound*scale;
                        }
                        continue;
                    }
                    head=shoot;
                    count=words[head];
                    start=head+2u+count*8u;
                    resume=cursor;after=last;nextNode=j;
                    j=0u;cursor=last=0u;
                    frame=axes;factor=extent;point=localPoint;dir=localRay;inv=rcp;
                    continue;
                }
                vec3 normal,local,paint;
                if(gardenPart(table,b,point,dir,bound,normal,local,paint)){
                    n=frame*normal;n.xz=gardenTurn(n.xz,cs*vec2(1,-1));
                    uv=local*(scale*factor);t=bound*scale;colour=words[b+3];pigment=paint;
                    radius=uintBitsToFloat(words[b+11])*scale*factor;
                }
                continue;
            }
            if(j==count){
                if(head==mainHead)break;
                head=mainHead;count=words[head];start=head+2u+count*8u;
                cursor=resume;last=after;j=nextNode;
                frame=mat3(1.);factor=1.;point=o;dir=ray;inv=1./safeDirection(ray);
                continue;
            }
            uint a=head+2u+8u*j;
            vec3 l=(gardenVec(a)-point)*inv,r=(gardenVec(a+4u)-point)*inv;
            if(max(0.,largest(min(l,r)))>=min(bound,smallest(max(l,r)))){j=words[a+3];continue;}
            ++j;
            uint span=words[a+7];
            cursor=start+16u*(span>>3);
            last=cursor+16u*(span&7u);
        }
    }
    if(colour==0u)return behind;
    depth=t;
    uint role=colour>>24,mode=flags&15u;
    vec3 albedo=vec3(uvec3(colour>>16,colour>>8,colour)&255u)/255.;
    float fp=t*.0008/max(.12,abs(dot(n,d)));
    if(pigment.x>=0.)albedo=pigment;
    else if(mode==2u)albedo*=.92+.16*noise2(floor(uv.xy*128.));
    else if(mode!=1u){
        uint cfg=role<4u?((1u<<16)|(67u<<8)|16u):((41u<<8)|80u);
        if((flags&256u)!=0u && role<4u){
            float strength=smoothstep(.003,.038,radius)*(1.-smoothstep(.002,.015,fp));
            float arc=atan(uv.z,uv.y)*radius;
            float run=uv.x*14.;
            float warp=noise2(vec2(run,arc*28.))-.5;
            float grain=noise2(vec2(run*.68,arc*108.+1.6*warp));
            float groove=smoothstep(.47,.82,grain);
            albedo*=1.+strength*(.14-.57*groove+.19*warp);
            vec3 tangent=cross(n,vec3(.26,.91,.33));
            n=normalize(n+tangent*((grain-.5)*strength*.54));
        }
        albedo*=modulation(cfg|(mode==0u?3u:mode),0u,uv,fp);
    }
    float direct=max(0.,dot(n,sun));
    if((flags&64u)!=0u){
        float light=role>=5u?.22+.78*direct+.27*max(-dot(n,sun),0.):direct;
        vec3 fill=vec3(.5,.624,.79)*(.87+.31*n.y)*.77+vec3(.116,.095,.067);
        return displayRange(albedo*(fill+vec3(1.31,1.16,.87)*light))*
               (words[words.length()-7]==0u?vec3(1.):vec3(.23,.29,.43));
    }
    float light=.63+.14*n.y+.44*direct-.09*n.x;
    if(role>=5u)light+=.14*abs(dot(n,sun));
    return albedo*light*(words[words.length()-7]==0u?vec3(1.):vec3(.23,.29,.43));
}
