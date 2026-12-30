// Dry Fork is a projection of the 32 measured four-metre sections.
// One control word, then stage, velocity and two presentation heights.
int forkBase(){return highBase()+148486;}
bool forkView(vec2 p) {
    return populated==2u && p.x>=750. && p.x<945. && p.y>=840. && p.y<1130.;
}
float forkStage(vec2 p) {
    if(populated!=2u || p.x<820. || p.x>=904. || p.y<928. || p.y>=1056.)return -1000.;
    return uintBitsToFloat(words[forkBase()+1+4*int((p.y-928.)*.25)]);
}
vec3 forkSurface(vec3 ray,float hit,vec3 behind) {
    if(populated!=2u || inspectMode!=0.)return behind;
    int start=forkBase();
    uint controls=words[start];
    if(controls==0u)return behind;
    // Only intersect rows actually crossed inside the wet elevation band.
    vec3 inv=1./mix(ray,vec3(.000001),lessThan(abs(ray),vec3(.000001)));
    vec3 a=(vec3(820,94,928)-eye)*inv,b=(vec3(904,101,1056)-eye)*inv;
    vec3 low=min(a,b),high=max(a,b);
    float t=hit<0.?1950.:hit;
    float enter=max(0.,max(max(low.x,low.y),low.z));
    float leave=min(t,min(min(high.x,high.y),high.z));
    if(leave<=enter)return behind;
    float depth=0.,speed=0.;
    bool gate=(controls&1u)!=0u,branch=(controls&2u)!=0u;
    vec3 colour=behind;
    // Mark the actual hydraulic closure and side intake at their common
    // interface. The narrow timber and grate indicate boundary conditions.
    if(gate || branch) {
        float r=(992.-eye.z)*inv.z;
        vec3 p=eye+r*ray;
        bool intake=branch && p.x>=860. && p.x<=864.;
        if(r>0. && r<t && p.x>=842. && p.x<882. && p.y>=96. && p.y<=99.35 &&
           (intake || gate) && p.y>=regionalBed(p.xz)) {
            vec2 uv=vec2(p.x,p.y-96.);
            float slat=fract(uv.y*3.);
            bool band=abs(fract(uv.x*.25)-.5)<.032 || p.y>99.15;
            colour=band?vec3(.19,.182,.162):vec3(.54,.32,.136)*(.76+.4*slat);
            if(slat<.04 || p.y>99.31)colour*=.56;
            if(intake)colour=p.y>98.9 || abs(p.x-862.)>1.88?vec3(.17,.84,.76):
                mix(vec3(.045,.105,.12),vec3(.23,.45,.48),step(.67,fract(uv.x*4.)));
            t=r;
        }
        float cap=(99.35-eye.y)*inv.y;
        p=eye+cap*ray;
        intake=branch && p.x>=860. && p.x<=864.;
        if(cap>0. && cap<t && abs(p.z-992.)<.21 && p.x>=842. && p.x<882. &&
           (intake || gate) && p.y>=regionalBed(p.xz)) {
            t=cap;
            colour=intake?vec3(.17,.84,.76):vec3(.77,.51,.23);
        }
    }
    if((controls&4u)==0u)return colour;
    vec2 z=eye.z+vec2(enter,leave)*ray.z;
    int first=clamp(int((min(z.x,z.y)-928.)*.25),0,31);
    int last=clamp(int((max(z.x,z.y)-928.)*.25),0,31);
    [[dont_unroll]] for(int row=first;row<=last;++row) {
        int k=start+1+row*4;
        if(uintBitsToFloat(words[k])<0.)continue;
        float level=uintBitsToFloat(words[k+2]);
        float slope=(uintBitsToFloat(words[k+3])-level)*.25;
        float bank=928.+4.*float(row);
        float cosine=ray.y-slope*ray.z;
        if(abs(cosine)<.000001)continue;
        float r=(level-eye.y+slope*(eye.z-bank))/cosine;
        vec3 p=eye+r*ray;
        if(r>0. && r<t && p.z>=bank && p.z<bank+4. && p.x>=820. && p.x<904.) {
            float h=p.y-regionalBed(p.xz);
            if(h>0.) {
                t=r;depth=h;
                speed=uintBitsToFloat(words[k+1]);
                float v=(p.z-bank)*.25-.5;
                int other=v<0.?row-1:row+1;
                if(other>=0 && other<32 && !(gate && max(row,other)==16))
                    speed=mix(speed,uintBitsToFloat(words[start+2+other*4]),abs(v));
            }
        }
    }
    if(depth<=0.)return eye.y<forkStage(eye.xz)?mix(colour,vec3(.04,.25,.28),.62):colour;
    vec3 p=eye+t*ray;
    // Movement follows the signed section velocity. Use a short repeating
    // phase to avoid distant texture jumps as a pulse slows or reverses.
    float magnitude=smoothstep(.02,2.2,abs(speed));
    float phase=fract(probe.x*.5);
    vec2 uv=p.xz*vec2(2.2,.78);
    vec2 move=vec2(0.,2.*speed*.78);
    float ripple=mix(noise2(uv-phase*move),noise2(uv-fract(phase+.5)*move),abs(phase*2.-1.));
    float foam=smoothstep(.73,.97,ripple)*magnitude;
    vec3 water=mix(vec3(.16,.57,.57),vec3(.045,.265,.35),smoothstep(.04,1.4,depth));
    water=mix(water,vec3(.53,.75,.84),.12+.49*pow(1.-abs(ray.y),3.));
    water=mix(water,vec3(.85,.96,.98),.14*foam);
    water+=.115*(ripple-.5);
    water=mix(colour,water,(.29+.71*smoothstep(.015,.47,depth))*smoothstep(0.,.034,depth));
    return mix(water,mist,1.-exp(-.00087*t));
}
