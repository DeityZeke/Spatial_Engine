// Mirrored page, clump and model addresses from ground_cover.hpp.
int coverStart(){return int(projection>>2)+256*3072+1048576;}
int patchOffset(ivec2 block) {
    ivec2 page=((block>>2)+280)%14,slot=block&3;
    return 562*(page.x+14*page.y)+35*(slot.x+4*slot.y);
}
vec2 scatter(uint info){return (vec2((info>>24)&15u,info>>28)-8.)/160.;}
int segment(uint bits,float p,out float lo,out float hi) {
    vec3 walls=vec3(.3125,.8125,1.3125)+.125*vec3((uvec3(bits)>>uvec3(0,2,4))&3u);
    bool first=p<walls.y;
    lo=first?(p<walls.x?0.:walls.x):(p<walls.z?walls.y:walls.z);
    hi=first?(p<walls.x?walls.x:walls.y):(p<walls.z?walls.z:2.);
    return first?(p<walls.x?0:1):(p<walls.z?2:3);
}
int patchCell(int id,ivec2 block,vec2 p,out vec2 lo,out vec2 hi) {
    uint splits=words[id+34];
    vec2 uv=p-vec2(block)*2.;
    int row=segment(splits,uv.y,lo.y,hi.y);
    int column=segment(splits>>(6*(row+1)),uv.x,lo.x,hi.x);
    lo+=vec2(block)*2.;hi+=vec2(block)*2.;
    return id+2+2*(column+4*row);
}
// A small contact shadow at the rooted base, faded with the clump.
float soilShadow(vec2 p,float t) {
    ivec2 block=ivec2(floor(p*.5));
    vec2 lo,hi;
    uint info=words[patchCell(coverStart()+patchOffset(block),block,p,lo,hi)+1];
    if(info==0u)return 1.;
    vec2 q=(p-(lo+hi)*.5-scatter(info))/((hi-lo)*.5-abs(scatter(info)));
    float shade=(info&31u)>=23u?.15:.44;
    return 1.-shade*(1.-smoothstep(0.,1.,dot(q,q)))*(1.-smoothstep(12.,22.,t));
}

// The ground library shares the half-space encoding and traversal used for
// bark and leaves. Transform a ray to a 32 x 64 x 32 tuft. Parameter t stays
// in metres throughout, even when the vertical scale changes.
bool plantHit(int library,uint info,float bed,vec2 low,vec2 high,vec3 ray,float near,float far,
              out float hit,out float level,out vec3 normal,out uint pigment) {
    float scale=float((info>>8)&255u)*.01;
    vec2 jitter=scatter(info);
    vec2 span=2.*(high-low)-4.*abs(jitter);
    vec2 centre=.5*(low+high)+jitter;
    vec3 inverse=treeInverse(ray);
    vec2 y=(bed-eye.y+scale*vec2(-.03125,.96875))*inverse.y;
    float begin=max(near,min(y.x,y.y)),end=min(far,max(y.x,y.y));
    if(end<=begin)return false;
    vec2 entry=(centre-eye.xz-.25*span)*inverse.xz,exitD=(centre-eye.xz+.25*span)*inverse.xz;
    vec2 lo=min(entry,exitD),hi=max(entry,exitD);
    begin=max(begin,max(lo.x,lo.y));
    end=min(end,min(hi.x,hi.y));
    if(end<=begin)return false;
    vec2 flip=vec2((info&32u)!=0u?-1.:1.,(info&64u)!=0u?-1.:1.);
    bool swapXZ=(info&128u)!=0u;
    vec3 o=eye+begin*ray;
    o=vec3(o.x-centre.x,(o.y-bed)/scale,o.z-centre.y);
    vec3 d=vec3(ray.x,ray.y/scale,ray.z);
    if(swapXZ){o.xz=o.zx;d.xz=d.zx;span=span.yx;}
    o.xz*=flip/span;d.xz*=flip/span;
    // Work in four-voxel blocks from a local origin to keep the entry
    // calculation precise even on the other side of the survey.
    o=o*16.+vec3(4,.5,4);
    vec3 inv=treeInverse(d),stepSide=step(vec3(0),d);
    int index=library+1024*(int(info&31u)-1);
    float t=0.,last=(end-begin)*16.;
    [[dont_unroll]] for(int b=0;b<34 && t<last;++b) {
        ivec3 cell=ivec3(floor(o+(t+.0025)*d));
        if(any(lessThan(cell,ivec3(0))) || any(greaterThanEqual(cell,ivec3(8,16,8))))break;
        uint offset=words[index+cell.x+8*cell.z+64*cell.y];
        vec3 exits=(vec3(cell)+stepSide-o)*inv;
        float next=min(last,min(exits.x,min(exits.y,exits.z)));
        if(offset!=0u) {
            float extra,tone;
            if(fineHit(library+int(offset),4,4,clamp(o+t*d-vec3(cell),0.,1.),d,inv,stepSide,next-t,extra,normal,tone)) {
                normal.xz*=flip/span;
                if(swapXZ)normal.xz=normal.zx;
                normal.y/=scale;
                normal=normalize(normal);
                if(dot(normal,ray)>0.)normal=-normal;
                hit=begin+(t+extra)/16.;
                level=(o.y+(t+extra)*d.y)/16.;
                pigment=uint(round(7.*tone));
                return true;
            }
        }
        t=max(t+.001,next);
    }
    return false;
}


// For a clump only a few pixels across use the sculpt's three orthogonal
// projections. Retain the root, orientation, size and gaps between tufts.
// Intersection is in the same local frame as the near model.
bool tuftSheet(int library,uint info,float bed,vec2 lo,vec2 hi,vec3 ray,float a,float b,
               out float hit,out float level,out vec3 n,out uint pigment) {
    float scale=float((info>>8)&255u)*.01;
    vec2 jitter=scatter(info);
    vec2 centre=.5*(lo+hi)+jitter;
    vec2 span=2.*(hi-lo)-4.*abs(jitter);
    vec3 origin=vec3(centre.x,bed,centre.y);
    vec3 o=eye-origin;
    vec3 inv=treeInverse(ray);
    // A low horizontal slice also closes the gap directly above a tuft.
    vec3 t=(vec3(0.,.055*scale,0.)-o)*inv;
    vec2 flip=vec2((info&32u)!=0u?-1.:1.,(info&64u)!=0u?-1.:1.);
    bool swapXZ=(info&128u)!=0u;
    int model=int(info&31u)-1;
    int first=library+26*1024+640*model;
    hit=b;
    [[unroll]] for(int i=0;i<3;++i) {
        float d=t[i];
        if(d<a || d>=hit || (i==1 && abs(ray.y)<.0001))continue;
        vec3 p=o+ray*d;
        vec2 q=p.xz/span;
        if(swapXZ)q=q.yx;
        ivec2 k=ivec2(floor((flip*q+.25)*64.));
        float h=p.y/scale+.03125;
        if(any(lessThan(k,ivec2(0))) || any(greaterThanEqual(k,ivec2(32))) || h<0. || h>=1.)continue;
        bool side=swapXZ?i==2:i==0;
        int index=i==1?4096+k.x+32*k.y:(side?2048+k.y:k.x)+32*int(h*64.);
        uint v=(words[first+index/8]>>uint(4*(index&7)))&15u;
        if(v!=0u) {
            hit=d;
            level=h;
            pigment=v-1u;
        }
    }
    n=normalize(vec3(-ray.x,.62,-ray.z));
    return hit<b;
}

vec3 plantLight(uint info,uint pigment,float level,vec3 n,vec3 ray,float t) {
    vec3 p=eye+ray*t;
    uint model=(info&31u)-1u,kind=model/2u;
    float warmth=float((info>>16)&255u)/255.;
    float variation=hash(floor(p*34.));
    vec3 green=mix(vec3(.156,.337,.103),vec3(.563,.581,.182),warmth);
    if(kind<3u)green=mix(vec3(.29,.49,.127),vec3(.82,.613,.247),warmth);
    if(kind>=3u && kind<=5u)green=mix(vec3(.073,.305,.19),vec3(.48,.57,.152),warmth);
    if(kind==6u || kind==7u || kind==12u)green=mix(vec3(.078,.31,.144),vec3(.374,.612,.151),warmth);
    if(kind==10u)green=mix(vec3(.216,.285,.138),vec3(.496,.479,.217),warmth);
    vec3 base=green;
    if(pigment==0u)base*=.61;
    if(pigment==2u)base=mix(green,vec3(.9,.89,.346),.28);
    if(pigment==3u)base=kind==11u?mix(vec3(.315,.322,.092),vec3(.563,.265,.106),warmth):vec3(.795,.596,.26);
    if(pigment==4u)base=vec3(.32,.141,.061);
    if(pigment==5u)base=kind==9u?mix(vec3(.345,.19,.77),vec3(.71,.365,.84),float(model&1u)):
                              kind==12u?vec3(1.,.59,.71):vec3(1.,.959,.825);
    if(pigment==6u)base=vec3(1.,.565,.04);
    if(pigment==7u)base=vec3(1.,.878,.617);
    float shade=shadow(p+sun*.45,t);
    if(shade>0.)shade*=groveLight(p+sun*.14);
    float side=abs(dot(n,sun));
    float top=kind==11u || kind==12u?.88:.4+.60*smoothstep(.01,.42,level);
    vec3 fill=vec3(.46,.55,.63)*(.95+.26*n.y);
    vec3 direct=vec3(.952,.861,.696)*(.36+.46*side)*shade;
    return displayRange(base*(.88+.22*variation)*top*(fill+direct));
}

// Same corner function, metre scales and seed offsets as the placement
// recipe in ground_cover.cpp. Evaluate the continuous field here. The
// detailed patch takes its value at its two-metre centre.
float coverCorner(ivec2 p,uint seed) {
    uint h=uint(p.x)*0x8da6b343u ^ uint(p.y)*0xd8163841u ^ seed;
    h=(h^(h>>16))*0x7feb352du;
    h=(h^(h>>15))*0x846ca68bu;
    h^=h>>16;
    return float(h>>8)*(1./8388608.)-1.;
}
float coverField(vec2 uv,uint seed) {
    ivec2 p=ivec2(floor(uv));
    vec2 f=smoothstep(0.,1.,fract(uv));
    return mix(mix(coverCorner(p,seed),coverCorner(p+ivec2(1,0),seed),f.x),
               mix(coverCorner(p+ivec2(0,1),seed),coverCorner(p+1,seed),f.x),f.y);
}

// Shade several heights above the tangent plane of this terrain hit.
// The low layer fills gaps, upper layers leave glimpses of seed heads
// and flowers. Only the local sculpts and their projections change depth.
vec3 fieldColour(vec3 soil,vec3 p,vec3 d,vec3 n,float t,uint zone,float support,float lift) {
    bool bank=zone==9u || zone==15u;
    bool meadow=zone==6u;
    bool arid=zone==11u;
    bool grass=zone==12u || meadow;
    bool shade=zone==2u || zone==4u || zone==5u || zone==8u;
    if(!(bank || arid || grass || shade || zone==13u) || t<10. || support<=0.)return soil;
    if(bank)support*=smoothstep(-.15,.55,lift);
    float spread=smoothstep(9.,32.,t)*(1.-smoothstep(470.,980.,t));
    uint seed=words[coverStart()+196*562];
    float drift=coverField(p.xz/23.,seed+19u);
    float growth=coverField(p.xz/7.,seed+6u);
    float density=clamp(.66+.49*growth+.24*drift,.09,1.);
    float warmth=clamp(.57-.35*drift+.2*growth,.03,.98);
    vec3 green=grass?mix(vec3(.263,.398,.108),vec3(.828,.609,.207),warmth):
               bank?mix(vec3(.072,.239,.108),vec3(.421,.505,.122),warmth):
               shade?vec3(.109,.233,.065):vec3(.399,.337,.124);
    // Fade the finest strands first as a pixel grows across a clump.
    float facing=max(.12,-dot(n,d));
    vec2 shift=d.xz*min(4.,n.y/facing)*(grass?.68:bank?.83:shade?.32:.39);
    vec3 result=soil;
    float fine=1.-smoothstep(.045,.18,t/(974.*facing));
    float strand=1.-smoothstep(.17,.63,t/(974.*facing));
    vec3 bloom=drift>.15?vec3(.57,.243,.789):vec3(1.,.96,.78);
    float flowers=(grass?smoothstep(.17,.74,growth)*(1.11*(meadow?1.:.23)):0.);
    [[dont_unroll]] for(int layer=0;layer<3;++layer) {
        float level=float(layer)*.5;
        vec2 xz=p.xz-shift*(.08+.87*level);
        vec2 uv=mat2(.91,.4146,-.4146,.91)*xz;
        float bunch=noise2(uv*1.52);
        float head=noise2(uv*4.6);
        float filaments=noise2(vec2(uv.x*13.4,uv.y*8.3));
        float tuft=.48*bunch+.34*mix(.5,head,strand)+.18*mix(.5,filaments,fine);
        float patchy=tuft+.35*(density-.56)-(arid?.24:shade?.19:0.);
        float alpha=smoothstep(.16+.46*level,.54+.40*level,patchy);
        float light=.72+.32*level+.62*(tuft-.42);
        vec3 tips=mix(green,vec3(.995,.858,.434),grass?.42*level*level:bank?.25*level:0.);
        vec3 colour=tips*light;
        if(grass && layer>0) {
            float flecks=smoothstep(.46,.77,head+.24*(filaments-.5)*fine);
            colour=mix(colour,bloom,flowers*(.35+.65*flecks)*level);
        }
        result=mix(result,colour,alpha);
    }
    return mix(soil,result,spread*support);
}

vec3 plantSurface(vec3 ray,inout float depth,vec3 behind) {
    bool closeOnly=hudOn==-4.;
    float reach=closeOnly?22.:47.;
    float end=depth<0.?reach:min(depth,reach);
    int first=coverStart();
    int library=first+196*562+1;
    vec2 stepSide=step(vec2(0),ray.xz),inv=treeInverse(ray).xz;
    float t=0.,through=0.;
    [[dont_unroll]] for(int j=0;j<37 && t<end;++j) {
        ivec2 block=ivec2(floor((eye.xz+ray.xz*(t+.0006))*.5));
        if(t>=through) {
            ivec2 page=block>>2;
            ivec2 slot=(page+280)%14;
            int span=first+562*(slot.x+14*slot.y)+560;
            vec2 edge=((vec2(page)+stepSide)*8.-eye.xz)*inv;
            through=min(end,min(edge.x,edge.y));
            vec2 range=eye.y+vec2(t,through)*ray.y;
            if(min(range.x,range.y)>treeReal(span+1) || max(range.x,range.y)<treeReal(span)) {
                t=max(t+.0004,through);
                continue;
            }
        }
        vec2 side=((vec2(block)+stepSide)*2.-eye.xz)*inv;
        float next=min(end,min(side.x,side.y));
        int id=first+patchOffset(block);
        vec2 y=eye.y+vec2(t,next)*ray.y;
        if(min(y.x,y.y)<=treeReal(id+1) && max(y.x,y.y)>=treeReal(id)) {
            float q=t;
            // Four strips each with four independent X intervals.
            [[dont_unroll]] for(int k=0;k<16 && q<next;++k) {
                vec2 low,high;
                int base=patchCell(id,block,eye.xz+ray.xz*(q+.0006),low,high);
                vec2 edges=(mix(low,high,stepSide)-eye.xz)*inv;
                float last=min(next,min(edges.x,edges.y));
                uint info=words[base+1];
                float hit,level;vec3 n;uint pigment;
                if(info!=0u) {
                    float bed=treeReal(base);
                    // Stagger the handoff by root. A tall reed keeps its
                    // sculpt longer than a tiny, low growing clump.
                    float stretch=float((info>>8)&255u)*.01;
                    float swapAt=9.+5.*min(stretch,1.8)+5.*float((info>>24)&15u)/15.;
                    bool detail=closeOnly || q<swapAt;
                    bool seen;
                    if(detail)seen=plantHit(library,info,bed,low,high,ray,q,last,hit,level,n,pigment);
                    else seen=tuftSheet(library,info,bed,low,high,ray,q,last,hit,level,n,pigment);
#ifdef SHARED_SURVEY
                    // The root bounds in plan coincide with the pad.
                    // Omit decorative shoots through the floor and paving.
                    if(seen && (reserved>>2)>0u) {
                        vec2 worldPoint=eye.xz+ray.xz*hit;
                        [[dont_unroll]] for(uint i=0u;i<max(millCount,1u);++i) {
                            vec2 local=worldPoint-siteOrigin.xz;
                            uint root=0u;
                            if(millCount>0u) {
                                vec2 axis=mills[i].yaw;
                                local=mat2(axis,-axis.y,axis.x)*(worldPoint-mills[i].origin.xz);
                                root=mills[i].begin;
                            }
                            if(all(greaterThanEqual(local,parts[root].lo.xz)) && all(lessThan(local,parts[root].hi.xz)))
                                seen=false;
                        }
                    }
#endif
                    if(seen) {
                        depth=hit;
                        float fade=closeOnly?smoothstep(12.,22.,hit):smoothstep(18.,mix(reach,32.,smoothstep(.41,.84,-ray.y)),hit);
                        return mix(plantLight(info,pigment,level,n,ray,hit),behind,fade);
                    }
                }
                q=max(q+.0004,last);
            }
        }
        t=max(t+.0004,next);
    }
    return behind;
}
