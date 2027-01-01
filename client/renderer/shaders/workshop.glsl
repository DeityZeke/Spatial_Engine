// Both the hearth and the smaller wick use advected noise for the tip.
float fireWave(vec2 p,float clock){
    float wave=noise2(p+vec2(0.,-clock*5.));
    return noise2(p*vec2(1.86,1.2)+vec2(wave*1.6,-clock*7.));
}
// Riverlands. Stackless traversal of the shared installation's local bounds
// index. The host uses the same box extents for support and passage checks.
uint installationRay(vec3 o,vec3 d,inout float hit,out vec3 normal,bool shadowRay,uint begin,uint limit) {
    float nearClip=mode==4.?.000001:.0005;
    vec3 inv=1./mix(d,vec3(1e-7),lessThan(abs(d),vec3(1e-7)));
    uint found=limit;
    [[dont_unroll]] for(uint k=begin;k<limit;) {
        SiteNode part=parts[k];
        vec3 a=(part.lo-o)*inv,b=(part.hi-o)*inv;
        vec3 entry=min(a,b),exitT=max(a,b);
        float t=max(max(entry.x,entry.y),entry.z);
        if(t>=hit || max(t,nearClip)>min(min(exitT.x,exitT.y),exitT.z)) {
            k=part.end;
            continue;
        }
        uint i=k++;
        if(part.end!=k || t<nearClip)continue;
        uint material=part.colour>>24;
        if(material==6u && (watts<=0. || shadowRay))continue;
        if(shadowRay && material==10u)continue;
        if(shadowRay)return i;
        found=i;
        hit=t;
        normal=-sign(d)*(entry.x==t?vec3(1,0,0):entry.y==t?vec3(0,1,0):vec3(0,0,1));
    }
    return found;
}
uint workshopRay(vec3 o,vec3 d,inout float hit,out vec3 normal,bool shadowRay) {
    return installationRay(o,d,hit,normal,shadowRay,0u,reserved>>2);
}

// Purposefully quantized like the original cabin. The material class is
// the palette tag on each published part. No world-space texture swimming.
vec3 workshopFinish(SiteNode item,vec3 p,vec3 n,vec3 d,float heat) {
    uint tag=item.colour>>24;
    vec3 base=vec3((item.colour>>16)&255u,(item.colour>>8)&255u,item.colour&255u)/255.;
    vec3 q=floor(128.*p)/128.;
    vec2 uv=n.y!=0.?q.xz:n.x!=0.?q.zy:q.xy;
    vec3 size=item.hi-item.lo;
    vec3 side=min(p-item.lo,item.hi-p)+abs(n);
    float edge=min(side.x,min(side.y,side.z));
    float lightEdge=1.-smoothstep(.0015,.009,edge);
    float grain=hash(q*128.)-.5;
    bool wood=tag==4u || tag==16u || tag==17u || (tag==15u && base.r>1.32*base.b);
    if(wood) {
        bool vertical=size.y>max(size.x,size.z);
        vec2 f=vertical || (size.x<size.z && n.y!=0.)?uv.yx:uv;
        float curl=noise2(f*vec2(1.1,5.2));
        float line=noise2(f*vec2(3.,98.)+vec2(0.,6.*curl));
        base*=.78+.19*curl+.23*line+.14*grain;
        base+=vec3(.062,.041,.016)*lightEdge;
    } else if(tag==6u) {
        float h=(q.y-item.lo.y)/size.y;
        vec2 flame=vec2(q.x+q.z,q.y)*vec2(12.,4.);
        float wave=noise2(flame+vec2(0.,-siteTime*5.));
        float tips=fireWave(flame,siteTime);
        float intensity=heat*(1.04-.95*h+.65*(wave-.5)+.42*(tips-.5)+.13*grain);
        vec3 red=mix(vec3(.095,.046,.034),vec3(1.22,.205,.015),smoothstep(.12,.52,intensity));
        return mix(red,vec3(1.54,1.33,.66),smoothstep(.5,.92,intensity));
    } else if(tag==5u) {
        float phase=flowKg>0.?siteTime:0.;
        float wave=noise2(uv*vec2(14.,27.)+vec2(phase,phase*4.));
        return base*(.83+.26*wave)+vec3(.21,.33,.42)*(.51*lightEdge+smoothstep(.51,.93,wave));
    } else if(tag==11u || tag==15u) {
        float sheen=pow(max(0.,dot(reflect(d,n),normalize(vec3(-.4,.65,-.64)))),14.);
        base*=.92+.13*noise2(uv*13.)+.13*grain;
        base+=vec3(.94,.89,.76)*(.18*lightEdge+.17*sheen);
    } else if(tag==10u) {
        base=mix(base,vec3(.64,.83,.92),.32+.5*pow(1.-abs(dot(d,n)),3.));
    } else {
        float spot=noise2(uv*12.);
        float vein=noise2(uv*vec2(6.,34.)+2.5*spot);
        base*=.79+.18*vein+.24*spot+.17*grain;
        base+=vec3(.073,.069,.058)*lightEdge;
        if(size.x>8. && n.y>0.) {
            // The ground slab is one bearing surface. Stone courses are
            // a surface finish, with no implied gaps in the support.
            vec2 tile=uv*vec2(1.15,2.3);
            tile.x+=mod(floor(tile.y),2.)*.5;
            vec2 seam=abs(fract(tile)-.5);
            base*=.86+.23*hash(vec3(floor(tile),0.));
            base*=1.-.34*smoothstep(.472,.499,max(seam.x,seam.y));
        }
    }
    float room=step(abs(p.x),3.)*step(.01,p.z)*step(p.z,4.99)*step(p.y,3.35);
    float doorLight=(.2+.19*doorOpen)/(1.+p.x*p.x+.25*p.z*p.z);
    float diffuse=.75+.17*n.y+.07*dot(n,vec3(-.48,0.,-.88));
    diffuse*=mix(1.,.71+doorLight+.07*sashOpen,room);
    float direct=max(0.,dot(n,sun));
    if(direct>.01) {
        vec3 discardNormal;
        float extent=20.;
        if(workshopRay(p+n*.002,sun,extent,discardNormal,true)<(reserved>>2))direct=0.;
    }
    vec3 colour=base*(diffuse+vec3(.62,.55,.41)*direct);
    // Warm indirect light near the range, including the cooling plate
    // after a flame goes out. No local fuel or elapsed-time model.
    vec3 lamp=vec3(0.,.83,3.46)-p;
    float r2=dot(lamp,lamp);
    float bounce=heat*(.31+.69*max(dot(n,normalize(lamp)),0.));
    bounce+=.33*smoothstep(45.,300.,plateC);
    colour+=vec3(1.,.39,.105)*(.085+base)*bounce*1.72/(.66+r2);
    return colour;
}

vec3 workshopSurface(vec3 behind,vec3 d,inout float depth) {
    vec3 origin=eye-siteOrigin;
    float hit=depth<0.?1e6:depth;
    float heat=burning*sqrt(clamp(watts/10000.,0.,1.));
    vec3 n;
    uint part=workshopRay(origin,d,hit,n,false);
    if(part<(reserved>>2)) {
        depth=hit;
        vec3 p=origin+hit*d;
        behind=mix(workshopFinish(parts[part],p,n,d,heat),mist,.42*smoothstep(27.,160.,hit));
    } else if(hit<180.) {
        vec3 p=origin+hit*d;
        if(all(lessThan(abs(p),vec3(13.,4.,12.)))) {
            float reach=20.;
            if(workshopRay(p,sun,reach,n,true)<(reserved>>2))behind*=vec3(.61,.69,.76);
        }
    }
    // A tracer at the actual chimney outlet. Emission depends on the
    // published burning rate and outward shaft flow, animation on the
    // installation clock. These billows are a visual cue only.
    if(heat>0. && shaftFlow<0.) {
        vec3 base=vec3(0.,7.3,4.405)-origin;
        float t=dot(base,d);
        if(t>0. && t<hit+4. && length(base-t*d)<3.6) {
            float flow=clamp(-shaftFlow*300.,0.,1.);
            float density=0.;
            [[dont_unroll]] for(int i=0;i<8;++i) {
                float a=fract(siteTime*.36+float(i)*.125);
                vec3 puff=base+vec3(.64*a*a,2.68*a,.14*a*sin(siteTime+12.*a));
                float range=dot(puff,d);
                float radius=.116+.5*a;
                float r=length(puff-range*d)/radius;
                if(range>0. && range<hit && r<1.)
                    density+=(1.-a)*(1.-smoothstep(.15,1.,r));
            }
            behind=mix(behind,vec3(.51,.485,.445),min(.73,density*.64*heat*flow));
        }
    }
    return behind;
}
