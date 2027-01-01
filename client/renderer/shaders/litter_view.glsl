// Each entry is a representative folded leaf or a single needle spray.
// u runs from the petiole to the tip. v is distance from the central rib
// in units of half length. Negative space between leaflets is transparent.
bool litterBlade(uint kind,float u,float v,float distanceM,out float vein) {
    if(u<0. || u>1. || v<0. || v>.56)return false;
    float reach=4.*u*(1.-u);
    float rib=.013+min(.042,distanceM*.0021);
    vein=1.-smoothstep(rib*.4,rib*1.6,v);
    if(v<rib*(1.-.55*u))return true;
    if(kind==4u) {
        // Pine needles share a root and diverge toward their tips.
        float k=v/(u+.028);
        return k<.45 && abs(fract(k*7.+.5)-.5)<min(.49,rib*6./(u+.13))
            && u<1.-.28*k;
    }
    float arch=sqrt(reach);
    if(kind==2u || kind==6u || kind==1u || kind==7u) {
        // Fir and redwood combs use thinner, closer teeth than the
        // paired leaflets of ash and acacia.
        bool comb=kind==2u || kind==6u;
        float width=(kind==2u?.28:kind==6u?.36:.48)*arch;
        float cycle=(u-v*(comb?.27:.38))*(comb?11.:5.);
        float margin=abs(fract(cycle)-.5);
        if(!comb)width*=1.-2.9*margin*margin;
        return v<width && cycle>=0. && margin<(comb?min(.47,.21+rib*4.):.445);
    }
    float width;
    if(kind==0u) {
        float cut=abs(fract(5.*u+.14)-.5);
        width=.55*arch*(1.-1.18*cut*cut)*(.69+.38*u);
    } else if(kind==3u)width=.155*reach; // willow
    else width=.41*(1.-abs(2.*u-1.))*(1.-.17*fract(12.*u));
    vein=max(vein,.56*(1.-smoothstep(.015,.064,abs(fract((u-.35*v)*7.)-.5))));
    return v<width;
}

vec3 litterSurface(vec3 ray,inout float depth,vec3 behind,float beforePlants) {
    int base=int(projection>>2)+256*3072+1919177;
    if(words[base]==0u)return behind;
    ivec2 tileId=ivec2(gl_GlobalInvocationID.xy)>>5;
    uint list=words[base+1+tileId.x+60*tileId.y];
    int first=base+int(list>>8),count=int(list&255u);
    if(count==0)return behind;
    float closest=beforePlants<0.?40.:min(beforePlants,40.);
    vec3 normal=vec3(0);
    float rib=0.,along=0.;
    uint chosen=0u;
    [[dont_unroll]] for(int i=0;i<count;++i) {
        int record=base+int(words[first+i]);
        vec3 centre=treeVector(record);
        float size=treeReal(record+5);
        float nearT=dot(centre,ray);
        vec3 miss=ray*nearT-centre;
        if(nearT-size*1.18>=closest || dot(miss,miss)>1.38*size*size)continue;
        uint style=words[record+6];
        bool rest=(style&8u)!=0u;
        if(depth>0. && nearT-size*1.18>depth+(rest?.82:0.))continue;
        vec3 axis=normalize(unpackSnorm4x8(words[record+3]).xyz);
        vec3 span=unpackSnorm4x8(words[record+4]).xyz;
        span=normalize(span-axis*dot(axis,span));
        vec3 ridge=cross(axis,span);
        // Two thin planes meet along a raised midrib. The back and
        // front are visible at different angles as the blade tumbles.
        for(int side=0;side<2;++side) {
            vec3 across=side==0?span:-span;
            vec3 n=ridge+.265*across;
            float slope=dot(n,ray);
            if(abs(slope)<.0001)continue;
            float t=dot(n,centre)/slope;
            if(t<=.1 || t>=closest || (depth>0. && t>depth+(rest?.82:0.)))continue;
            vec3 p=(ray*t-centre)/size;
            float u=.5+.5*dot(p,axis),v=dot(p,across),vein;
            if(!litterBlade(style&7u,u,v,t,vein))continue;
            normal=normalize(n)*(slope>0.?-1.:1.);
            chosen=style+65536u;
            closest=t;
            rib=vein;
            along=u;
        }
    }
    if(chosen==0u)return behind;
    uint kind=chosen&7u;
    bool settled=(chosen&8u)!=0u;
    float tint=float((chosen>>8)&255u)/255.;
    bool conifer=kind==2u || kind==4u || kind==6u;
    vec3 green=conifer?vec3(.078,.278,.135):kind==3u?vec3(.36,.55,.1):vec3(.28,.44,.067);
    vec3 gold=conifer?vec3(.67,.441,.124):vec3(1.,.73,.074);
    vec3 colour=mix(green,gold,smoothstep(conifer?.38:.08,.78,tint));
    colour=mix(colour,vec3(.77,.162,.039),smoothstep(.73,1.,tint));
    colour*=.79+.4*along;
    colour=mix(colour,vec3(.76,.49,.15),rib*.66);
    float shade=settled?.61+.36*smoothstep(.09,.58,dot(behind,vec3(.25,.65,.10))):1.;
    float key=.78*max(0.,dot(sun,normal))+.48*max(0.,-dot(sun,normal));
    colour=displayRange(colour*shade*(vec3(.54,.64,.72)+key*vec3(1.31,1.13,.82)));
    float coverage=smoothstep(.18,.41,closest)*(1.-smoothstep(31.,40.,closest));
    if(coverage<=0.)return behind;
    // A thin grass projection can partly veil a resting blade. Solid
    // terrain and branches always occlude it at their original depth.
    if(depth>0. && closest>depth)coverage*=.76*(1.-smoothstep(.12,.82,closest-depth));
    else depth=closest;
    return mix(behind,colour,coverage);
}
