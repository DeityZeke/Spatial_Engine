#version 450
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in uint color;
layout(location=0) flat out vec3 faceNormal;
layout(location=1) flat out uint tag;
layout(location=2) flat out float planeDistance;
layout(std430,binding=3) readonly buffer Placements { vec4 poses[]; };
layout(push_constant) uniform Camera {
    vec3 eye; float angle;
    vec3 forward; float mode;
};
void main(){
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
