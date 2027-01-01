#version 450
#ifdef YARD
layout(std430,binding=1) readonly buffer Pages { uint words[]; };
#else
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in uint color;
#endif
layout(location=0) flat out vec3 faceNormal;
layout(location=1) flat out uint tag;
layout(location=2) flat out float planeDistance;
layout(std430,binding=3) readonly buffer Placements { vec4 poses[]; };
layout(push_constant) uniform Camera {
    vec3 eye; float angle;
    vec3 forward; float mode;
};
void main(){
#ifdef YARD
    uint i=gl_VertexIndex, code=words[i++];
    vec3 position, normal=vec3(0);
    uint color;
    if((code>>31)==0u) {
        uvec3 grid=(uvec3(code)>>uvec3(0,9,18))&511u;
        position=(vec3(grid)-256.)/128.;
        uint n=code>>27;
        normal[n/2]=n%2==0u?1.:-1.;
        color=words[i];
    } else {
        for(int a=0;a<3;a++)position[a]=uintBitsToFloat(words[i++]);
        if((code>>30)==3u) {
            uint n=(code>>25)&7u;
            normal[n/2]=n%2==0u?1.:-1.;
            color=code&0x1ffffffu;
        }else{
            if((code&0x20000000u)!=0u)i=uint(gl_VertexIndex)-(code&0x1fffffffu);
            for(int a=0;a<3;a++)normal[a]=uintBitsToFloat(words[i++]);
            color=words[i];
        }
    }
#endif
    vec3 p=position+poses[gl_InstanceIndex].xyz-eye;
    vec3 right=normalize(cross(forward,vec3(0,1,0)));
    vec3 down=cross(forward,right);
    gl_Position=vec4(dot(p,right)*974.1858/960.,dot(p,down)*974.1858/540.,.0001,dot(p,forward));
    faceNormal=normal;
    // Match the quantized normal consumed in the lighting pass.
    faceNormal.xy=unpackSnorm2x16(packSnorm2x16(normal.xy));
    planeDistance=dot(faceNormal,p);
    tag=color|(uint(gl_InstanceIndex)<<25);
}
