// Buckets contain the possible indices in a world column's reference
// list. Colliding columns can only ADD candidates. Preserve world order,
// per-column entry/exit arithmetic and the separate moving-log directory.
layout(constant_id=0) const uint binSide=16u;
const uint binRow=1920u/binSide;
uint screenWord(uvec2 bin,ivec2 column) {
    uint bucket=uint(column.x*17+column.y*29)&63u;
    return (bin.x+binRow*bin.y)*64u+bucket;
}
