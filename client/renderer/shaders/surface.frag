#version 450
layout(location=0) flat in vec3 faceNormal;
layout(location=1) flat in uint tag;
layout(location=2) flat in float planeDistance;
layout(location=0) out uvec4 visibility;
void main(){
    visibility=uvec4(packSnorm2x16(faceNormal.xy),floatBitsToUint(faceNormal.z),tag,floatBitsToUint(planeDistance));
}
