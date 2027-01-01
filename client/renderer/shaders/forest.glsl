// Spatial columns index overlapping instances. Geometry is shared between
// rotations and sizes. Traverse empty bricks before occupied cells.
#ifdef SCREEN_BINS
#include "grove_bins.glsl"
layout(std430,binding=3) readonly buffer Bins {uint masks[];};
#endif
#ifdef GROVE_COUNTS
// Dedicated workload shaders only. Count standing references after
// depth and column rejection, including a fully rejected column.
uvec2 work=uvec2(0);
#ifdef SCREEN_BINS
#define MEASURE_RAY (!occlusion)
#else
#define MEASURE_RAY occlusion
#endif
#endif
float treeReal(int i){return uintBitsToFloat(words[i]);}
vec3 treeVector(int i){return vec3(treeReal(i),treeReal(i+1),treeReal(i+2));}
vec3 treeInverse(vec3 d) {
    return mix(vec3(1e8),1./d,greaterThan(abs(d),vec3(1e-8)));
}
struct TreePixel {uint kind;float tone,age,high;vec3 n;int moving;};
mat3 logBasis(int instance) {
    return mat3(treeVector(instance+8),treeVector(instance+11),treeVector(instance+14));
}
vec3 facetNormal(uint v) {
    vec2 xy=vec2(v&15u,(v>>4)&15u)/7.5-1.;
    vec3 n=vec3(xy,1.-abs(xy.x)-abs(xy.y));
    if(n.z<0.)n.xy=(1.-abs(n.yx))*sign(xy);
    return normalize(n);
}
// Both visibility and shadow rays enter the same clipped microcells.
bool fineHit(int base,int size,int stride,vec3 q,vec3 d,vec3 inv,vec3 stepSide,
             float span,out float extra,out vec3 n,out float tone) {
    float t=0.;
    q*=float(size);
    [[dont_unroll]] for(int i=0;i<25 && t<span*float(size);++i) {
        ivec3 k=ivec3(floor(q+d*(t+.0003)));
        if(any(lessThan(k,ivec3(0))) || any(greaterThanEqual(k,ivec3(size))))break;
        vec3 sides=(vec3(k)+stepSide-q)*inv;
        float next=min(sides.x,min(sides.y,sides.z));
        int offset=k.x+stride*(k.z+k.y*stride);
        uint v=(words[base+(offset>>1)]>>uint(16*(offset&1)))&65535u;
        if(v!=0u) {
            n=facetNormal(v);
            uint code=(v>>8)&31u;
            float entry=t;
            if(code!=31u) {
                float a=(float(code)-16.)/17.-dot(n,q+t*d-vec3(k)-.5);
                if(a<0.)entry=dot(n,d)<0.?t+a/dot(n,d):next;
            }
            if(entry<min(next,span*float(size))) {
                tone=float(v>>13)/7.;
                extra=entry/float(size);
                return true;
            }
        }
        t=max(t+.0002,next);
    }
    return false;
}
bool roundHit(int lib,vec3 n,vec3 q,vec3 d,float len,inout float entry) {
    vec3 orient=sign(n);
    [[dont_unroll]] for(int i=0;i<16;i++) {
        int j=lib+11+i*4;
        vec3 axis=treeVector(j)*orient;
        float dist=treeReal(j+3)-dot(axis,q),v=dot(axis,d);
        if(v>1e-6)len=min(len,dist/v);
        else if(v< -1e-6)entry=max(entry,dist/v);
        else if(dist<0.)return false;
        if(len<entry)return false;
    }
    return true;
}
// End grain runs around the pith, while the depth face exposes fibres
// along the trunk. Both are anchored in cells and soften at distance.
float freshGrain(vec3 p,bool vertical,bool x,float range) {
    vec2 q=p.xz-vec2(82.,79.);
    float broad=noise2(p.xz*.36);
    float detail=1.-smoothstep(5.,21.,range);
    if(vertical) {
        vec2 stripe=vec2(x?p.z:p.x,p.y);
        float grain=noise2(stripe*vec2(3.7,.5)+noise2(stripe*.8));
        return .46+.41*detail*(grain-.5)+.16*(broad-.5);
    }
    float r=length(q*vec2(.98,1.07))+.75*(broad-.5);
    float latewood=smoothstep(.55,1.,sin(r*4.48+.91*sin(r*1.6)));
    float sap=.36+.31*smoothstep(3.,9.,r)+.27*(broad-.5);
    return sap+detail*(.15*(noise2(p.xz*3.7)-.5)-.24*latewood);
}
bool treeRay(int lib,int instance,bool previewTree,vec3 start,vec3 ray,vec2 interval,bool occlusion,inout float hit,inout TreePixel shade) {
    vec3 base=treeVector(instance);
    float s=treeReal(instance+3);
    vec2 rot=vec2(treeReal(instance+4),treeReal(instance+5));
    mat2 m=mat2(rot,vec2(-rot.y,rot.x));
    uint tag=words[instance+6],kind=tag&255u,stage=(tag>>8)&7u;
    bool detached=stage==5u;
    vec3 o=start-base,d=ray;
    if(detached) {
        mat3 localFrame=transpose(logBasis(instance));
        o=localFrame*o;
        d=localFrame*d;
    } else {
        o.xz=m*o.xz;d.xz=m*d.xz;
    }
    vec3 inv=treeInverse(d);
    // Only sample the current bed for trees whose footprint the ray crosses.
    // HarvestTool::tag packs a local cut in the shared instance word.
    // Every tile, shadow ray and detail level sees the same missing cells.
    uint bounds=words[lib+77+int(kind)];
    float radius=float(bounds&255u)*s,top=float(bounds>>8);
    int bottomRow=detached?int((tag>>13)&255u):0;
    if(stage==4u)top=22.;
    vec2 a=(-radius-o.xz)*inv.xz,b=(radius-o.xz)*inv.xz;
    vec2 lo=min(a,b),hi=max(a,b);
    // The same tree can span several directory tiles. Trace only the part
    // in this tile, with a small overlap at the shared float boundary.
    float near=max(max(0.,interval.x-.002),max(lo.x,lo.y));
    float far=min(min(hit,interval.y+.002),min(hi.x,hi.y));
    if(near>=far || min(o.y+near*d.y,o.y+far*d.y)>(top-12.)*s+4. ||
            max(o.y+near*d.y,o.y+far*d.y)<-12.*s-4.)return false;
    // Only the eastern station sheet has live grade edits. Other regions
    // already carry the fitted root height in the instance record.
    if(!previewTree && !detached && eastern(base.xz))o.y=start.y-regionalBed(base.xz);
    o=o/s+vec3(80,12,80);
    vec2 h=(vec2(bottomRow,top)-o.y)*inv.y;
    float t=max(near/s,min(h.x,h.y));
    float end=min(far/s,max(h.x,h.y));
    if(kind>=9u && near>(kind==10u?286.:165.))return false;
    int directory=lib+int(words[lib+int(kind)]);
    vec3 stepSide=step(vec3(0),d);
    [[dont_unroll]] for(int k=0;k<548 && t<end;k++){
        vec3 p=o+d*(t+.001);
        ivec3 cell=ivec3(floor(p));
        if(any(lessThan(cell,ivec3(0))) || any(greaterThanEqual(cell,ivec3(160,224,160))))break;
        ivec3 block=cell>>3;
        uint ref=words[directory+block.x+20*(block.z+20*block.y)];
        vec3 bound=ref==0u?(vec3(block)+stepSide)*8.:vec3(cell)+stepSide;
        vec3 sides=(bound-o)*inv;
        float next=min(sides.x,min(sides.y,sides.z));
        if(ref!=0u) {
            ivec3 q=cell&7;
            uint v=words[lib+int(ref)+q.x+8*q.z+64*q.y];
            if(stage!=0u && cell.y>=22 && cell.y<26) {
                int coord=(tag&4096u)==0u?cell.x:cell.z;
                if((coord>=int((tag>>13)&255u))==((tag&2048u)==0u))v=0u;
            }
            if(v!=0u){
                vec3 n;
                float extra=0.;
                vec3 local=o+d*t-vec3(cell)-.5;
                float span=min(end,next)-t;
                bool covered;
                float tone=float((v>>(kind<8u?18u:21u))&255u)/255.;
                bool bark=kind<8u && (v&4095u)==0u;
                int tile=0;
                if(bark) {
                    tile=lib+int(words[lib+75])+33*(int(v>>12)-1);
                    v=words[tile];
                    tone=0.;
                }
                float range=length(start-eye)+t*s;
#ifdef SHARED_SURVEY
                if(previewTree)range=length((start+siteOrigin)-eye)+t*s;
#endif
                if(bark && range<70.) {
                    covered=fineHit(tile+1,4,4,local+.5,d,inv,stepSide,span,extra,n,tone);
                    tone=-tone;
                } else if(kind<8u && tone>0. && range<124.) {
                    uvec3 patchId=uvec3(cell)>>2;
                    uint key=patchId.x*73856093u^patchId.y*19349663u^patchId.z*83492791u;
                    int variant=int((key^(key>>11))&7u);
                    ivec3 sub=cell&3;
                    int index=lib+int(words[lib+76])+16448*(int(kind)*8+variant);
                    float blade;
                    if(range<13.+float(variant)) {
                        index+=4*(sub.x+32*sub.z+1024*sub.y);
                        covered=fineHit(index,8,32,local+.5,d,inv,stepSide,span,extra,n,blade);
                    } else {
                        uint mask=words[index+16384+sub.x+4*sub.z+16*sub.y];
                        n=facetNormal(mask);
                        float gap=dot(n,local);
                        float facing=dot(n,d);
                        if(gap<0.){gap=-gap;facing=-facing;}
                        if(gap>.076)extra=facing<0.?(.076-gap)/facing:span;
                        covered=mask!=0u && extra<span;
                        blade=float(mask>>13)/7.;
                    }
                    tone=blade==0.?0.:.17+.38*tone+.45*blade;
                    if(dot(n,d)>0.)n=-n;
                } else if(kind<8u) {
                    n=normalize(vec3(v&63u,(v>>6)&63u,(v>>12)&63u)-31.5);
                    uint code=v>>26;
                    float delta=(float(code)-32.)/36.-dot(n,local);
                    covered=code==0u || delta>=0.;
                    if(!covered && dot(n,d)<0.) {
                        extra=delta/dot(n,d);
                        covered=extra<span;
                    }
                } else {
                    n=normalize(vec3(v&127u,(v>>7)&127u,(v>>14)&127u)-63.5);
                    covered=(v&(1u<<29))==0u || t*s>40. || roundHit(lib,n,local,d,span,extra);
                }
                // Unedited stems and rays passing through gaps need no
                // ownership check. Use the parent address for all LODs.
                if(covered && (tag>>24)!=0u && !bark && ((v>>18)&255u)!=0u && cell.y>=22) {
                    uvec3 patchId=uvec3(cell)>>2;
                    uint h=patchId.x*73856093u^patchId.y*19349663u^patchId.z*83492791u;
                    covered=(((h^(h>>11))>>3)&3u)>=(tag>>24);
                }
                if(covered) {
                    if(occlusion)return true;
                    hit=(t+extra)*s;
                    if(detached && cell.y==bottomRow && local.y<-.497 && extra<.003 && tone<=0.) {
                        n=vec3(0,-1,0);
                        tone=-2.-clamp(freshGrain(o+d*t,false,false,hit),0.,1.);
                    } else if(stage!=0u && !detached && cell.y>=21 && cell.y<=26 && extra<.003) {
                        // Preserve the carved rim. Only a newly exposed
                        // face gets a fresh normal and end grain.
                        bool x=(tag&4096u)==0u,positive=(tag&2048u)==0u;
                        vec3 face=o+d*t;
                        float delta=(x?face.x:face.z)-float((tag>>13)&255u);
                        bool openSide=stage==4u || (positive?delta>=0.:delta<=0.);
                        bool bottom=cell.y==21 && local.y>.497 && openSide;
                        bool ceiling=cell.y==26 && local.y<-.497 && openSide;
                        bool back=cell.y>=22 && cell.y<26 && abs(delta)<.003;
                        if(bottom || ceiling || back) {
                            n=back?(x?vec3(1,0,0):vec3(0,0,1))*(positive?1.:-1.):
                                   vec3(0,bottom?1.:-1.,0);
                            tone=-2.-clamp(freshGrain(face,back,x,hit),0.,1.);
                        }
                    }
                    if(detached)n=logBasis(instance)*n;
                    else n.xz=transpose(m)*n.xz;
                    shade=TreePixel(kind,tone,float(words[instance+7]&255u)/255.,p.y/224.,n,previewTree?-instance:detached?instance:0);
                    return true;
                }
            }
        }
        t=max(t+.001,next);
    }
    return false;
}
// Riverlands indexes the full four kilometres. Existing forests retain
// their original 128 by 128 directory and byte-identical instance packet.
int forestSide(){return styleFlags>=8.?250:128;}
float forestPitch(){return styleFlags>=8.?16.:12.;}
vec2 forestOrigin(){return styleFlags>=8.?vec2(-2000):vec2(320,384);}
bool groveRay(vec3 start,vec3 ray,bool occlusion,inout float hit,out TreePixel shade) {
    int base=int(projection>>2)+256*3072,lib=base+int(words[base]);
    // LogPacket follows the same column traversal. A moving stem can
    // enter a tile with no planted trees, or lie outside their height range.
    int logs=base+1360000,heads=base+1499265;
    bool felled=styleFlags>=8. && words[logs]!=0u;
    vec2 iv=treeInverse(ray).xz;
    vec2 origin=start.xz-forestOrigin();
    vec2 a=-origin*iv,b=(float(forestSide())*forestPitch()-origin)*iv;
    vec2 lo=min(a,b),hi=max(a,b);
    float t=max(0.,max(lo.x,lo.y)),end=min(hit,min(hi.x,hi.y));
    bool found=false;
#ifdef SHARED_SURVEY
    // Include private Studio trees in both the visibility and shadow pass.
    if((reserved>>2)>0u && millCount==0u && (words[words.length()-8]&64u)!=0u) {
        int root=orchardStart();
        [[dont_unroll]] for(int i=0;i<int(words[root]);i++){
            int record=root+166+10*i;
            int offset=int(words[record+8]);
            if(treeRay(offset==0?lib:root+offset,record,true,start-siteOrigin,ray,vec2(0.,hit),occlusion,hit,shade)){
                if(occlusion)return true;
                found=true;
            }
        }
    }
#endif
    [[dont_unroll]] for(int j=0;j<84 && t<min(end,hit);j++){
        ivec2 tileId=ivec2(floor((origin+(t+.0005)*ray.xz)/forestPitch()));
        if(any(lessThan(tileId,ivec2(0))) || any(greaterThanEqual(tileId,ivec2(forestSide()))))break;
        int tile=tileId.x+forestSide()*tileId.y;
        int tileBase=base+1+4*tile;
        vec2 exitD=((vec2(tileId)+step(vec2(0),ray.xz))*forestPitch()-origin)*iv;
        float next=min(end,min(exitD.x,exitD.y));
        int count=int(words[tileBase+1]);
        vec2 y=start.y+ray.y*vec2(t,next);
        if(count>0 && (max(y.x,y.y)<treeReal(tileBase+2) || min(y.x,y.y)>treeReal(tileBase+3)))count=0;
#if defined(SCREEN_BINS) || defined(CANOPY_BINS)
        uint possible=~0u;
#ifdef SCREEN_BINS
        if(!occlusion && styleFlags>=8. && count>0 && count<=32) {
            possible=masks[screenWord(gl_GlobalInvocationID.xy/binSide,tileId)];
#ifndef GROVE_COUNTS
            if(possible==0u)count=0;
#endif
        }
#else
        if(occlusion && styleFlags>=8. && count>0 && count<=32) {
            // Project the source onto the same pair of axes as Canopy::build.
            // Clamp only after projection so distant origins stay on their ray.
            vec2 local=origin-vec2(tileId)*16.;
            float low=treeReal(tileBase+2);
            vec2 uv=vec2(local.y,start.y-low)+local.x*vec2(.317,.51)/.80;
            vec2 span=vec2(16.,treeReal(tileBase+3)-low)+16.*vec2(.317,.51)/.80;
            ivec2 slice=ivec2(clamp(8.*uv/span,vec2(0.),vec2(7.)));
            int key=base+12*1024*1024+(styleFlags>=16.?250000:0)+tile*16;
            possible=words[key+slice.x]&words[key+8+slice.y];
#ifndef GROVE_COUNTS
            if(possible==0u)count=0;
#endif
        }
#endif
#endif
        int offset=felled?int(words[heads+tile]):0;
        int added=offset==0?0:int(words[heads+offset]);
        if(count+added>0) {
            int first=base+int(words[tileBase]);
            [[dont_unroll]] for(int k=0;k<count+added;k++){
#if defined(SCREEN_BINS) || defined(CANOPY_BINS)
#ifdef GROVE_COUNTS
                if(MEASURE_RAY && k<count)work+=uvec2(1u,uint((possible&(1u<<(k&31)))==0u));
#endif
                if(k<count && (possible&(1u<<(k&31)))==0u)continue;
#endif
                int record;
                if(k<count)record=base+int(words[first+k]);
                else record=logs+int(words[heads+offset+1+k-count]);
                if(treeRay(lib,record,false,start,ray,vec2(t,next),occlusion,hit,shade)){
                    if(occlusion)return true;
                    found=true;
                }
            }
        }
        t=max(t+.001,next);
    }
    return found;
}
float forestFloor(vec3 p) {
    int base=int(projection>>2)+256*3072;
    ivec2 cell=ivec2(floor((p.xz-forestOrigin())/forestPitch()));
    if(any(lessThan(cell,ivec2(0))) || any(greaterThanEqual(cell,ivec2(forestSide()))))return 0.;
    int key=base+1+4*(cell.x+forestSide()*cell.y);
    int first=base+int(words[key]),count=int(words[key+1]);
    float shade=0.;
    for(int k=0;k<count;k++) {
        int i=base+int(words[first+k]);
        vec2 delta=treeVector(i).xz-p.xz;
        float r=treeReal(i+3)*22.;
        shade=max(shade,1.-smoothstep(0.,r*r,dot(delta,delta)));
    }
    return shade;
}
float groveLight(vec3 p) {
    if(hudOn==-2.)return 1.;
    float reach=47.;
    TreePixel ignored;
    return groveRay(p,sun,true,reach,ignored)?.14:1.;
}
float treeFade(TreePixel tree,float t) {
    return tree.kind==10u?smoothstep(210.,286.,t):tree.kind>=9u?smoothstep(126.,165.,t):smoothstep(430.,570.,t);
}
vec3 forestSurface(TreePixel tree,vec3 ray,float t,vec3 behind,float key) {
    vec3 p=eye+ray*t,n=tree.n;
    const vec3 canopy[11]=vec3[](vec3(.35,.52,.134),vec3(.64,.57,.158),vec3(.139,.362,.245),
        vec3(.439,.609,.19),vec3(.205,.401,.225),vec3(.807,.422,.102),vec3(.17,.363,.308),
        vec3(.54,.49,.18),vec3(.415,.475,.189),vec3(.33,.475,.109),vec3(.51,.468,.402));
    bool leaf=tree.tone>0. || tree.kind==8u;
    vec3 bark=tree.kind==5u?vec3(.79,.775,.644):tree.kind==2u?vec3(.58,.254,.135):vec3(.39,.244,.157);
    // Evaluate the pigment where this point used to be on the standing
    // specimen. Otherwise its grain slides over the bark during a fall.
    vec3 pigmentPoint=p;
#ifdef SHARED_SURVEY
    if(tree.moving<0) {
        int placement=-tree.moving;
        pigmentPoint=p-siteOrigin-treeVector(placement);
        vec2 r=vec2(treeReal(placement+4),treeReal(placement+5));
        pigmentPoint.xz=mat2(r,vec2(-r.y,r.x))*pigmentPoint.xz;
    }
#endif
    if(tree.moving>0) {
        int root=int(projection>>2)+256*3072+int(words[tree.moving+4]);
        vec2 rot=vec2(treeReal(root+4),treeReal(root+5));
        pigmentPoint=transpose(logBasis(tree.moving))*(p-treeVector(tree.moving));
        pigmentPoint.xz=mat2(rot.x,-rot.y,rot.y,rot.x)*pigmentPoint.xz;
        pigmentPoint+=treeVector(root);
    }
    float grain=hash(floor(pigmentPoint*13.));
    vec3 albedo=leaf?canopy[tree.kind]*(.79+.39*tree.tone+.23*tree.age):bark;
    if(tree.tone< -1.5) {
        albedo=mix(vec3(.49,.314,.17),vec3(.78,.588,.365),-tree.tone-2.);
    } else if(!leaf) {
        float furrow=noise2(vec2(dot(pigmentPoint.xz,vec2(7.3,3.4)),pigmentPoint.y*.58)+.27*noise2(pigmentPoint.xz*4.4));
        albedo*=.73+.53*furrow;
        if(tree.kind==5u)albedo*=.32+.68*smoothstep(.19,.35,noise2(vec2(dot(pigmentPoint.xz,vec2(1,3)),pigmentPoint.y*8.)));
        albedo*=1.+.62*min(0.,tree.tone);
    }else albedo*=mix(vec3(.86,.96,.84),vec3(1.08,.94,.76),tree.age);
    if(tree.kind==9u && tree.tone>.94 && tree.age>.67)
        albedo=mix(vec3(.73,.419,.59),vec3(1.,.84,.59),3.*(tree.age-.67));
    if(tree.kind==10u)albedo=mix(vec3(.266,.263,.294),vec3(.65,.44,.259),smoothstep(1290.,1460.,p.x))*(.84+.27*tree.tone);
    float filtered=leaf?smoothstep(19.,96.,t):0.;
    albedo*=1.+.27*(grain-.5)*(1.-filtered);
#ifdef SHARED_SURVEY
    if(tree.moving<0 && (words[words.length()-8]&15u)==1u)albedo=leaf?canopy[tree.kind]:bark;
#endif
    float side=dot(sun,n);

    float ao=mix(.55,1.,smoothstep(0.,.65,tree.high));
    vec3 fill=vec3(.5,.624,.79)*(.87+.31*n.y)*ao+vec3(.116,.095,.067)*(1.-.25*n.y);
    // Thin foliage admits some light through the back. Soften the
    // difference between adjacent sunlit facets without brightening bark.
    float light=leaf?.22+.78*max(side,0.)+.27*max(-side,0.):max(side,0.);
    light=mix(light,.55,filtered*.53);
    vec3 lit=albedo*(fill+vec3(1.31,1.16,.87)*key*light);
    if(leaf && tree.kind!=10u){
        float rim=1.-clamp(dot(n,-ray),0.,1.);
        lit+=albedo*(vec3(.086,.136,.173)*n.y+vec3(.34,.237,.092)*rim*rim*(.4+.6*key));
    }
    if(tree.kind>=8u)lit*=.53+.47*smoothstep(.045,.34,tree.high);
    vec3 colour=displayRange(lit);
    float haze=1.-exp(-.00164*t);
    return mix(mix(colour,mist,haze),behind,treeFade(tree,t));
}
