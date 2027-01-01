// Binding 3 contains a packed LightField after the construction samples.
// Tile offsets reference a stable subsequence of the full light list.
layout(std430,binding=6) buffer LightCounters {
    uint unused[5];
    uint visits,shadows,hits;
};

vec3 localLighting(vec3 p,vec3 n,bool smoke,bool sampleWork,out vec4 hearth,out vec3 halo){
    hearth=vec4(0);
    halo=vec3(0);
    bool allLights=lightInfo.y==1u;
    uint first=0u,last=lightInfo.x;
    if(!allLights){
        ivec2 tile=ivec2(floor(p.xz*.25))-lightLayout.xy;
        if(any(lessThan(tile,ivec2(0)))||any(greaterThanEqual(tile,lightLayout.zw)))return vec3(0);
        int at=tile.y*lightLayout.z+tile.x;
        first=listing[at];
        last=listing[at+1];
    }
    vec3 sum=vec3(0);
    uint rays=0u,litCount=0u;
    for(uint i=first;i<last;++i){
        PointLight source=sources[allLights?i:listing[lightInfo.z+i]];
        vec3 delta=source.centre-p;
        float d2=dot(delta,delta);
        float r2=source.radius*source.radius;
        if(source.rgb.r<=0. || d2>=r2)continue;
        bool flame=(source.id&1u)!=0u;
        if(!smoke && d2<4.){
            if(flame)hearth=vec4(source.centre,source.rgb.r/6.8);
            else {
                vec3 v=source.centre-eye;
                vec3 ray=normalize(p-eye);
                float t=dot(v,ray);
                if(t>0. && t<length(p-eye)+.22)
                    halo=vec3(.68,.34,.10)*exp(-length(v-t*ray)*5.);
            }
        }
        if(lightInfo.y==2u || d2<=1e-8)continue;
        float cosine=smoke?1.:dot(n,delta)*inversesqrt(d2);
        if(cosine<=0.)continue;
        float distanceM=sqrt(d2);
        ++rays;
        if(trace(p,delta/distanceM,distanceM,true).color!=0u)continue;
        ++litCount;
        float edge=1.-d2/r2;
        float power=cosine*edge*edge/(.3+d2);
        if(flame)power*=1.+.085*sin(time*17.+float(source.id)*1.73)+.035*sin(time*33.);
        sum+=source.rgb*power;
    }
    if(sampleWork){
        atomicAdd(visits,last-first);
        atomicAdd(shadows,rays);
        atomicAdd(hits,litCount);
    }
    return sum;
}
