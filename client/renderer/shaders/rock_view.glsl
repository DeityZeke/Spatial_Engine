// The survey tail contains the same indexed faces that support the lab.
// Traverse preorder bounds directly without an auxiliary stack.
vec3 localPoint(uint k){
    return uintBitsToFloat(uvec3(words[k],words[k+1],words[k+2]));
}
struct RockHit {float distance; vec3 normal; vec3 colour;};
void facet(uint k,vec3 o,vec3 ray,inout RockHit hit) {
    vec3 a=localPoint(k),u=localPoint(k+3)-a,v=localPoint(k+6)-a;
    vec3 p=cross(ray,v),w=o-a,q=cross(w,u);
    float det=dot(u,p);
    if(abs(det)<1e-8)return;
    float x=dot(w,p)/det,y=dot(ray,q)/det,z=dot(v,q)/det;
    if(min(x,y)<-1e-6 || x+y>1.000001 || z<.0001 || z>=hit.distance)return;
    hit.distance=z;
    hit.normal=sign(det)*normalize(cross(u,v));
    hit.colour=unpackUnorm4x8(words[k+9]).bgr;
}
RockHit stoneHit(vec3 o,vec3 ray,bool shadowRay) {
    RockHit hit=RockHit(60.,vec3(0.),vec3(0.));
    uint first=uint(wetArea.x),size=uint(wetArea.y);
    vec3 inv=mix(vec3(-1.),vec3(1.),greaterThanEqual(ray,vec3(0.)))/max(abs(ray),vec3(1.e-8));
    uint id=0;
    while(id<size) {
        uint k=first+9*id;
        vec3 a=(localPoint(k)-.00001-o)*inv,b=(localPoint(k+3)+.00001-o)*inv;
        vec3 lo=min(a,b),hi=max(a,b);
        if(max(max(0.,lo.x),max(lo.y,lo.z))>min(min(hit.distance,hi.x),min(hi.y,hi.z))) {
            id=words[k+6];
            continue;
        }
        ++id;
        uint start=first+9*size+10*words[k+7],count=words[k+8];
        for(uint i=0;i<count;++i)facet(start+i*10,o,ray,hit);
        if(shadowRay && hit.distance<60.)return hit;
    }
    return hit;
}
vec3 rockScene(vec3 ray) {
    RockHit hit=stoneHit(eye,ray,false);
    vec3 c=sky(ray);
    vec3 noon=normalize(vec3(-.21,1.,-.26));
    if(hit.distance<60.) {
        vec3 n=hit.normal,p=eye+hit.distance*ray;
        vec2 uv=vec2(dot(p.xz,vec2(.79,.63)),p.y);
        float grain=noise2(floor(uv*130.)*.53);
        float vein=noise2(uv*vec2(4.,28.)+noise2(uv*2.3)*2.);
        float streak=noise2(p.xz*3.7+p.y*.45);
        float tint=.83+.11*grain+.15*vein+.1*streak;
        vec3 stone=hit.colour*tint;
        float lambert=max(dot(n,noon),0.);
        if(lambert>0. && stoneHit(p+n*.001,noon,true).distance<60.)lambert=0.;
        vec3 ambient=vec3(.48,.53,.64)*(.94+.22*n.y+.055*p.y);
        c=displayRange(stone*(ambient+vec3(.89,.75,.57)*lambert));
        c=mix(c,mist,.16*smoothstep(4.,18.,hit.distance));
    }
    RockHit wet=RockHit(hit.distance,vec3(0.),vec3(0.));
    for(uint i=0;i<uint(wetArea.w);++i)facet(uint(wetArea.z)+10*i,eye,ray,wet);
    if(wet.distance<hit.distance) {
        vec3 p=eye+ray*wet.distance;
        bool spill=abs(wet.normal.y)<.99;
        vec2 uv=spill?p.xy:p.xz;
        float a=noise2(uv*vec2(10.,28.)),b=noise2(uv*vec2(26.,7.)+a);
        vec3 n=normalize(wet.normal+.075*vec3(a-.5,0.,b-.5));
        float glint=pow(max(0.,dot(reflect(ray,n),noon)),150.);
        vec3 surface=mix(wet.colour,vec3(.78,.92,.98),.06+.60*pow(1.-abs(dot(n,ray)),3.));
        surface+=vec3(.14*(a+b-1.)+.8*glint);
        if(spill)surface+=vec3(.3*smoothstep(.1,.7,noise2(uv*vec2(53.,5.)))*min(1.,abs(baseY)*20.));
        c=mix(c,surface,spill?.78:smoothstep(0.,.025,hit.distance-wet.distance)*(.42+.54*smoothstep(.0,.8,hit.distance-wet.distance)));
    }
    return c;
}
