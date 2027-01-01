layout(std430,binding=1) readonly buffer TerrainData {uint words[];};
layout(push_constant) uniform View {
    vec3 eye; float baseY;
    vec3 forward; float mode;
    float lamp,styleFlags,hudOn; uint reserved;
    vec3 probe; float inspectMode;
    vec4 wetArea;
    vec4 beacon;
    float airTime; uint samples;
    float chartStart,cols,rows,district,flatLight;
    uint projection;
};
