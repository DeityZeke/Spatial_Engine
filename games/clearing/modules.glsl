struct Instance {
    vec4 origin,x,y,z;
    vec4 centre,extent;
    uvec4 ranges;
};
layout(push_constant) uniform View {vec3 eye; float time; vec3 forward; float daylight;};
struct Draw {uint count,instances,first;int offset;uint placement;};
layout(std430,binding=6)
#ifndef CULL
readonly
#endif
buffer Work {
    uint total,mode,visible,triangles,coarse,pad0,pad1,pad2;
    Instance parts[4096];
    Draw draws[];
};
