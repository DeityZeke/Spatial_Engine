// Dry Fork is a projection of the 32 measured four-metre sections.
// One control word, then stage, velocity and two presentation heights.
int forkBase(){return highBase()+148486;}
int deltaBase(){return forkBase()+129;}
// Coordinate ownership matches the measured bed. The mouth of the side
// channel replaces part of the main section, including in section views.
int deltaIndex(vec2 p) {
    if(p.x>=876. && p.x<940. && p.y>=984. && p.y<992.)return int((p.x-876.)*.25);
    if(p.x>=940. && p.x<1000. && p.y>=968. && p.y<1008.)return p.x<968.?16:17;
    return -1;
}
bool forkView(vec2 p) {
    return (populated>=2u && p.x>=750. && p.x<945. && p.y>=840. && p.y<1130.) ||
           (populated==3u && p.x>=870. && p.x<1024. && p.y>=900. && p.y<1024.);
}
float forkStage(vec2 p) {
    if(populated==3u) {
        int i=deltaIndex(p);
        if(i>=0)return uintBitsToFloat(words[deltaBase()+1+4*i]);
    }
    if(populated<2u || p.x<820. || p.x>=904. || p.y<928. || p.y>=1056.)return -1000.;
    return uintBitsToFloat(words[forkBase()+1+4*int((p.y-928.)*.25)]);
}
vec3 forkSurface(vec3 ray,float hit,vec3 behind) {
    if(populated<2u || inspectMode!=0.)return behind;
    int start=forkBase();
    uint controls=words[start];
    bool connected=populated==3u;
    if(!connected && controls==0u)return behind;
    // Only intersect rows actually crossed inside the wet elevation band.
    vec3 inv=1./mix(ray,vec3(.000001),lessThan(abs(ray),vec3(.000001)));
    vec3 a=(vec3(820,94,928)-eye)*inv,b=(vec3(connected?1000.:904.,101,1056)-eye)*inv;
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
    if(gate || (!connected && branch)) {
        float r=(992.-eye.z)*inv.z;
        vec3 p=eye+r*ray;
        bool intake=!connected && branch && p.x>=860. && p.x<=864.;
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
        intake=!connected && branch && p.x>=860. && p.x<=864.;
        if(cap>0. && cap<t && abs(p.z-992.)<.21 && p.x>=842. && p.x<882. &&
           (intake || gate) && p.y>=regionalBed(p.xz)) {
            t=cap;
            colour=intake?vec3(.17,.84,.76):vec3(.77,.51,.23);
        }
    }
    if(connected && !branch) {
        // Closed side intake at the measured transverse face.
        float r=(876.-eye.x)*inv.x;
        vec3 p=eye+r*ray;
        if(r>0. && r<t && p.z>=984. && p.z<992. && p.y<=99.35 && p.y>=regionalBed(p.xz)) {
            float slat=fract((p.y-96.)*3.);
            bool brace=abs(abs(p.z-988.)-1.7)<.11 || p.y>99.15;
            colour=brace?vec3(.11,.27,.26):vec3(.48,.31,.157)*(.79+.35*slat);
            if(slat<.04 || p.y>99.31)colour*=.56;
            t=r;
        }
    }
    bool lateral=false;
    float spilling=0.;
    vec2 z=eye.z+vec2(enter,leave)*ray.z;
    int first=clamp(int((min(z.x,z.y)-928.)*.25),0,31);
    int last=(controls&4u)!=0u?clamp(int((max(z.x,z.y)-928.)*.25),0,31):-1;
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
            if(connected && deltaIndex(p.xz)>=0)continue;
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
    if(connected && (words[deltaBase()]&4u)!=0u) {
        // Intersect the moving channel along X and each settled body with
        // its own horizontal plane. The terrain clips the wet footprint.
        vec2 x=eye.x+vec2(enter,leave)*ray.x;
        int firstDelta=clamp(int(floor((min(x.x,x.y)-876.)*.25)),0,16);
        int lastDelta=clamp(int(floor((max(x.x,x.y)-876.)*.25)),0,17);
        if(max(x.x,x.y)>=940.)lastDelta=17;
        [[dont_unroll]] for(int i=firstDelta;i<=lastDelta;++i) {
            int k=deltaBase()+1+4*i;
            float stage=uintBitsToFloat(words[k]);
            if(stage<0.)continue;
            float level=i<16?uintBitsToFloat(words[k+2]):stage;
            float slope=i<16?(uintBitsToFloat(words[k+3])-level)*.25:0.;
            float c=ray.y-slope*ray.x;
            if(abs(c)<.000001)continue;
            float r=(level-eye.y+slope*(eye.x-(876.+4.*i)))/c;
            vec3 p=eye+r*ray;
            if(r<=0. || r>=t || deltaIndex(p.xz)!=i)continue;
            float h=p.y-regionalBed(p.xz);
            if(h<=0.)continue;
            t=r;
            depth=h;
            lateral=true;
            speed=uintBitsToFloat(words[k+1]);
            if(i>=16) {
                // The pools do not own a velocity field. Animate only
                // near flowing apertures, using their accepted rates.
                float atCrest=1.-smoothstep(.5,5.,length(p.xz-vec2(968,988)));
                float atMouth=1.-smoothstep(.5,6.,length(p.xz-vec2(940,988)));
                speed=atCrest*uintBitsToFloat(words[deltaBase()+71])+
                      atMouth*uintBitsToFloat(words[deltaBase()+67]);
                speed=clamp(speed,-2.5,2.5);
            }
        }
        // Close the visible step between unlike free surfaces with a wet
        // face only when the physical interface actually carries water.
        [[dont_unroll]] for(int i=branch?15:16;i<18;++i) {
            int k=deltaBase()+1+4*i;
            float q=uintBitsToFloat(words[i==15?deltaBase()+72:k+2]);
            if(abs(q)<.0001)continue;
            float r=((i==15?876.:i==16?940.:968.)-eye.x)*inv.x;
            vec3 p=eye+r*ray;
            if(r<=0. || r>=t || p.z<984. || p.z>=992.)continue;
            float left=uintBitsToFloat(words[k-4]),right=uintBitsToFloat(words[k]);
            if(i==15) {
                // The entrance spans two main rows. Use the same surface
                // as the sloping main ribbon at the junction.
                int row=p.z<988.?14:15;
                int a=start+1+4*row;
                left=uintBitsToFloat(words[a]);
                if(left>0.)left=mix(uintBitsToFloat(words[a+2]),uintBitsToFloat(words[a+3]),fract(p.z*.25));
                right=uintBitsToFloat(words[deltaBase()+1]);
            }
            float h=p.y-regionalBed(p.xz);
            if(p.y<min(left,right) || p.y>=max(left,right) || h<=0.)continue;
            t=r;depth=h;lateral=true;
            speed=clamp(q,-2.5,2.5);
            spilling=smoothstep(.01,1.,abs(q));
        }
    }
    if(depth<=0.)return eye.y<forkStage(eye.xz)?mix(colour,vec3(.04,.25,.28),.62):colour;
    vec3 p=eye+t*ray;
    // Movement follows the signed section velocity. Use a short repeating
    // phase to avoid distant texture jumps as a pulse slows or reverses.
    float magnitude=smoothstep(.02,2.2,abs(speed));
    float phase=fract(probe.x*.5);
    vec2 uv=(lateral?p.zx:p.xz)*vec2(2.2,.78);
    vec2 move=vec2(0.,2.*speed*.78);
    float ripple=mix(noise2(uv-phase*move),noise2(uv-fract(phase+.5)*move),abs(phase*2.-1.));
    float foam=smoothstep(.73,.97,ripple)*magnitude;
    vec3 water=mix(vec3(.16,.57,.57),vec3(.045,.265,.35),smoothstep(.04,1.4,depth));
    water=mix(water,vec3(.53,.75,.84),.12+.49*pow(1.-abs(ray.y),3.));
    water=mix(water,vec3(.85,.96,.98),.14*foam);
    if(lateral) {
        float flicker=noise2(p.xz*vec2(8.,13.)+ripple);
        water+=.043*(flicker-.5);
        if(spilling>0.)water=mix(water,vec3(.78,.97,.95),(.45+.5*flicker)*spilling);
    }
    water+=.115*(ripple-.5);
    water=mix(colour,water,(.29+.71*smoothstep(.015,.47,depth))*smoothstep(0.,.034,depth));
    return mix(water,mist,1.-exp(-.00087*t));
}
