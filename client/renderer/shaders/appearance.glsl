// The shared word buffer contains one packed linear R8 field library
// immediately before the variable workshop packet. No per-instance images.
const uint fieldWords=61440u;
uint appearanceMode;
float sampleGray(uint base,ivec3 k,int n){
    k&=ivec3(n-1);
    uint i=uint(k.x+n*(k.y+n*k.z));
    return float(int((words[base+(i>>2)]>>(8u*(i&3u)))&255u)-128)/128.;
}
float fieldLayer(uint start,ivec3 k,int n,vec2 f){
    return mix(mix(sampleGray(start,k,n),sampleGray(start,k+ivec3(1,0,0),n),f.x),
               mix(sampleGray(start,k+ivec3(0,1,0),n),sampleGray(start,k+ivec3(1,1,0),n),f.x),f.y);
}
float modulation(uint config,uint slot,vec3 p,float footprint){
    uint style=config&15u,chosen=(config>>4)&15u,axis=config>>18;
    uint f=chosen!=0u?chosen-1u:slot==17u||slot==18u?0u:slot==6u?1u:
           slot==19u||slot==20u?2u:slot>=21u?4u:3u;
    bool vol=style==4u || (style>=5u && f==1u);
    int n=vol?32:128;
    float period=.128*float(1u<<((config>>16)&3u));
    float spacing=style==6u?.016:style==8u?.002:style==7u?period/float(n):.004;
    float fade=clamp(2.-footprint/max(period/float(n),spacing),0.,1.);
    if(fade<=0.)return 1.;
    if(axis==1u)p.xy=p.yx;
    if(axis==2u)p.xz=p.zx;
    if(!vol)p.y+=p.z*.75;
    vec3 coord=(style==7u?p:(floor(p/spacing)+.5)*spacing)*(float(n)/period)-(style==7u?.5:0.);
    if(!vol)coord.z=0.;
    ivec3 k=ivec3(floor(coord));
    uint base=words[words.length()-2]-fieldWords+12288u*f+(vol?4096u:0u);
    float a;
    if(style==7u){
        vec3 q=fract(coord);
        a=fieldLayer(base,k,n,q.xy);
        if(vol)a=mix(a,fieldLayer(base,k+ivec3(0,0,1),n,q.xy),q.z);
    }else a=sampleGray(base,k,n);
    if(style==5u)a=.8*a+.2*sin((p.x+p.y*3.+p.z)*8.);
    // Match Maker's gamma-two approximation for display RGB.
    return sqrt(1.+a*fade*float((config>>8)&255u)*.01);
}
