#version 450
// 0 and 3 fetch expanded data, 1, 2 and 6 decode directed rectangles,
// 4 and 5 derive horizontal positions on the same regular grid.
layout(constant_id=0) const uint mode=0;
layout(std430,binding=0) readonly buffer Geometry { uint words[]; };
layout(push_constant) uniform Camera { vec4 right; vec4 down; vec4 ahead; vec4 origin; };
layout(location=0) out vec3 normal;
layout(location=1) out vec3 tint;
layout(location=2) flat out uint label;
void main() {
    uint i=uint(gl_VertexIndex);
    vec3 p;
    uint code;
    if(mode==1 || mode==2 || mode==6) {
        uint q=mode==1?i/4:mode==6?i/6:uint(gl_InstanceIndex);
        if(mode==6){
            const uint corner[6]=uint[6](0,1,2,2,1,3);
            i=corner[i%6];
        }
        uint a=words[2*q];
        int b=int(words[2*q+1]);
        ivec3 cell=ivec3(bitfieldExtract(b,0,10),bitfieldExtract(b,10,10),bitfieldExtract(b,20,10))*8;
        uint d=(a>>15)&7u;
        uint j=d/2;
        uint u=(i&1u)^(1u-(d&1u)), v=(i>>1)&1u;
        cell[j]+=int(((a>>12)&7u)+(d&1u));
        cell[(j+1)%3]+=int((a&7u)+u*(1u+((a>>6)&7u)));
        cell[(j+2)%3]+=int(((a>>3)&7u)+v*(1u+((a>>9)&7u)));
        p=vec3(cell);
        code=(a>>15);
    } else if(mode>=4) {
        p=vec3(float(i%129u),uintBitsToFloat(words[2*i]),float(i/129u));
        code=words[2*i+1];
    } else {
        p=uintBitsToFloat(uvec3(words[4*i],words[4*i+1],words[4*i+2]));
        code=words[4*i+3];
    }
    if(mode<3 || mode==6) {
        uint d=code&7u,id=code>>3;
        normal=vec3(0.);
        normal[d/2]=d%2==0?-1.:1.;
        tint=mix(vec3(.19,.26,.33),vec3(.98,.69,.35),fract(float(id)*.38197));
    } else {
        normal=unpackSnorm4x8(code).xyz;
        uint m=code>>24;
        tint=m==1?vec3(.46,.70,.27):m==2?vec3(.91,.75,.48):m==4?vec3(.82,.43,.29):vec3(.54,.57,.65);
    }
    label=code;
    vec3 delta=p-origin.xyz;
    gl_Position=vec4(dot(delta,right.xyz),dot(delta,down.xyz),.5+dot(delta,ahead.xyz),1.);
}
