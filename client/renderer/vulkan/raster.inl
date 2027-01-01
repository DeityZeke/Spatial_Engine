// Optional hardware primary visibility pass. Its output is consumed by
// the regular compute dispatch. The same frame fence protects both.
struct Target {
    VkImage image{};
    VkDeviceMemory memory{};
    VkImageView view{};
};
Target visibility,depth;
VkFramebuffer framebuffer{};
VkRenderPass pass{};
VkPipeline raster{};
VkShaderModule vertex{},fragment{};
Storage geometry;
size_t geometrySize{},indexOffset{},indexCount{};
VkShaderStageFlags stages=VK_SHADER_STAGE_COMPUTE_BIT;
uint32_t memoryType(uint32_t bits,VkMemoryPropertyFlags required) {
    VkPhysicalDeviceMemoryProperties mem;
    vkGetPhysicalDeviceMemoryProperties(gpu,&mem);
    for (unsigned i=0;i<mem.memoryTypeCount;++i)
        if ((bits&(1u<<i)) && (mem.memoryTypes[i].propertyFlags&required)==required)
            return i;
    throw std::runtime_error("Missing raster memory type");
}
void target(Target &t, VkFormat fmt, bool color) {
    VkImageCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    info.imageType=VK_IMAGE_TYPE_2D;
    info.format=fmt;
    info.extent={width,height,1};
    info.mipLevels=info.arrayLayers=1;
    info.samples=VK_SAMPLE_COUNT_1_BIT;
    info.usage=color ? VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT|VK_IMAGE_USAGE_STORAGE_BIT :
                       VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    check(vkCreateImage(dev,&info,nullptr,&t.image));
    VkMemoryRequirements req;
    vkGetImageMemoryRequirements(dev,t.image,&req);
    VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    alloc.memoryTypeIndex=memoryType(req.memoryTypeBits,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    alloc.allocationSize=req.size;
    check(vkAllocateMemory(dev,&alloc,nullptr,&t.memory));
    allocated+=req.size;
    localBytes+=req.size;
    check(vkBindImageMemory(dev,t.image,t.memory,0));
    VkImageViewCreateInfo v{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    v.viewType=VK_IMAGE_VIEW_TYPE_2D;
    v.image=t.image;
    v.format=fmt;
    v.subresourceRange={color ? VK_IMAGE_ASPECT_COLOR_BIT : VK_IMAGE_ASPECT_DEPTH_BIT,0,1,0,1};
    check(vkCreateImageView(dev,&v,nullptr,&t.view));
}
void makePass() {
    VkAttachmentDescription attachments[2]{};
    attachments[0].format=VK_FORMAT_R32G32B32A32_UINT;
    attachments[1].format=VK_FORMAT_D32_SFLOAT;
    target(visibility,attachments[0].format,true);
    target(depth,attachments[1].format,false);
    for(auto &a:attachments) {
        a.samples=VK_SAMPLE_COUNT_1_BIT;
        a.loadOp=VK_ATTACHMENT_LOAD_OP_CLEAR;
        a.stencilLoadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        a.stencilStoreOp=VK_ATTACHMENT_STORE_OP_DONT_CARE;
    }
    attachments[0].storeOp=VK_ATTACHMENT_STORE_OP_STORE;
    attachments[0].finalLayout=VK_IMAGE_LAYOUT_GENERAL;
    attachments[1].storeOp=VK_ATTACHMENT_STORE_OP_DONT_CARE;
    attachments[1].finalLayout=VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    VkAttachmentReference color{0,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkAttachmentReference z{1,VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
    VkSubpassDescription sub{};
    sub.pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS;
    sub.colorAttachmentCount=1;
    sub.pColorAttachments=&color;
    sub.pDepthStencilAttachment=&z;
    VkSubpassDependency dep{0,VK_SUBPASS_EXTERNAL,VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,VK_ACCESS_SHADER_READ_BIT,0};
    VkRenderPassCreateInfo p{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
    p.attachmentCount=2;
    p.pAttachments=attachments;
    p.subpassCount=p.dependencyCount=1;
    p.pSubpasses=&sub;
    p.pDependencies=&dep;
    check(vkCreateRenderPass(dev,&p,nullptr,&pass));
    VkImageView views[]{visibility.view,depth.view};
    VkFramebufferCreateInfo fb{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
    fb.renderPass=pass;
    fb.attachmentCount=2;
    fb.pAttachments=views;
    fb.width=width;
    fb.height=height;
    fb.layers=1;
    check(vkCreateFramebuffer(dev,&fb,nullptr,&framebuffer));
}
VkShaderModule moduleFrom(const std::string &path) {
    std::ifstream input(path,std::ios::binary|std::ios::ate);
    auto bytes=input.tellg();
    if(!input || bytes<=0 || bytes%4)
        throw std::runtime_error("Missing or invalid shader: "+path);
    std::vector<unsigned> code(size_t(bytes)/4);
    if(!input.seekg(0).read(reinterpret_cast<char *>(code.data()),bytes))
        throw std::runtime_error("Truncated shader: "+path);
    VkShaderModuleCreateInfo module{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    module.codeSize=code.size()*4;
    module.pCode=code.data();
    VkShaderModule result{};
    check(vkCreateShaderModule(dev,&module,nullptr,&result));
    return result;
}
void makeRaster(const std::string &prefix) {
    vertex=moduleFrom(prefix+".vert.spv");
    fragment=moduleFrom(prefix+".frag.spv");
    VkPipelineShaderStageCreateInfo shaders[2]{};
    for(auto &s:shaders) {
        s.sType=VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        s.pName="main";
    }
    shaders[0].stage=VK_SHADER_STAGE_VERTEX_BIT;
    shaders[0].module=vertex;
    shaders[1].stage=VK_SHADER_STAGE_FRAGMENT_BIT;
    shaders[1].module=fragment;
    VkVertexInputBindingDescription stream{0,sizeof(Vertex),VK_VERTEX_INPUT_RATE_VERTEX};
    VkVertexInputAttributeDescription attrs[]{
        {0,0,VK_FORMAT_R32G32B32_SFLOAT,offsetof(Vertex,point)},
        {1,0,VK_FORMAT_R32G32B32_SFLOAT,offsetof(Vertex,normal)},
        {2,0,VK_FORMAT_R32_UINT,offsetof(Vertex,color)}};
    VkPipelineVertexInputStateCreateInfo input{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    input.vertexBindingDescriptionCount=pull ? 0 : 1;
    input.pVertexBindingDescriptions=&stream;
    input.vertexAttributeDescriptionCount=pull ? 0 : 3;
    input.pVertexAttributeDescriptions=attrs;
    VkPipelineInputAssemblyStateCreateInfo assembly{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    assembly.topology=VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkViewport viewport{0,0,float(width),float(height),0,1};
    VkRect2D scissor{{0,0},{width,height}};
    VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    vp.viewportCount=vp.scissorCount=1;
    vp.pViewports=&viewport;
    vp.pScissors=&scissor;
    VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    rs.lineWidth=1;
    VkPipelineMultisampleStateCreateInfo msaa{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    msaa.rasterizationSamples=VK_SAMPLE_COUNT_1_BIT;
    VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    ds.depthTestEnable=ds.depthWriteEnable=VK_TRUE;
    ds.depthCompareOp=VK_COMPARE_OP_GREATER;
    VkPipelineColorBlendAttachmentState mask{};
    mask.colorWriteMask=15;
    VkPipelineColorBlendStateCreateInfo blend{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    blend.attachmentCount=1;
    blend.pAttachments=&mask;
    VkGraphicsPipelineCreateInfo p{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    p.layout=pipelineLayout;
    p.renderPass=pass;
    p.stageCount=2;
    p.pStages=shaders;
    p.pVertexInputState=&input;
    p.pInputAssemblyState=&assembly;
    p.pViewportState=&vp;
    p.pRasterizationState=&rs;
    p.pMultisampleState=&msaa;
    p.pDepthStencilState=&ds;
    p.pColorBlendState=&blend;
    check(vkCreateGraphicsPipelines(dev,VK_NULL_HANDLE,1,&p,nullptr,&raster));
}
void release(Storage &b) {
    if(b.data) vkUnmapMemory(dev,b.memory);
    vkDestroyBuffer(dev,b.handle,nullptr);
    vkFreeMemory(dev,b.memory,nullptr);
    b={};
}
bool geometryLocal{};
void uploadMesh(const Indexed &mesh) {
    retire();
    if(pull || !pass || mesh.bytes()>UINT32_MAX || mesh.indices.size()%3 ||
       std::any_of(mesh.indices.begin(),mesh.indices.end(),[&](auto i){return i>=mesh.vertices.size();}))
        throw std::invalid_argument("Invalid indexed surface");
    Storage next;
    bool local=false;
    size_t bytes=0,offset=mesh.vertices.size()*sizeof(Vertex);
    if(mesh.bytes()) try {
        VkBufferCreateInfo b{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        b.size=mesh.bytes();
        b.usage=VK_BUFFER_USAGE_VERTEX_BUFFER_BIT|VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
        check(vkCreateBuffer(dev,&b,nullptr,&next.handle));
        VkMemoryRequirements req;
        vkGetBufferMemoryRequirements(dev,next.handle,&req);
        VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        bytes=alloc.allocationSize=req.size;
        VkPhysicalDeviceMemoryProperties mem;
        vkGetPhysicalDeviceMemoryProperties(gpu,&mem);
        constexpr auto flags=VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
        alloc.memoryTypeIndex=memoryType(req.memoryTypeBits,flags);
        for(unsigned i=0;i<mem.memoryTypeCount;++i) {
            VkMemoryPropertyFlags want=flags|VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
            if((req.memoryTypeBits&(1u<<i)) && (mem.memoryTypes[i].propertyFlags&want)==want) {
                alloc.memoryTypeIndex=i;
                local=true;
                break;
            }
        }
        check(vkAllocateMemory(dev,&alloc,nullptr,&next.memory));
        check(vkBindBufferMemory(dev,next.handle,next.memory,0));
        check(vkMapMemory(dev,next.memory,0,bytes,0,&next.data));
        std::memcpy(next.data,mesh.vertices.data(),offset);
        std::memcpy(static_cast<char *>(next.data)+offset,mesh.indices.data(),mesh.indices.size()*4);
    } catch(...) {
        release(next);
        throw;
    }
    release(geometry);
    geometry=next;
    allocated=allocated-geometrySize+bytes;
    localBytes=localBytes-(geometryLocal ? geometrySize : 0)+(local ? bytes : 0);
    geometryLocal=local;
    geometrySize=bytes;
    indexOffset=offset;
    indexCount=mesh.indices.size();
    previous.clear(); // A placement range belongs to a particular mesh.
}
bool imageReady{};
void drawRaster(std::span<const IndexRange> draws,const Camera &camera,bool modules) {
    if(modules) selectModules();
    if(draws.empty() && !modules) {
        // The statically referenced descriptor must have a valid layout
        // even on native frames that never sample visibility.
        if(pass && !imageReady) {
            VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
            b.oldLayout=VK_IMAGE_LAYOUT_UNDEFINED;
            b.newLayout=VK_IMAGE_LAYOUT_GENERAL;
            b.image=visibility.image;
            b.subresourceRange=colorRange;
            b.srcQueueFamilyIndex=b.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;
            b.dstAccessMask=VK_ACCESS_SHADER_READ_BIT;
            vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                                 0,0,nullptr,0,nullptr,1,&b);
        }
    } else {
        VkClearValue clears[2]{};
        VkRenderPassBeginInfo info{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
        info.renderPass=pass;
        info.framebuffer=framebuffer;
        info.renderArea.extent={width,height};
        info.clearValueCount=2;
        info.pClearValues=clears;
        vkCmdBeginRenderPass(cmd,&info,VK_SUBPASS_CONTENTS_INLINE);
        vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,raster);
        vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,pipelineLayout,0,1,&set,0,nullptr);
        VkDeviceSize zero=0;
        if(!pull) vkCmdBindVertexBuffers(cmd,0,1,&geometry.handle,&zero);
        vkCmdBindIndexBuffer(cmd,pull ? buffers[1].handle : geometry.handle,indexOffset,VK_INDEX_TYPE_UINT32);
        if(modules) drawModules(camera);
        for(unsigned i=0;i<draws.size();++i)
            vkCmdDrawIndexed(cmd,draws[i].count,1,draws[i].first,0,pull ? draws[i].placement : i);
        vkCmdEndRenderPass(cmd);
    }
    imageReady=true;
}
void destroyRaster() {
    release(geometry);
    vkDestroyPipeline(dev,raster,nullptr);
    vkDestroyShaderModule(dev,vertex,nullptr);
    vkDestroyShaderModule(dev,fragment,nullptr);
    vkDestroyFramebuffer(dev,framebuffer,nullptr);
    vkDestroyRenderPass(dev,pass,nullptr);
    for(auto &t:{visibility,depth}) {
        vkDestroyImageView(dev,t.view,nullptr);
        vkDestroyImage(dev,t.image,nullptr);
        vkFreeMemory(dev,t.memory,nullptr);
    }
}
