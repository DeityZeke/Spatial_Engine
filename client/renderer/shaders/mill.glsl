// Four independent bounds trees in local poses. Rotate the query into
// each body instead of rebuilding or reprojecting a wheel every tick.
// The final range contains at most 36 changing water and gauge boxes.
uint millRay(MillPose m,vec3 p,vec3 d,inout float hit,out vec3 n,out vec3 local,bool shadow) {
    uint limit=m.end;
    uint found=limit,start=m.begin;
    [[dont_unroll]] for(int body=0;body<=4;++body) {
        uint end=body==4?limit:parts[start].end;
        vec3 o=p,dir=d;
        vec2 phase=body==1?m.rotor:m.shaft;
        mat2 spin=mat2(phase,-phase.y,phase.x);
        bool rotating=body==1 || body==2;
        if(rotating) {
            vec2 bearing=vec2(0.,m.bearing);
            o.xy=(o.xy-bearing)*spin+bearing;
            dir.xy*=spin;
        } else if(body==3)o.y-=m.lift;
        vec3 normal;
        uint part=installationRay(o,dir,hit,normal,shadow,start,end);
        if(part<end) {
            if(shadow)return part;
            n=normal;
            if(rotating)n.xy=spin*normal.xy;
            local=o+hit*dir;
            found=part;
        }
        start=end;
    }
    return found;
}

vec3 millBody(MillPose m,vec3 behind,vec3 ray,inout float depth) {
    vec3 o=eye-m.origin,d=ray,light=sun;
    mat2 intoSite=mat2(m.yaw,-m.yaw.y,m.yaw.x);
    o.xz=intoSite*o.xz;
    d.xz=intoSite*d.xz;
    light.xz=intoSite*light.xz;
    float hit=depth<0.?1e6:depth;
    vec3 normal,p;
    uint index=millRay(m,o,d,hit,normal,p,false);
    if(index>=m.end)return behind;
    depth=hit;
    SiteNode item=parts[index];
    uint material=item.colour>>24;
    vec3 base=vec3((item.colour>>16)&255u,(item.colour>>8)&255u,item.colour&255u)/255.;
    vec3 s=item.hi-item.lo;
    vec3 q=floor(128.*p)/128.;
    float grain=hash(q*128.)-.5;
    vec3 edge=min(p-item.lo,item.hi-p);
    float bevel=1.-smoothstep(.001,.008,min(max(edge.x,edge.y),max(min(edge.x,edge.y),edge.z)));
    if(material==4u) {
        vec2 grainUV=s.y>max(s.x,s.z)?q.yx:q.xy;
        float curl=noise2(grainUV*vec2(1.,6.));
        float line=noise2(grainUV*vec2(2.,96.)+vec2(0.,7.*curl));
        base*=.77+.23*line+.18*curl+.14*grain;
        base+=vec3(.087,.062,.019)*bevel;
    } else if(material==5u) {
        float wave=noise2(vec2(q.x-m.time*.52,q.z+q.y)*vec2(12.,36.));
        base=base*(.89+.23*wave)+vec3(.28,.34,.41)*(.6*bevel+smoothstep(.55,.94,wave));
    } else if(material==11u || material==12u) {
        if(m.clutch>.5 && material==12u)base=vec3(.79,.56,.23);
        float shine=pow(max(0.,dot(reflect(d,normal),light)),18.);
        base=base*(.96+.18*grain)+vec3(.89,.86,.8)*(.23*bevel+.3*shine);
    } else {
        vec2 uv=abs(normal.y)>.8?q.xz:q.xy;
        base*=.93+.21*grain+.16*noise2(uv*16.);
        if(s.x>7.) {
            vec2 tile=uv*vec2(1.2,2.4);
            tile.x+=.5*mod(floor(tile.y),2.);
            vec2 seam=abs(fract(tile)-.5);
            base*=.96+.16*hash(vec3(floor(tile),0.))-.32*smoothstep(.46,.497,max(seam.x,seam.y));
        }
    }
    float direct=max(0.,dot(normal,light));
    if(direct>.01 && material!=5u) {
        vec3 ignoreN,ignoreP;
        float reach=15.;
        if(millRay(m,o+d*hit+normal*.0015,light,reach,ignoreN,ignoreP,true)<m.end)direct=0.;
    }
    float ambient=.79+.16*normal.y+.08*normal.z;
    return mix(base*(ambient+vec3(.64,.54,.39)*direct),mist,.42*smoothstep(27.,160.,hit));
}

vec3 millSurface(vec3 behind,vec3 ray,inout float depth) {
    [[dont_unroll]] for(uint i=0u;i<millCount;++i) {
        // The maximum 4 x 3 x 2 half-extents fit a 6 m sphere in all poses.
        vec3 delta=mills[i].origin-eye;
        float along=clamp(dot(delta,ray),0.,depth<0.?1e6:depth);
        vec3 offset=delta-ray*along;
        if(dot(offset,offset)<=36.)behind=millBody(mills[i],behind,ray,depth);
    }
    return behind;
}
