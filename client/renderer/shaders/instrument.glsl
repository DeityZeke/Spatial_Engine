// Riverlands survey stand, visible from either side. The height of this
// display and its data belong to presentation. It contributes no collision,
// stored material, generator state or simulation time.
bool standBox(vec3 p,vec3 inv,vec3 extent,inout float hit,out vec3 q,out float light) {
    vec3 a=(-extent-p)*inv,b=(extent-p)*inv;
    vec3 nearT=min(a,b),farT=max(a,b);
    float t=max(nearT.x,max(nearT.y,nearT.z));
    if(t<.025 || t>=hit || t>min(farT.x,min(farT.y,farT.z)))return false;
    hit=t;
    q=p+t/inv;
    light=nearT.z==t?1.:(nearT.y==t && q.y>0.?1.26:.65);
    return true;
}
void stationMeter(WindTrail meter,vec3 p,vec3 d,inout float hit,inout vec3 colour) {
    vec3 inv=1./mix(d,vec3(1e-7),lessThan(abs(d),vec3(1e-7)));
    vec3 q;
    float l;
    vec3 wood=vec3(.42,.23,.10),dark=vec3(.07,.135,.14),brass=vec3(.92,.67,.29);
    for(int i=-1;i<=1;i+=2) {
        if(standBox(p-vec3(float(i)*.86,-3.,0.),inv,vec3(.079,3.35,.085),hit,q,l)) {
            bool collar=abs(q.y-2.36)<.042 || abs(q.y-2.2)<.023;
            colour=l*(collar?brass:wood*(.9+.1*sin(q.x*244.+q.z*82.+q.y*.8)));
        }
    }
    if(standBox(p-vec3(0.,.485,0.),inv,vec3(1.205,.049,.215),hit,q,l))
        colour=l*wood;
    if(!standBox(p,inv,vec3(1.13,.45,.145),hit,q,l))return;
    vec2 uv=q.xy;
    vec2 edge=vec2(1.13,.45)-abs(uv);
    colour=l*wood;
    if(abs(q.z)<.144 || min(edge.x,edge.y)<.039)return;
    colour=min(edge.x,edge.y)<.057?brass:dark;
    if(abs(uv.x)>.996 && abs(uv.y)>.297) {
        if(length(abs(uv)-vec2(1.023,.344))<.025)colour=brass;
        return;
    }
    if(abs(uv.x)<.08 && abs(uv.y-.357)<.016)
        colour=meter.speed<0.?vec3(1.,.2,.1):meter.speed>0.?vec3(.29,1.,.71):brass;
    int dial=int(clamp(round(uv.x/.69)+1.,0.,2.));
    vec2 local=uv-vec2(float(dial-1)*.69,0.);
    float r=length(local),x=meter.normal[dial];
    if(r>.299)return;
    colour=brass*(.85+.45*local.y);
    if(r>.276)return;
    colour=vec3(.035,.074,.08);
    if(meter.phase< -1.5) {
        if(dial==1) {
            if(r<.04 || (r>.222 && r<.24) || (r<.237 && abs(sin(4.*(atan(local.y,local.x)-x)))*r<.038))
                colour=brass;
        } else if(r<.24 && local.y<.48*x-.24)
            colour=dial==0?vec3(.19,.66,.85):vec3(.34,.89,.71);
        return;
    }
    float theta=atan(local.x,local.y);
    if(r>.201 && r<.248 && abs(theta)<2.22 && abs(sin(theta*8.))<.14)colour=vec3(.96,.92,.75);
    vec2 pointer=vec2(sin(x*2.1),cos(x*2.1));
    if(r<.033 || (dot(local,pointer)>0. && r<.207 && abs(dot(local,vec2(pointer.y,-pointer.x)))<.012))
        colour=x<0.?vec3(.34,.81,1.):vec3(1.,.58,.22);
}
