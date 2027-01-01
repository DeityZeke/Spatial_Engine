// The eye and every bound have already been rebased to the worktop in
// double precision. At world x=4096 float spacing would be almost 0.5 mm.
float scaleRule(float x,float pitch,float thickness,float footprint) {
    float dist=abs(fract(x/pitch+.5)-.5)*pitch;
    float lineWidth=min(thickness,max(.000018,footprint*2.));
    return (1.-smoothstep(lineWidth,lineWidth+footprint,dist))*
           (1.-smoothstep(.18,.49,footprint/pitch));
}
vec3 comparisonScene(vec3 d,inout float hit) {
    vec3 n;
    uint index=workshopRay(eye,d,hit,n,false);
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
    }
    float contact=tag==18u?.14*exp(-10.*max(0.,p.y/size.y)):0.;
    vec3 colour=base*(.57+.18*n.y+.43*lit-.16*n.x-contact);
    return colour;
}
