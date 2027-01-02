// The eye and every bound have already been rebased to the worktop in
// double precision. At world x=4096 float spacing would be almost 0.5 mm.
float scaleRule(float x,float pitch,float thickness,float footprint) {
    float dist=abs(fract(x/pitch+.5)-.5)*pitch;
    float lineWidth=min(thickness,max(.000018,footprint*2.));
    return (1.-smoothstep(lineWidth,lineWidth+footprint,dist))*
           (1.-smoothstep(.18,.49,footprint/pitch));
}
#include "mvx_volume.glsl"
vec3 quarterTurn(vec3 p,uint yaw){
    if(yaw==1u)return vec3(p.z,p.y,-p.x);
    if(yaw==2u)return vec3(-p.x,p.y,-p.z);
    if(yaw==3u)return vec3(-p.z,p.y,p.x);
    return p;
}
bool authoredRay(vec3 o,vec3 d,bool shadow,inout Hit h) {
    bool bay=mode==4.;
    uint start=words[words.length()-(bay?1:2)],count=words[start];
    bool found=false;
    [[dont_unroll]] for(uint i=0;i<count;i++){
        uint k=start+1u+i*(bay?6u:31u);
        cutDirectory=bay?0u:k+6u;
        mvxOffset=words[k];
        vec3 offset=uintBitsToFloat(uvec3(words[k+1u],words[k+2u],words[k+3u]));
        uint packedYaw=words[k+4u],yaw=packedYaw&3u,inverseYaw=(4u-yaw)&3u;
        float factor=packedYaw>3u?uintBitsToFloat(packedYaw&~3u):1.;
        appearanceMode=words[k+5u];
        uint forced=words[words.length()-8]&15u;
        if(forced!=0u)appearanceMode=(appearanceMode<3u?0x11800u:appearanceMode&~15u)|forced;
        if(scaledVolume(quarterTurn(o-offset,inverseYaw)/factor,safeDirection(quarterTurn(d,inverseYaw))/factor,vec4(0),shadow,h,factor)){
            if(shadow)return true;
            h.normal=quarterTurn(h.normal,yaw);
            h.geometric=quarterTurn(h.geometric,yaw);
            found=true;
        }
    }
    return found;
}
vec3 objectSurface(vec3 behind,vec3 d,inout float depth) {
    // Studio dusk is a display study in the existing daytime environment.
    vec3 ambient=words[words.length()-7]==0u?vec3(1.):vec3(.23,.29,.43);
    behind*=ambient;
    vec3 o=eye-siteOrigin;
    vec3 inv=1./safeDirection(d);
    vec3 a=(vec3(2.89,-.01,-4.71)-o)*inv,b=(vec3(4.46,2.76,-.84)-o)*inv;
    float limit=depth<0.?1e6:depth;
    if((words[words.length()-8]&512u)==0u && max(0.,largest(min(a,b)))>=min(limit,smallest(max(a,b))))return behind;
    Hit h;
    h.t=limit;
    bool found=authoredRay(o,d,false,h);
    int meta=words.length()-6;
    vec3 wick=uintBitsToFloat(uvec3(words[meta],words[meta+1],words[meta+2]));
    float phase=uintBitsToFloat(words[meta+3]);
    float strength=0.;
    if(wick.y>0.){
        float along=dot(wick+vec3(0,.019,0)-o,d);
        strength=1.+.054*sin(phase*17.)+.031*sin(phase*33.);
        if(along>0. && along<h.t){
            vec3 q=o+along*d-wick;
            if(dot(q,q)<.004){
                vec3 side=normalize(vec3(d.z,0.,-d.x)+vec3(.0000001,0.,0.));
                float y=q.y/max(.16,length(d.xz))+.019*(1.-1./max(.16,length(d.xz)));
                float rise=(y+.006)/(.051*strength);
                float bend=(.004*sin(phase*5.)+.003*sin(phase*11.))*rise;
                float across=dot(q,side)-bend;
                float wave=fireWave(vec2(across*78.,rise),phase*.43);
                float radius=.012*sqrt(max(0.,1.-pow(abs(rise*2.-1.),2.)))*(1.2-.85*rise);
                float alpha=1.-smoothstep(radius*.72,radius+.0015,abs(across)+.003*(wave-.5));
                if(rise>0. && rise<1. && alpha>.01){
                    depth=along;
                    return mix(behind,mix(vec3(1.24,.44,.067),vec3(1.5,1.23,.67),
                        clamp(alpha*1.55-rise,0.,1.)),alpha);
                }
            }
        }
    }
    if(!found){
        // Let the pad and nearby ground receive the study's cast shadows.
        if((words[words.length()-8]&512u)!=0u && depth>=0. && depth<24.){
            Hit shade;
            shade.t=12.;
            if(authoredRay(o+d*depth,sun,true,shade))behind*=.72;
        }
        return behind;
    }
    depth=h.t;
    vec3 n=h.normal,p=o+d*h.t+h.geometric*.00004;
    float diffuse=max(0.,dot(n,sun));
    Hit shadow;shadow.t=16.;
    vec3 ignore;
    if(diffuse>0. && (workshopRay(p,sun,shadow.t,ignore,true)<(reserved>>2) ||
       authoredRay(p,sun,true,shadow)))diffuse=0.;
    vec3 colour=h.albedo*(.71+.17*n.y+.44*diffuse-.13*n.x)*ambient*h.ao;
    if(wick.y>0.) {
        vec3 lamp=wick+vec3(0,.024,0)-p;
        float r2=dot(lamp,lamp);
        float edge=max(0.,1.-r2/.49);
        float bounce=.15+.85*max(dot(n,lamp*inversesqrt(max(r2,.00001))),0.);
        colour+=vec3(1.,.47,.167)*(.07+h.albedo)*bounce*strength*edge*edge*.115/(.047+r2);
    }
    return colour;
}
vec3 comparisonScene(vec3 d,inout float hit) {
    vec3 n;
    uint index=workshopRay(eye,d,hit,n,false);
    Hit sampleHit;
    sampleHit.t=hit;
    if(authoredRay(eye,d,false,sampleHit)){
        hit=sampleHit.t;
        vec3 lamp=normalize(vec3(-.49,.87,-.43));
        vec3 normal=sampleHit.normal;
        float diffuse=max(0.,dot(normal,lamp));
        Hit shadow; shadow.t=16.;
        if(diffuse>0. && authoredRay(eye+d*hit+sampleHit.geometric*.00004,lamp,true,shadow))diffuse=0.;
        return sampleHit.albedo*(.69+.18*normal.y+.42*diffuse-.15*normal.x)*sampleHit.ao;
    }
    if(index==(reserved>>2)) {
        vec3 space=mix(vec3(.027,.052,.103),vec3(.155,.262,.335),exp(-4.*abs(d.y+.02)));
        vec3 star=d*215.;
        float radius=length(fract(star)-.5);
        return space+vec3(.66,.83,1.)*smoothstep(.92,1.,hash(floor(star)))*(1.-smoothstep(.04,.23,radius));
    }
    SiteNode part=parts[index];
    uint tag=part.colour>>24;
    vec3 base=vec3((part.colour>>16)&255u,(part.colour>>8)&255u,part.colour&255u)/255.;
    vec3 p=eye+d*hit;
    float footprint=hit*.0008/max(.12,abs(dot(n,d)));
    vec3 size=part.hi-part.lo;
    vec3 edge=min(part.hi-p,p-part.lo)+abs(n)*32.;
    float rim=min(edge.x,min(edge.y,edge.z));
    if(tag==3u)return base*(.83+n.y*.17);
    if(tag==18u) {
        float bevel=1.-smoothstep(0.,.013*size.y,rim);
        base=mix(base,vec3(1.),.48*bevel);
        base*=.92+.08*(p.y/size.y);
    } else if(tag==4u) {
        vec2 uv=n.y!=0.?p.xz:p.xy;
        base*=.86+.21*noise2(uv*vec2(4.,68.));
    } else if(n.y>0. && tag==1u) {
        vec2 q=abs(fract(p.xz+.5)-.5);
        base*=.89+.15*hash(vec3(floor(p.xz),0.));
        base+=vec3(.11,.14,.14)*(1.-smoothstep(.001,.004+footprint,min(q.x,q.y)));
        float seam=abs(max(abs(p.x),abs(p.z))-7.57);
        base+=vec3(.25,.19,.1)*(1.-smoothstep(.01,.015+footprint,seam));
    } else if(n.y>0. && tag==2u) {
        // Metric ticks at the common front edge. Suppress unresolved lines.
        float x=p.x+2.;
        float across=max(scaleRule(x,.1,.00065,footprint),scaleRule(p.z,.1,.00065,footprint));
        base+=.065*across;
        float ink=0.;
        if(p.z<0.) {
            if(p.z>-.0018)ink=scaleRule(x,.001,.000024,footprint);
            if(p.z>-.012)ink=max(ink,scaleRule(x,.01,.00019,footprint));
            if(p.z>-.05)ink=max(ink,scaleRule(x,.1,.0012,footprint));
            if(p.z>-.09)ink=max(ink,scaleRule(x,1.,.0035,footprint));
        }
        base=mix(base,vec3(.9,.97,.92),ink);
        base=mix(base,vec3(.92,.72,.4),1.-smoothstep(.002,.003+footprint,abs(p.z+.135)));
    }
    vec3 lamp=normalize(vec3(-.49,.87,-.43));
    float lit=max(0.,dot(lamp,n));
    if(lit>0.) {
        vec3 ignore;
        float reach=16.;
        if(workshopRay(p+n*.00004,lamp,reach,ignore,true)<(reserved>>2))lit=0.;
        Hit shadow; shadow.t=16.;
        if(lit>0. && p.x>2. && authoredRay(p+n*.00004,lamp,true,shadow))lit=0.;
    }
    float contact=tag==18u?.14*exp(-10.*max(0.,p.y/size.y)):0.;
    vec3 colour=base*(.57+.18*n.y+.43*lit-.16*n.x-contact);
    return colour;
}
