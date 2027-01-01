// One frame in flight. The same buffer supplies instances and receives
// an indirect command per candidate. Only summary counters return to the CPU.
static constexpr unsigned instanceLimit=4096;
static constexpr size_t commandBase=32+instanceLimit*sizeof(Instance);
static constexpr size_t visibilitySize=commandBase+instanceLimit*sizeof(VkDrawIndexedIndirectCommand);
bool modular{},indirect{};
VkShaderModule cullShader{};
VkPipeline cull{};
std::vector<Instance> previous;
Visibility mode{};
unsigned regionPitch{};
RegionIndex groups;
void prepareGroups(unsigned side) {
    auto start=std::chrono::steady_clock::now();
    std::vector<RegionEntry> entries;
    entries.reserve(previous.size());
    for(unsigned i=0;i<previous.size();++i) {
        auto &m=previous[i];
        Vec p{m.centre[0],m.centre[1],m.centre[2]},e{m.extent[0],m.extent[1],m.extent[2]};
        entries.push_back({{p-e,p+e},i});
    }
    groups=RegionIndex(entries,side);
    regionPitch=side;
    stats.regionBuildMs=ms(start);
}
uint32_t *header() { return static_cast<uint32_t *>(buffers[5].data); }
void makeCull(const std::string &prefix) {
    cullShader=moduleFrom(prefix+".cull.spv");
    VkComputePipelineCreateInfo ci{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
    ci.stage.sType=VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    ci.stage.stage=VK_SHADER_STAGE_COMPUTE_BIT;
    ci.stage.module=cullShader;
    ci.stage.pName="main";
    ci.layout=pipelineLayout;
    check(vkCreateComputePipelines(dev,VK_NULL_HANDLE,1,&ci,nullptr,&cull));
}
size_t place(std::span<const Instance> instances) {
    retire();
    if(!modular || instances.empty() || instances.size()>instanceLimit) throw std::length_error("Instance capacity");
    for(auto &m:instances) {
        for(int a=0;a<3;++a)
            if(!std::isfinite(m.origin[a]) || !std::isfinite(m.x[a]) || !std::isfinite(m.y[a]) ||
               !std::isfinite(m.z[a]) || !std::isfinite(m.centre[a]) ||
               !std::isfinite(m.extent[a]) || m.extent[a]<0)
                throw std::invalid_argument("Invalid instance transform or bounds");
        for(auto r:{IndexRange{m.first,m.count},IndexRange{m.coarse,m.lowCount}})
            if(!r.count || r.count%3 || size_t(r.first)+r.count>indexCount)
                throw std::invalid_argument("Invalid module index range");
    }
    previous.reserve(instances.size());
    auto dst=reinterpret_cast<Instance *>(header()+8);
    size_t bytes=0;
    for(size_t i=0;i<instances.size();++i) {
        if(i<previous.size() && instances[i]==previous[i]) continue;
        std::memcpy(dst+i,&instances[i],sizeof(Instance));
        bytes+=sizeof(Instance);
    }
    if(bytes || instances.size()!=previous.size()) regionPitch=0;
    previous.assign(instances.begin(),instances.end());
    return bytes;
}
void selectModules() {
    auto h=header();
    h[0]=uint32_t(previous.size());
    h[1]=unsigned(mode);
    std::fill(h+2,h+8,0u);
    if(auto side=regionSize(mode);side && side!=regionPitch) prepareGroups(side);
    stats.regionBytes=groups.bytes();
    stats.partTests=mode==Visibility::all?0:uint32_t(previous.size());
    if(!indirect || (mode!=Visibility::gpu && mode!=Visibility::detail)) return;
    vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,cull);
    vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,pipelineLayout,0,1,&set,0,nullptr);
    vkCmdDispatch(cmd,(h[0]+63)/64,1,1);
    VkMemoryBarrier barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
    barrier.srcAccessMask=VK_ACCESS_SHADER_WRITE_BIT;
    barrier.dstAccessMask=VK_ACCESS_INDIRECT_COMMAND_READ_BIT|VK_ACCESS_HOST_READ_BIT;
    vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_DRAW_INDIRECT_BIT|VK_PIPELINE_STAGE_HOST_BIT,
                         0,1,&barrier,0,nullptr,0,nullptr);
}
void drawModules(const Camera &v) {
    if(indirect && (mode==Visibility::gpu || mode==Visibility::detail)) {
        vkCmdDrawIndexedIndirect(cmd,buffers[5].handle,commandBase,uint32_t(previous.size()),
                                 sizeof(VkDrawIndexedIndirectCommand));
        return;
    }
    auto h=header();
    auto drawPart=[&](unsigned i) {
        auto &m=previous[i];
        vkCmdDrawIndexed(cmd,m.count,1,m.first,0,i);
        ++h[2];
        h[3]+=m.count/3;
    };
    auto start=std::chrono::steady_clock::now();
    if(regionSize(mode)) {
        // Preserve draw order even for coplanar geometry. Iterate set bits
        // in accepted leaves without revisiting every rejected instance.
        std::array<uint64_t,instanceLimit/64> visible{};
        auto work=groups.visit([&](Box b) {
            Instance m{};
            for(int k=0;k<3;++k) {
                m.centre[k]=float((b.lo[k]+b.hi[k])*.5);
                m.extent[k]=float((b.hi[k]-b.lo[k])*.5)+.001f;
            }
            return inView(m,v.eye,v.forward);
        },[&](uint32_t i) {
            if(inView(previous[i],v.eye,v.forward)) visible[i/64]|=uint64_t(1)<<(i%64);
        });
        stats.groupTests=unsigned(work.regions);
        stats.partTests=unsigned(work.entries);
        for(unsigned k=0;k<visible.size();++k)
            for(auto mask=visible[k];mask;mask&=mask-1) drawPart(64*k+std::countr_zero(mask));
    } else {
        for(unsigned i=0;i<previous.size();++i)
            if(mode==Visibility::all || inView(previous[i],v.eye,v.forward)) drawPart(i);
    }
    stats.selectionMs=ms(start);
}
void readSelection() {
    auto h=header();
    stats.candidates=h[0];
    stats.visible=h[2];
    stats.triangles=h[3];
    stats.coarse=h[4];
    stats.lightVisits=h[5];
    stats.shadowRays=h[6];
    stats.lightHits=h[7];
}
