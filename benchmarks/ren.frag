#version 450
layout(push_constant) uniform Camera { vec4 right; vec4 down; vec4 ahead; vec4 origin; };
layout(location=0) in vec3 normal;
layout(location=1) in vec3 tint;
layout(location=2) flat in uint label;
layout(location=0) out vec4 rgba;
void main(){
    if(origin.w>0.) {
        rgba=unpackUnorm4x8(label);
    } else {
        float sun=max(dot(normalize(normal),vec3(.53,.76,.37)),0.);
        rgba=vec4(tint*(.47+.53*sun),1.);
    }
}
