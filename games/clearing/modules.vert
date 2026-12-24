#version 450
#extension GL_GOOGLE_include_directive : require
#include "modules.glsl"
layout(location=0) in vec3 position;
layout(location=1) in vec3 n;
layout(location=2) in uint color;
layout(location=0) flat out vec3 faceNormal;
layout(location=1) flat out uint tag;
layout(location=2) flat out float planeDistance;
void main(){
    Instance m=parts[gl_InstanceIndex];
    mat3 axes=mat3(m.x.xyz,m.y.xyz,m.z.xyz);
    vec3 p=axes*position+(m.origin.xyz-eye);
    vec3 right=normalize(cross(vec3(0,1,0),forward));
    gl_Position=vec4(dot(p,right)*475./512.,dot(p,cross(right,forward))*475./288.,.0001,dot(p,forward));
    faceNormal=axes*n;
    faceNormal.xy=unpackSnorm2x16(packSnorm2x16(faceNormal.xy));
    planeDistance=dot(faceNormal,p);
    tag=color;
    if((color>>24)==20u){
        const vec3 tint[5]=vec3[](vec3(.45,.92,.95),vec3(.39,.68,.66),vec3(1.,1.,1.),
                                 vec3(.8,.78,.72),vec3(.54,.88,.66));
        vec3 base=vec3((color>>16)&255u,(color>>8)&255u,color&255u);
        uvec3 c=uvec3(base*tint[clamp(int(m.origin.w),0,4)]);
        tag=0x14000000u|(c.r<<16)|(c.g<<8)|c.b;
    }
}
