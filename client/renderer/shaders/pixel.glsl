#ifdef TERRAIN_REPLAY
layout(std430,binding=0) buffer Pixels {uint pixels[];};
#else
layout(std430,binding=0) writeonly buffer Pixels {uint pixels[];};
#endif
// Zero marks transparent HUD pixels. Only nonempty 64-pixel spans are published.
layout(std430,binding=4) readonly buffer Hud {uint hud[];};
void overlayPixel(uint pixel,uint value){
    if(hud[0]!=0u){
        uint offset=hud[1u+(pixel>>6)];
        if(offset!=0u){
            uint ink=hud[offset+(pixel&63u)]&0xffffffu;
            if(ink!=0u)value=ink|0xff000000u;
        }
    }
    pixels[pixel]=value;
}
void outputPixel(uint pixel,vec3 rgb){
    overlayPixel(pixel,packUnorm4x8(vec4(rgb.bgr,1)));
}
