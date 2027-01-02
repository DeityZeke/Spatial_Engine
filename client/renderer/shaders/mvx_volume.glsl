// Shared native MVX traversal. Each inspection image retains its own
// descriptor, palette, template planes and sparse chunk directory.
#ifdef SHARED_SURVEY
#define data words
uint mvxOffset;
uint cutDirectory;
#include "appearance.glsl"
const float method=1.;
#else
const uint mvxOffset=0u;
#endif
float largest(vec3 a){return max(a.x,max(a.y,a.z));}
float smallest(vec3 a){return min(a.x,min(a.y,a.z));}
vec3 rgb(uint c){return vec3((c>>16)&255u,(c>>8)&255u,c&255u)/255.;}
ivec3 triple(uint k){return ivec3(data[mvxOffset+k],data[mvxOffset+k+1],data[mvxOffset+k+2]);}
uint descriptor(vec4 pose){
#ifdef YARD
    return 0u;
#else
    return uint(pose.w)*8;
#endif
}
uint address(vec4 pose){
#ifdef YARD
    return floatBitsToUint(pose.w)-256u;
#else
    return data[mvxOffset+descriptor(pose)+7];
#endif
}
uint lookup(ivec3 i,ivec3 dims,uint palette){
#ifdef SHARED_SURVEY
    if(cutDirectory!=0u) {
        ivec3 key=(i+triple(0u))&~7;
        for(uint j=0u;j<words[cutDirectory];++j) {
            uint at=cutDirectory+1u+j*3u;
            if(all(equal(key,ivec3(words[at],words[at+1],words[at+2]))))return 0u;
        }
    }
#endif
    ivec3 k=i>>4;
    uint base=data[mvxOffset+palette+256+uint(k.x+dims.x*(k.y+dims.y*k.z))];
    ivec3 j=i&15;
    uint index=uint(j.x+16*j.y+256*j.z);
#ifdef YARD
    if(base==0u)return 0u;
    if((base>>30)==1u)return data[mvxOffset+(base&0x3fffffffu)+index];
    if((base>>31)!=0u){
        base&=0x7fffffffu;
        if((data[mvxOffset+base+1u+index/32u]&(1u<<(index%32u)))!=0u)return 0u;
        base=data[mvxOffset+base];
    }
    if((base>>29)==1u)return base&15u;
    if((base>>28)==1u){
        base&=0x0fffffffu;
        uint group=index>>5, mask=data[mvxOffset+base+512u+group], bit=1u<<(index%32u);
        if((mask&bit)==0u)return (data[mvxOffset+base+index/8u]>>(4u*(index%8u)))&15u;
        uint before=(data[mvxOffset+base+640u+group/2u]>>(16u*(group%2u)))&65535u;
        return data[mvxOffset+base+704u+before+uint(bitCount(mask&(bit-1u)))];
    }
    if(data[mvxOffset+8]!=0u)return data[mvxOffset+base+index];
    uint v=(data[mvxOffset+base+index/2u]>>(16u*(index%2u)))&65535u;
    return (v&31u)|(((v>>5u)&15u)<<12u)|((v>>9u)<<20u);
#else
    return base==0 ? 0 : data[mvxOffset+base+index];
#endif
}
// Clip the ray segment inside this cell against the template half spaces.
// An occupied neighbour may leave any portion of a boundary exposed.
bool clipCell(uint v,vec3 atEntry,vec3 d,inout float t,float end,inout vec3 n){
    uint shape=(v>>12)&255u;
    uint block;
    if((v&0x80000000u)!=0u){
        block=data[mvxOffset+8]+5u*((v&0x7fffffffu)>>12);
        if(data[mvxOffset+block]==0u)block=data[mvxOffset+block+1u];
    }else if((v&0x40000000u)!=0u)block=(v&0x3fffffffu)>>5;
    else block=data[mvxOffset+24+shape*24+(v>>20)];
    uint planes=data[mvxOffset+block++];
    float entry=0., exitT=end-t;
    for(uint j=0;j<planes;j++,block+=4){
        vec3 axis=uintBitsToFloat(uvec3(data[mvxOffset+block],data[mvxOffset+block+1],data[mvxOffset+block+2]));
        float gap=uintBitsToFloat(data[mvxOffset+block+3])-dot(axis,atEntry);
        float rate=dot(axis,d);
        if(abs(rate)<1e-7){
            if(gap<0.)return false;
        }else if(rate>0.)exitT=min(exitT,gap/rate);
        else if(gap/rate>entry){entry=gap/rate;n=axis;}
        if(exitT<=entry)return false;
    }
    t+=entry;
    return true;
}
struct Hit {float t;vec3 normal;vec3 albedo;float ao;
#ifdef SHARED_SURVEY
    vec3 geometric;
#endif
};
#ifdef SHARED_SURVEY
vec3 finishedNormal(uint f,vec3 p,vec3 n) {
    int axis=int(f>>22)&3;
    if(abs(n[axis])>.0001)return n;
    int face=6;
    for(int i=0;i<3;i++)if(abs(n[i])>.99999)face=2*i+int(n[i]>0.);
    if(face!=(int(f>>24)&7))return n;
    p[axis]=0.;
    p[(axis+1)%3]-=.5*float(int(f&2047u)-1024);
    p[(axis+2)%3]-=.5*float(int((f>>11)&2047u)-1024);
    if(dot(p,p)<1e-12)return n;
    vec3 adjusted=normalize(p)*(((f>>27)&1u)!=0u?-1.:1.);
    return dot(adjusted,n)>.86?adjusted:n;
}
#endif
vec3 face(vec3 times,float t){
    return times.x==t?vec3(1,0,0):times.y==t?vec3(0,1,0):vec3(0,0,1);
}
float occlusion(ivec3 i,ivec3 dims,uint palette){
    if(any(lessThan(i,ivec3(0)))||any(greaterThanEqual(i,dims*16)))return 0.;
    uint v=lookup(i,dims,palette);
#ifdef SHARED_SURVEY
    v&=0x1ffffffu;
#endif
    return v==0?0.:(v&0xc00ff000u)==0?1.:.5;
}
void surface(inout Hit hit,vec3 n,vec3 p,ivec3 cell,ivec3 dims,uint palette,uint color,bool shaped){
    hit.normal=n;
    hit.albedo=rgb(color);
    hit.ao=1.;
    vec3 local=p-vec3(cell);
    if(!shaped){
        ivec3 adj=cell+ivec3(n);
        for(int i=0;i<3;i++){
            if(n[i]!=0.)continue;
            ivec3 axis=ivec3(0);
            axis[i]=local[i]<.5?-1:1;
            hit.ao-=.26*occlusion(adj+axis,dims,palette)*abs(2.*local[i]-1.);
        }
    }
    if(mode==1.){
        vec3 q=abs(fract(p/16.+.5)-.5)*16.;
        q+=step(vec3(.9999),abs(n))*16.;
        if(smallest(q)<.12)hit.albedo=vec3(.1,.95,.86);
        else if(shaped)hit.albedo=vec3(1.,.47,.12);
        else hit.albedo=mix(hit.albedo,vec3(.34),.48);
    }
}
bool scaledVolume(vec3 origin,vec3 d,vec4 pose,bool shadow,inout Hit hit,float factor){
    uint id=descriptor(pose), palette=address(pose);
    ivec3 dims=triple(id+4);
    float scale=float(data[mvxOffset+id+3]);
    vec3 o=(origin-pose.xyz)*scale-vec3(triple(id));
    vec3 inv=1./d;
    vec3 edge=vec3(dims*16);
    vec3 a=-o*inv,b=(edge-o)*inv;
    vec3 nearT=min(a,b);
    float t=max(0.,largest(nearT)), limit=min(hit.t*scale,smallest(max(a,b)));
    if(limit<=t)return false;
    vec3 normal=-sign(d)*face(nearT,largest(nearT));
    ivec3 cell=clamp(ivec3(floor(o+d*t)),ivec3(0),dims*16-1);
    ivec3 stepDir=ivec3(sign(d)), positive=max(stepDir,ivec3(0));
    // Each step advances at least one cell. Recompute from integer planes
    // to avoid accumulated drift at coincident edges and chunk seams.
    int budget=16*(dims.x+dims.y+dims.z)+3;
    for(int iter=0;iter<budget && t<limit;iter++){
        if(method==1. || method==5.){
            ivec3 k=cell>>4;
            if(data[mvxOffset+palette+256+uint(k.x+dims.x*(k.y+dims.y*k.z))]==0u){
                vec3 times=(vec3((k+positive)*16)-o)*inv;
                t=smallest(times);
                vec3 axis=face(times,t);
                normal=-axis*sign(d);
                // Stay on the same side of tied planes as the cell walker.
                ivec3 corner=(k+positive)*16;
                ivec3 p=clamp(ivec3(floor(o+t*d)),k*16,k*16+15);
                cell=mix(p,corner+positive-1,greaterThan(axis,vec3(.5)));
                if(any(lessThan(cell,ivec3(0)))||any(greaterThanEqual(cell,dims*16)))break;
                continue;
            }
        }
        vec3 times=(vec3(cell+positive)-o)*inv;
        float next=smallest(times);
        uint value=lookup(cell,dims,palette);
#ifdef SHARED_SURVEY
        uint finishId=value>>25;
        value&=0x1ffffffu;
#endif
        if(value!=0 && next>t){
            vec3 n=normal;
            float entry=t;
            bool shaped=(value&0xc00ff000u)!=0u;
            if(!shaped||clipCell(value,o+t*d-vec3(cell)-.5,d,entry,min(next,limit),n)){
                if(shadow)return true;
                vec3 p=o+entry*d;
                hit.t=entry/scale;
                uint material=value&((value>>30)==1u?31u:4095u);
                uint colour=data[mvxOffset+data[mvxOffset+id+7]+material];
#ifdef SHARED_SURVEY
                uint detail=appearanceMode;
                if((detail&15u)>=3u){
                    uint paint=data[mvxOffset-25u+material];
                    uint forced=data[data.length()-8]&15u;
                    if(paint!=0u)detail=forced==0u?paint:(paint&~15u)|forced;
                }
                if((detail&15u)==2u){
                    ivec3 k=cell+triple(id);
                    int a=abs(((k.x+5*k.y+3*k.z)&31)-16);
                    int b=abs(((3*k.x-2*k.y+7*k.z)&63)-32);
                    int gain=240+a+b/2;
                    if(cutDirectory!=0u){
                        // Workshop material family from the validated binding.
                        // Timber grain follows the authored X axis. Glaze and
                        // metal show much less contrast than leaves or wood.
                        uint kind=colour>>24;
                        int wash=abs(((k.x+2*k.y-k.z)&127)-64)-32;
                        int grain=abs(((k.x+9*k.y+4*k.z+wash/4)&31)-16)-8;
                        if(kind==0u)gain=256+grain+wash/5+(b-16)/6;
                        else if(kind==4u)gain=256+wash/4+(a-8)/2;
                        else gain=256+wash/12+(b-16)/8;
                    }
                    uvec3 c=uvec3(colour>>16,colour>>8,colour)&255u;
                    c=min(uvec3(255),(c*uint(gain)+128u)/256u);
                    colour=c.x*65536u+c.y*256u+c.z;
                }
                colour&=0xffffffu;
#endif
                surface(hit,n,p,cell,dims,palette,colour,shaped);
#ifdef SHARED_SURVEY
                hit.geometric=n;
                if((detail&15u)>=3u)
                    hit.albedo*=modulation(detail,material,(p+vec3(triple(id)))*(factor/scale),
                                        hit.t*.0008/max(.12,abs(dot(n,d)*factor)));
                if(finishId!=0u)
                    hit.normal=finishedNormal(data[mvxOffset+palette+32u+finishId],p+vec3(triple(id)),n);
#endif
                return true;
            }
        }
        vec3 axis=face(times,next);
        cell+=ivec3(axis)*stepDir;
        if(any(lessThan(cell,ivec3(0)))||any(greaterThanEqual(cell,dims*16)))break;
        normal=-axis*sign(d);
        t=next;
    }
    return false;
}
bool volume(vec3 origin,vec3 d,vec4 pose,bool shadow,inout Hit hit){
    return scaledVolume(origin,d,pose,shadow,hit,1.);
}
vec3 safeDirection(vec3 d){
    return mix(d,vec3(1e-7),lessThan(abs(d),vec3(1e-7)));
}
#ifdef SHARED_SURVEY
#undef data
#endif
