#define STRATA_BASIN_CUTS
#include "chart.glsl"
// The district carries material beds and two cell-derived shoulder
// profiles, packed once alongside the physical station heights.
int header(){return int(abs(district));}
float datum(int k){return uintBitsToFloat(words[header()+k]);}
#include "chisel.glsl"
int bedRock(float y) {
    int h=header(),m=0;
    for(int i=0;i<int(words[h+2]);++i){
        if(y<datum(4+2*i))break;
        m=int(words[h+5+2*i]);
    }
    return m;
}
vec3 boreOrigin(){return vec3(datum(104),datum(105),datum(106));}
bool inBore(vec3 p){
    vec3 v=p-boreOrigin();
    if(v.y<0. || abs(v.x)>datum(107) || abs(v.z)>datum(56))return false;
    int offset=abs(v.x)<datum(108)?80:56;
    if(offset==80) {
        v.z-=datum(109);
        v.y-=datum(110)+datum(111)*v.z;
        if(district>0. || v.y<0. || abs(v.z)>datum(80))return false;
    }
    int count=int(words[header()+offset+1]);
    for(int i=0;i<count;++i)
        if(v.y>=datum(offset+3+2*i)+datum(offset+2+2*i)*abs(v.z))return false;
    return true;
}
bool removedFace(vec3 o,vec3 d,float t,bool entering) {
    return inBore(o+d*t) || chiseledContact(o,d,t,entering);
}
ivec3 shapeGrid(bool basin){
    if(basin)return ivec3(header()+128,int(words[header()]),int(words[header()+1]));
    return ivec3(int(chartStart),int(cols),int(rows));
}

int strataSample(vec3 o,vec3 d,float t) {
    vec3 p=o+d*t;
    bool basin=basinAt(p.xz);
    if(basin && (inBore(p) || (t==0.?chiseled(p):chiseledAlong(o,d,t,0.))))return 0;
    ivec3 grid=shapeGrid(basin);
    ivec2 k=chartIndex(p.xz,grid);
    int row=9*grid.y,a=grid.x+9*k.x+row*k.y;
    int stride=mirrored(a)?-9:9,first=a+(stride<0?9:0);
    vec2 origin=station(first),opp=station(first+row+stride);
    vec2 uv=cellUV(p.xz,origin,opp,vec2(station(first+stride).x-origin.x,opp.x-station(first+row).x));
    vec3 h=levels(first)*(1.-max(uv.x,uv.y))+levels(first+row+stride)*min(uv.x,uv.y)
          +levels(first+(uv.x<=uv.y?row:stride))*abs(uv.x-uv.y);
    if(composedFloor(a))h=vec3(lowerFloor(a)?min(h.y,h.z):max(h.y,h.z));
    if(p.y<h.x || (p.y>=h.y && p.y<h.z))return basin?bedRock(p.y):faceCode(a,p.y<h.x?0:2);
    return 0;
}
int strataSample(vec3 p) {return strataSample(p,vec3(0.),0.);}
struct BoreClip {vec2 range;vec3 front;vec3 back;};
void planeCut(inout BoreClip c,vec3 o,vec3 d,vec3 n,float bound) {
    float rate=dot(n,d),delta=bound-dot(n,o);
    if(abs(rate)<1.e-9) {if(delta<0.)c.range.x=1.e20;return;}
    float t=delta/rate;
    if(rate<0. && t>c.range.x) {c.range.x=t;c.front=-n;}
    if(rate>0. && t<c.range.y) {c.range.y=t;c.back=-n;}
}
// Analytic clipping of the two mouths and, after a cut, the connecting
// wedge. Only expose faces that separate rock from void.
StrataHit passageHit(vec3 o,vec3 d,float limit,StrataHit hit) {
    vec3 v=o-boreOrigin();
    vec3 inv=1./mix(d,vec3(1.e-12),lessThan(abs(d),vec3(1.e-12)));
    vec3 a=(vec3(-datum(107),0,-datum(56))-v)*inv,b=(vec3(datum(107),datum(59),datum(56))-v)*inv;
    vec3 lo=min(a,b),hi=max(a,b);
    if(max(max(lo.x,lo.z),max(0.,lo.y))>min(min(hi.x,hi.z),min(limit,hi.y)))return hit;
    [[dont_unroll]] for(int part=0;part<(district<0.?3:2);++part) {
        int offset=part==2?80:56;
        float left=part==0?-datum(107):part==1?datum(108):-datum(108);
        float right=part==0?-datum(108):part==1?datum(107):datum(108);
        BoreClip c=BoreClip(vec2(-1.e18,1.e18),vec3(0),vec3(0));
        planeCut(c,v,d,vec3(-1,0,0),-left);planeCut(c,v,d,vec3(1,0,0),right);
        vec3 local=v;
        float sill=0.,grade=0.;
        if(part==2){local.z-=datum(109);sill=datum(110);grade=datum(111);}
        planeCut(c,local,d,vec3(0,-1,grade),-sill);
        [[dont_unroll]] for(int side=-1;side<=1;side+=2){
            planeCut(c,local,d,vec3(0,0,side),datum(offset));
            for(int j=0;j<int(words[header()+offset+1]);++j)
                planeCut(c,local,d,vec3(0,1,-grade-side*datum(offset+2+j*2)),sill+datum(offset+3+j*2));
        }
        if(c.range.x>=c.range.y)continue;
        [[dont_unroll]] for(int j=0;j<2;++j) {
            float t=c.range[j];
            if(t<.0002 || t>limit || (hit.t>=0. && t>=hit.t))continue;
            vec3 p=o+t*d,n=normalize(j==0?c.front:c.back);
            if(strataSample(p-n*.001)!=0)
                hit=StrataHit(t,header()+128,4,vec2(0),n);
        }
    }
    return hit;
}

StrataHit strataTrace(vec3 o,vec3 d,float limit){
    StrataHit best=StrataHit(-1.,0,0,vec2(0),vec3(0));
    if(chartStart<=0.)return best;
    // Inside the protected central rock all exposed faces are from
    // the subtraction. No chart triangle can cut this ray before its
    // first exit. The portals still need the full regional comparison.
    bool firstBore=district!=0. && airTime!=-4. && abs(o.x+96.)<12. && inBore(o);
    if(firstBore) {
        best=passageHit(o,d,limit,best);
        // Only a confirmed face bounds the ray. A grazing miss may
        // leave the gallery vertically within this same X interval.
        if(best.t>=0.) {
            limit=best.t;
            if(abs(o.x+96.+d.x*limit)<12.)return best;
        }
    }
    bool crossedVoid=false;
    [[dont_unroll]] for(int i=rows==0.?1:0;i<(district==0.?1:2);++i){
        StrataHit q=traceRegion(o,d,limit,i==1,crossedVoid);
        if(q.t>=0. && q.t<limit){best=q;limit=q.t;}
    }
    if(district!=0. && !firstBore)best=passageHit(o,d,limit,best);
    // From air, the ray can only reach a carved wall if it starts in
    // a tool or crosses an original face that the subtraction removed.
    // Skip even the block tests for rays that only see intact rock.
#ifdef STRATA_SCAN_ALL_CUTS
    if(district!=0.)best=chiselHit(o,d,limit,best);
#else
    if(district!=0. && (crossedVoid || chiseled(o)))best=chiselHit(o,d,limit,best);
#endif
    return best;
}

#ifndef STRATA_TRACE_ONLY
vec3 strataShade(StrataHit hit,vec3 d) {
    int i=hit.root,j=hit.part,m=faceCode(i,j==3?0:j);
    float t=hit.t;
    vec3 n=hit.n,p=eye+d*t;
    bool basin=district!=0. && i>=header()+128;
    if(flatLight==0. && j<3 && (words[i+5]&(j==0?256u:512u))!=0u) {
        int row=9*shapeGrid(basin).y;
        vec2 uv=hit.uv;
        int stride=mirrored(i)?-9:9,first=i+(stride<0?9:0);
        int mid=first+(uv.x<=uv.y?row:stride),last=first+row+stride;
        vec3 weights=vec3(1.-max(uv.x,uv.y),abs(uv.x-uv.y),min(uv.x,uv.y));
        ivec3 fan=ivec3(j);
        if(composedFloor(i)) {
            vec3 a=levels(first),b=levels(mid),c=levels(last);
            vec3 delta=vec3(a.y-a.z,b.y-b.z,c.y-c.z);
            fan=3*ivec3(lessThan(delta*dot(delta,weights),vec3(0.)));
        }
        n=normalize(cornerNormal(first,fan.x,n,m)*weights.x+
            cornerNormal(last,fan.z,n,m)*weights.z+cornerNormal(mid,fan.y,n,m)*weights.y);
    }
    if(basin)m=bedRock(p.y-.0001*hit.n.y);
    // Intersect the tool with the actual face. Convert the coordinate
    // gaps to distances along that plane. An axis normal to the face
    // cannot draw a border, even on a flush wall of an earlier cut.
    if(basin && hudOn!=0. && inspectMode==0. && wetArea.w<0.) {
        float side=-wetArea.w;
        vec3 q=fma(d,vec3(t),eye-wetArea.xyz),gap=min(q,side-q);
        bool wedge=probe.z<0.;
        if(all(greaterThanEqual(gap,vec3(-.00004))) && (!wedge || q.y>=q.z-.00004)) {
            vec3 rate=sqrt(max(vec3(0.),1.-hit.n*hit.n));
            vec3 edge=mix(vec3(side),gap/max(rate,vec3(.001)),greaterThan(rate,vec3(.001)));
            if(wedge) {
                // In local YZ the tool only has three sides. Its base at
                // Y=0 and far Z side each touch the cut along one line.
                float dotN=hit.n.y-hit.n.z;
                float slope=sqrt(max(0.,2.-dotN*dotN));
                edge.y=rate.y>.001?(side-q.y)/rate.y:side;
                edge.z=rate.z>.001?q.z/rate.z:side;
                if(slope>.001)edge.x=min(edge.x,(q.y-q.z)/slope);
            }
            float width=min(.075*side,max(.00008,t*.0017));
            if(min(edge.x,min(edge.y,edge.z))<width)return vec3(.55,1.,.82);
        }
    }
    // Preview only on the actual web face under the survey tool. The
    // local dry view can borrow the two unused wet-area components.
    if(basin && j==4 && district>0. && probe.z==0. && wetArea.y==1. && inspectMode==0.
       && abs(abs(p.x-datum(104))-datum(108))<.001) {
        float z=p.z-datum(106)-wetArea.x;
        float y=p.y-datum(105)-datum(110)-datum(111)*z;
        float edge=min(y,datum(80)-abs(z));
        for(int k=0;k<int(words[header()+81]);++k){
            float slope=datum(82+2*k);
            edge=min(edge,(datum(83+2*k)+slope*abs(z)-y)*inversesqrt(1.+slope*slope));
        }
        float line=max(.009,t*.0018);
        if(abs(edge)<line)return vec3(.59,1.,.84);
    }
    vec2 uv=vec2(p.x+.58*p.z,p.y+.19*p.z);
    float detail=1.-smoothstep(18.,120.,t);
    float lintel=p.y+.43*noise2(p.xz*.123)+.11*noise2(uv*.49);
    float bed=noise2(vec2(dot(p.xz,vec2(.07,.04)),lintel*2.2));
    float band=1.-smoothstep(.018,.064+.002*t,abs(fract(lintel*.83)-.50));
    float footprint=t/974./max(.25,abs(dot(d,n)));
    vec2 faceUV=abs(n.y)>.76?p.xz:vec2(p.x+.57*p.z,p.y-.32*p.z);
    float grains=.28*grain(faceUV,.031,footprint)+.22*grain(faceUV,.11,footprint)+.17*grain(faceUV,.37,footprint);
    vec3 albedo=pigment(m);
    albedo*=1.+.32*(bed-.5)-.21*band*detail+.31*(noise2(p.xz*.39)-.5)+grains;
    if(m==7)albedo*=vec3(1.10,.91,.79);
    if(m==6)albedo*=vec3(1.01,1.04,1.12);
    if(m==8)albedo*=vec3(.73,.84,.97);
    // Fine alluvium on flatter ground, with exposed edges and veins.
    float dust=smoothstep(.70,.97,n.y)*(.45+.27*noise2(.69*p.xz)+.18*grains);
    if(m==1 || m==2 || m==3)albedo=mix(albedo,vec3(.81,.623,.398)*(1.+grains),dust);
    if(inspectMode==1.)return albedo;
    if(inspectMode==2.)return n*.5+.5;
    if(inspectMode==3.)return mix(pigment(m)*.43,pigment(m),max(n.y,0.));
    // Stay close to small carved walls, including the original slope
    // at the lip of a recess. Elsewhere keep the previous shadow bias.
    bool fine=j==5 || (basin && words[header()+112]!=0u &&
        cutContains(p,cutVector(header()+114)-.01,cutVector(header()+117)+.01));
    vec3 origin=p+(fine?.00035:.006)*hit.n;
    float skyLight=0.,sunlight=0.;
    // Trace against the physical faces for both sun and sky. A point
    // under the lintel sees a different hemisphere than the crest.
    vec3 toward=beacon.xyz-p;
    float dist=length(toward);
    bool placed=dist<beacon.w && dist>.01 && dot(n,toward)>0.;
    float visible=0.;
    // Negative times select ablations in the dry lighting study only.
    int rays=airTime==-1.?0:airTime==-2.?1:(placed?5:4);
    [[dont_unroll]] for(int ray=0;ray<rays;++ray) {
        vec3 dir=ray==0?sun:normalize((ray==1?vec3(.07,1,.13):ray==2?
                    vec3(.43,.5,-.63):vec3(-.53,.4,.58))+.65*n);
        float reach=ray==0?50.:12.;
        if(ray==4){dir=toward/dist;reach=dist-.01;}
        float block=dot(dir,hit.n)<=0.?0.:strataTrace(origin,dir,reach).t;
        if(ray==4)visible=block<0.?1.:0.;
        else if(ray==0)sunlight=block<0.?max(dot(n,sun),0.):0.;
        else skyLight+=block<0.?.333:.22*smoothstep(0.,reach,block);
    }
    float ao=.48+.52*skyLight;
    if(inspectMode==4.)return vec3(skyLight);
    if(inspectMode==5.)return vec3(sunlight);
    if(inspectMode==6.)return vec3(.03,.79,.56);
    if(inspectMode==7.)return vec3(smoothstep(0.,35.,t));
    if(inspectMode==8.)return vec3(.16,.78,.88);
    if(inspectMode==9.)return pigment(m);
    vec3 light=vec3(.35,.25,.21)*(1.-.46*n.y)+vec3(.31,.48,.68)*skyLight+
        vec3(.93,.76,.55)*sunlight;
    if(lamp>0.)light+=vec3(1.,.87,.62)*lamp*6.*max(0.,dot(n,-d))/(2.+t*t);
    if(visible>0.)
        light+=vec3(10.,5.4,2.3)*dot(n,toward/dist)*pow(1.-dist*dist/(beacon.w*beacon.w),2.)/(.3+dist*dist);
    return mix(displayRange(albedo*light*ao),mist,1.-exp(-.00087*t));
}
#endif
