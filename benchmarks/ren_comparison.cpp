// REN. Independent raster comparison on the same retained R-C3 quads and
// GEO1 surface samples. Optional offscreen driver. No spatial ownership.
#include "../examples/terrain_faces.hpp"
#include "../game/content/mvx_fixture.hpp"
#include <vulkan/vulkan.h>
#ifdef REN_SURVEY
#include "terrain.hpp"
#include "ren_window.hpp"
#endif
#include <chrono>
#include <climits>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace {
using namespace terrain_trial;
namespace fs=std::filesystem;
using Clock=std::chrono::steady_clock;
using Words=std::vector<uint32_t>;
constexpr unsigned side=768,grid=129;
constexpr size_t pixelBytes=side*side*4;
constexpr unsigned stages=VK_SHADER_STAGE_VERTEX_BIT|VK_SHADER_STAGE_FRAGMENT_BIT;
double us(Clock::time_point t) {return std::chrono::duration<double,std::micro>(Clock::now()-t).count();}
void check(bool ok) {if(!ok)throw std::runtime_error("Renderer comparison mismatch");}
void vk(VkResult r) {if(r!=VK_SUCCESS)throw std::runtime_error("VkResult "+std::to_string(r));}
struct Source {
    struct Face { Quad q; uint32_t address; };
    struct Point { float height; uint32_t label; };
    std::vector<Face> faces;
    std::vector<Point> heights;
    Vec centre;
    double span;
    double extractionUs=0;
    size_t bytes() const {return faces.capacity()*sizeof(Face)+heights.capacity()*sizeof(Point);}
};
// Use the same pinned MVX decoder and the same exclusions as R-C3.
// Attach the signed block origin to every rectangle for one draw call.
Source stove(bool cut,const fs::path &path="examples/Cast_iron_stove.mvx") {
    using namespace clearing::mvx;
    std::ifstream input(path,std::ios::binary|std::ios::ate);
    check(input && input.tellg()==1079179);
    Bytes bytes(1079179);
    check(bool(input.seekg(0).read(reinterpret_cast<char *>(bytes.data()),bytes.size())));
    Reader r{bytes};
    r.header(1,497);
    std::map<Key,Block> blocks;
    for(int i=0;i<497;++i) {
        auto key=r.key();
        check(blocks.emplace(key,r.block()).second);
    }
    check(r.pos==bytes.size());
    int lo[3]{INT_MAX,INT_MAX,INT_MAX},hi[3]{INT_MIN,INT_MIN,INT_MIN};
    for(auto &[key,b]:blocks) for(int a=0;a<3;++a) {
        lo[a]=std::min(lo[a],16*key[a]);
        hi[a]=std::max(hi[a],16*key[a]+16);
    }
    Source s;
    s.centre=Vec{lo[0]+hi[0]+.0,lo[1]+hi[1]+.0,lo[2]+hi[2]+.0}*.5;
    s.span=std::max({hi[0]-lo[0],hi[1]-lo[1],hi[2]-lo[2]})*1.25;
    auto sample=[&](int x,int y,int z) -> Id {
        if(cut && x>s.centre.x && y<s.centre.y && z>s.centre.z) return 0;
        auto it=blocks.find({x>>4,y>>4,z>>4});
        if(it==blocks.end())return 0;
        auto v=it->second[(x&15)+16*(y&15)+256*(z&15)];
        return (v>>12)&255?shaped:Id(v&4095);
    };
    s.faces.reserve(24576);
    double extract=0;
    for(auto &[key,b]:blocks)for(int mask=0;mask<8;++mask) {
        int base[3]; uint32_t address=0;
        for(int a=0;a<3;a++){
            int v=key[a]*2+((mask>>a)&1);
            check(v>=-512 && v<=511);
            address|=(uint32_t(v)&1023)<<(10*a);
            base[a]=v*8;
        }
        auto tile=Tile::read([&](int x,int y,int z){return sample(x+base[0],y+base[1],z+base[2]);});
        Mesh m;
        auto start=Clock::now();
        m.rebuild(tile,Method::greedy);
        for(auto &slice:m.slices)for(auto q:slice)s.faces.push_back({q,address});
        extract+=us(start);
        verify(tile,m);
    }
    check(cut?s.faces.size()!=24272:s.faces.size()==24272);
    s.extractionUs=extract;
    std::cerr<<"Stove cut="<<cut<<" faces="<<s.faces.size()<<" greedy+append_us="<<extract<<"\n";
    return s;
}
Source landscape(int x,int z) {
    Geology g;
    Source s;
    s.heights.reserve(grid*grid);
    s.centre={64,g.relief(x+64.5,z+64.5),64};
    s.span=200;
    auto pack=[](double v){return uint32_t(std::lround(v*127))&255u;};
    for(int j=z;j<z+int(grid);j++) for(int i=x;i<x+int(grid);i++){
        auto c=g.column(i,j);
        auto height=[&](int u,int v){return g.relief(i+.5+u,j+.5+v);};
        Vec n{height(-1,0)-height(1,0),2.,height(0,-1)-height(0,1)};
        n=n*(1/length(n));
        uint32_t tag=pack(n.x)|(pack(n.y)<<8)|(pack(n.z)<<16)|(uint32_t(g.sample(c,c.top-1))<<24);
        s.heights.push_back({float(c.elevation),tag});
    }
    return s;
}
struct Input {
    Words data,indices;
    unsigned instances=1;
    unsigned firstException{},exceptionCount{};
    size_t bytes() const {return 4*(data.size()+indices.size());}
};
Input prepare(const Source &s,unsigned mode) {
    Input out;
    auto &idx=out.indices;
    auto vertex=[&](float x,float y,float z,uint32_t label){
        out.data.push_back(std::bit_cast<uint32_t>(x));
        out.data.push_back(std::bit_cast<uint32_t>(y));
        out.data.push_back(std::bit_cast<uint32_t>(z));
        out.data.push_back(label);
    };
    auto rect=[&](unsigned i,unsigned step){
        for(unsigned v:{i,i+1,i+step,i+step,i+1,i+1+step})idx.push_back(v);
    };
    if(mode<3 || mode==6){
        unsigned n=unsigned(s.faces.size());
        out.data.reserve(mode?2*n:16*n);
        idx.reserve(mode==6?0:mode==2?4:6*n);
        for(unsigned i=0;i<n;++i){
            auto [q,origin]=s.faces[i];
            if(!mode){
                int a=q.d()/2;
                for(int k=0;k<4;++k){
                    int p[3];
                    for(int j=0;j<3;++j)p[j]=8*(int(((origin>>(10*j))&1023)^512)-512);
                    p[a]+=q.s()+q.d()%2;
                    p[(a+1)%3]+=q.u()+((k&1)^(1-q.d()%2))*q.w();
                    p[(a+2)%3]+=q.v()+(k/2)*q.h();
                    vertex(p[0],p[1],p[2],(uint32_t(q.id())<<3)|q.d());
                }
            }else{
                out.data.push_back(q.bits);
                out.data.push_back(origin);
            }
            if(mode<2)rect(4*i,2);
        }
        if(mode==2){
            idx={0,1,2,3};
            out.instances=n;
        }
    } else {
        out.data.reserve(grid*grid*(mode==3?4:2));
        idx.reserve(mode==5?(grid-1)*(grid*2+1):6*(grid-1)*(grid-1));
        for(unsigned i=0;i<s.heights.size();++i){
            auto [height,label]=s.heights[i];
            if(mode==3)vertex(i%grid,height,i/grid,label);
            else {
                out.data.push_back(std::bit_cast<uint32_t>(height));
                out.data.push_back(label);
            }
        }
        for(unsigned z=0;z<grid-1;++z) {
            if(mode==5) {
                for(unsigned x=0;x<grid;++x) {
                    idx.push_back(z*grid+x);
                    idx.push_back((z+1)*grid+x);
                }
                idx.push_back(UINT32_MAX);
            }else for(unsigned x=0;x<grid-1;++x) {
                // Match the row strip's diagonal and upward winding.
                unsigned a=z*grid+x;
                for(unsigned v:{a,a+grid,a+1,a+1,a+grid,a+grid+1})idx.push_back(v);
            }
        }
    }
    return out;
}
using Frame=std::array<float,16>;
Frame camera(const Source &s,double yaw,bool labels) {
    Vec d{std::sin(yaw),s.faces.empty()?-.95:-.35,std::cos(yaw)};
    d=d*(1/length(d));
    auto right=cross(d,{0,1,0});
    right=right*(1/length(right));
    Frame frame{};
    for(int i=0;i<3;i++){
        frame[i]=float(right[i]*2/s.span);
        frame[i+4]=float(cross(d,right)[i]*2/s.span);
        frame[i+8]=float(d[i]*.4/s.span);
        frame[i+12]=float(s.centre[i]);
    }
    frame[15]=float(labels);
    return frame;
}
struct Buffer { VkBuffer handle{}; VkDeviceMemory memory{}; size_t bytes{}; void *map{}; };
struct Image { VkImage handle{}; VkDeviceMemory memory{}; VkImageView view{}; size_t bytes{}; };
struct Times {
    double encode,submit,wait,gpuCopy,gpu;
};
class Raster {
    VkInstance instance{};
    VkDevice device{};
    VkQueue queue{};
    VkPhysicalDeviceMemoryProperties memory{};
    VkPipeline pipes[7]{};
    VkCommandPool pool{};
    VkCommandBuffer cmd{};
    VkQueryPool queries{};
    VkPipelineLayout layout{};
    VkRenderPass pass{};
    VkFramebuffer target{};
    VkDescriptorSetLayout slots{};
    VkDescriptorSet set{};
    VkDescriptorPool descriptors{};
    Image colour,depth;
    Buffer readback;
    double period{};
    uint64_t mask{};
    size_t allocate(VkMemoryRequirements r,VkMemoryPropertyFlags flags,VkDeviceMemory &out) {
        for(unsigned i=0;i<memory.memoryTypeCount;++i)if((r.memoryTypeBits&(1u<<i)) &&
            (memory.memoryTypes[i].propertyFlags&flags)==flags){
            VkMemoryAllocateInfo info{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
            info.memoryTypeIndex=i;
            info.allocationSize=r.size;
            vk(vkAllocateMemory(device,&info,nullptr,&out));
            return size_t(r.size);
        }
        throw std::runtime_error("No suitable memory type");
    }
    void image(Image &dst,bool z) {
        VkImageCreateInfo im{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        im.imageType=VK_IMAGE_TYPE_2D;
        im.format=z?VK_FORMAT_D32_SFLOAT:VK_FORMAT_R8G8B8A8_UNORM;
        im.extent={side,side,1};
        im.mipLevels=im.arrayLayers=1;
        im.samples=VK_SAMPLE_COUNT_1_BIT;
        im.usage=z?VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT:
            VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT|VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
        vk(vkCreateImage(device,&im,nullptr,&dst.handle));
        VkMemoryRequirements req;
        vkGetImageMemoryRequirements(device,dst.handle,&req);
        dst.bytes=allocate(req,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,dst.memory);
        vk(vkBindImageMemory(device,dst.handle,dst.memory,0));
        VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        vi.image=dst.handle;
        vi.viewType=VK_IMAGE_VIEW_TYPE_2D;
        vi.format=im.format;
        vi.subresourceRange={z?VK_IMAGE_ASPECT_DEPTH_BIT:VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
        vk(vkCreateImageView(device,&vi,nullptr,&dst.view));
    }
    void attachments() {
        image(colour,false);
        image(depth,true);
        buffer(readback,pixelBytes,VK_BUFFER_USAGE_TRANSFER_DST_BIT,true);
        VkAttachmentDescription a[2]{};
        for(auto &d:a){
            d.samples=VK_SAMPLE_COUNT_1_BIT;
            d.loadOp=VK_ATTACHMENT_LOAD_OP_CLEAR;
            d.storeOp=VK_ATTACHMENT_STORE_OP_STORE;
            d.stencilLoadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE;
            d.stencilStoreOp=VK_ATTACHMENT_STORE_OP_DONT_CARE;
        }
        a[0].format=VK_FORMAT_R8G8B8A8_UNORM;
        a[0].finalLayout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        a[1].format=VK_FORMAT_D32_SFLOAT;
        a[1].finalLayout=VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        VkAttachmentReference c{0,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
        VkAttachmentReference z{1,VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
        VkSubpassDescription sub{};
        sub.pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS;
        sub.colorAttachmentCount=1;
        sub.pColorAttachments=&c;
        sub.pDepthStencilAttachment=&z;
        VkSubpassDependency next{0,VK_SUBPASS_EXTERNAL,VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,VK_ACCESS_TRANSFER_READ_BIT,0};
        VkRenderPassCreateInfo rp{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
        rp.attachmentCount=2;rp.pAttachments=a;
        rp.subpassCount=1;rp.pSubpasses=&sub;
        rp.dependencyCount=1;rp.pDependencies=&next;
        vk(vkCreateRenderPass(device,&rp,nullptr,&pass));
        VkImageView views[]={colour.view,depth.view};
        VkFramebufferCreateInfo fb{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
        fb.renderPass=pass;fb.attachmentCount=2;fb.pAttachments=views;
        fb.width=fb.height=side;fb.layers=1;
        vk(vkCreateFramebuffer(device,&fb,nullptr,&target));
    }
    void pipelines(const fs::path &base) {
        VkDescriptorSetLayoutBinding binding{0,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_VERTEX_BIT,nullptr};
        VkDescriptorSetLayoutCreateInfo di{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        di.bindingCount=1;di.pBindings=&binding;
        vk(vkCreateDescriptorSetLayout(device,&di,nullptr,&slots));
        VkDescriptorPoolSize size{binding.descriptorType,1};
        VkDescriptorPoolCreateInfo dp{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        dp.maxSets=dp.poolSizeCount=1;dp.pPoolSizes=&size;
        vk(vkCreateDescriptorPool(device,&dp,nullptr,&descriptors));
        VkDescriptorSetAllocateInfo da{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        da.descriptorPool=descriptors;da.descriptorSetCount=1;da.pSetLayouts=&slots;
        vk(vkAllocateDescriptorSets(device,&da,&set));
        VkPushConstantRange pc{stages,0,sizeof(Frame)};
        VkPipelineLayoutCreateInfo li{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        li.setLayoutCount=li.pushConstantRangeCount=1;li.pSetLayouts=&slots;li.pPushConstantRanges=&pc;
        vk(vkCreatePipelineLayout(device,&li,nullptr,&layout));
        VkPipelineShaderStageCreateInfo sh[2]{};
        for(unsigned i=0;i<2;i++){
            auto path=base/(i?"ren.frag.spv":"ren.vert.spv");
            std::ifstream in(path,std::ios::binary|std::ios::ate);
            check(in && in.tellg()>0 && size_t(in.tellg())%4==0);
            Words binary(size_t(in.tellg())/4);
            check(bool(in.seekg(0).read(reinterpret_cast<char *>(binary.data()),binary.size()*4)));
            VkShaderModuleCreateInfo sm{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
            sm.codeSize=binary.size()*4;sm.pCode=binary.data();
            sh[i].sType=VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
            sh[i].stage=i?VK_SHADER_STAGE_FRAGMENT_BIT:VK_SHADER_STAGE_VERTEX_BIT;
            sh[i].pName="main";
            vk(vkCreateShaderModule(device,&sm,nullptr,&sh[i].module));
        }
        VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
        VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
        VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
        rs.lineWidth=1;
        VkViewport vp{0,0,float(side),float(side),0,1};
        VkRect2D region{{0,0},{side,side}};
        VkPipelineViewportStateCreateInfo view{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
        view.viewportCount=view.scissorCount=1;view.pViewports=&vp;view.pScissors=&region;
        VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
        ms.rasterizationSamples=VK_SAMPLE_COUNT_1_BIT;
        VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
        ds.depthTestEnable=ds.depthWriteEnable=true;ds.depthCompareOp=VK_COMPARE_OP_LESS;
        VkPipelineColorBlendAttachmentState blend{};
        blend.colorWriteMask=15;
        VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
        cb.attachmentCount=1;cb.pAttachments=&blend;
        VkGraphicsPipelineCreateInfo pipeline{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
        pipeline.stageCount=2;pipeline.pStages=sh;
        pipeline.pVertexInputState=&vi;pipeline.pInputAssemblyState=&ia;
        pipeline.pViewportState=&view;pipeline.pRasterizationState=&rs;
        pipeline.pMultisampleState=&ms;pipeline.pDepthStencilState=&ds;
        pipeline.pColorBlendState=&cb;pipeline.layout=layout;pipeline.renderPass=pass;
        for(unsigned i=0;i<7;++i){
            VkSpecializationMapEntry key{0,0,4};
            VkSpecializationInfo spec{1,&key,4,&i};
            sh[0].pSpecializationInfo=&spec;
            ia.topology=i%3==2?VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP:VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
            ia.primitiveRestartEnable=i==5;
            vk(vkCreateGraphicsPipelines(device,VK_NULL_HANDLE,1,&pipeline,nullptr,&pipes[i]));
        }
        for(auto &s:sh)vkDestroyShaderModule(device,s.module,nullptr);
    }
    void buffer(Buffer &dst,size_t bytes,VkBufferUsageFlags usage,bool host) {
        VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bi.size=bytes;bi.usage=usage;
        vk(vkCreateBuffer(device,&bi,nullptr,&dst.handle));
        VkMemoryRequirements req;
        vkGetBufferMemoryRequirements(device,dst.handle,&req);
        dst.bytes=allocate(req,host?VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT:
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,dst.memory);
        vk(vkBindBufferMemory(device,dst.handle,dst.memory,0));
        if(host)vk(vkMapMemory(device,dst.memory,0,bytes,0,&dst.map));
    }
    void release(Buffer &b) {
        if(b.map)vkUnmapMemory(device,b.memory);
        vkDestroyBuffer(device,b.handle,nullptr);
        vkFreeMemory(device,b.memory,nullptr);
        b={};
    }
public:
    Buffer gpu,staging;
    size_t common() const{return colour.bytes+depth.bytes+readback.bytes;}
    void init(const fs::path &base) {
        VkInstanceCreateInfo info{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        vk(vkCreateInstance(&info,nullptr,&instance));
        unsigned count=0;
        vk(vkEnumeratePhysicalDevices(instance,&count,nullptr));
        std::vector<VkPhysicalDevice> adapters(count);
        vk(vkEnumeratePhysicalDevices(instance,&count,adapters.data()));
        VkPhysicalDevice adapter{};
        unsigned family=0;
        for(auto candidate:adapters) {
            VkPhysicalDeviceProperties p;
            vkGetPhysicalDeviceProperties(candidate,&p);
            if(adapter && p.deviceType!=VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)continue;
            vkGetPhysicalDeviceQueueFamilyProperties(candidate,&count,nullptr);
            std::vector<VkQueueFamilyProperties> q(count);
            vkGetPhysicalDeviceQueueFamilyProperties(candidate,&count,q.data());
            for(unsigned j=0;j<count;++j)if((q[j].queueFlags&VK_QUEUE_GRAPHICS_BIT) && q[j].timestampValidBits) {
                adapter=candidate;family=j;
                mask=UINT64_MAX>>(64-q[j].timestampValidBits);
                period=p.limits.timestampPeriod/1000.;
                std::cerr<<p.deviceName<<" driver="<<p.driverVersion<<"\n";
                break;
            }
        }
        check(adapter);
        vkGetPhysicalDeviceMemoryProperties(adapter,&memory);
        float priority=1;
        VkDeviceQueueCreateInfo queueInfo{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        queueInfo.queueCount=1;queueInfo.pQueuePriorities=&priority;queueInfo.queueFamilyIndex=family;
        VkDeviceCreateInfo dev{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        dev.queueCreateInfoCount=1;dev.pQueueCreateInfos=&queueInfo;
        vk(vkCreateDevice(adapter,&dev,nullptr,&device));
        vkGetDeviceQueue(device,family,0,&queue);
        VkCommandPoolCreateInfo poolInfo{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        poolInfo.queueFamilyIndex=family;poolInfo.flags=VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        vk(vkCreateCommandPool(device,&poolInfo,nullptr,&pool));
        VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        ai.commandPool=pool;ai.commandBufferCount=1;
        vk(vkAllocateCommandBuffers(device,&ai,&cmd));
        VkQueryPoolCreateInfo qi{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
        qi.queryCount=3;qi.queryType=VK_QUERY_TYPE_TIMESTAMP;
        vk(vkCreateQueryPool(device,&qi,nullptr,&queries));
        attachments();
        pipelines(base);
    }
    void reserve(const Input &in){
        release(gpu);release(staging);
        buffer(gpu,in.bytes(),VK_BUFFER_USAGE_TRANSFER_DST_BIT|VK_BUFFER_USAGE_STORAGE_BUFFER_BIT|VK_BUFFER_USAGE_INDEX_BUFFER_BIT,false);
        buffer(staging,in.bytes(),VK_BUFFER_USAGE_TRANSFER_SRC_BIT,true);
        VkDescriptorBufferInfo data{gpu.handle,0,in.data.size()*4};
        VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        write.dstSet=set;write.descriptorCount=1;write.descriptorType=VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;write.pBufferInfo=&data;
        vkUpdateDescriptorSets(device,1,&write,0,nullptr);
    }
    void stage(const Input &in){
        std::memcpy(staging.map,in.data.data(),in.data.size()*4);
        if(!in.indices.empty())
            std::memcpy(static_cast<char *>(staging.map)+in.data.size()*4,in.indices.data(),in.indices.size()*4);
    }
    Times draw(const Input &in,int mode,Frame view,bool upload,Words *pixels=nullptr,size_t patchBytes=0) {
        auto start=Clock::now();
        vk(vkResetCommandBuffer(cmd,0));
        VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        bi.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        vk(vkBeginCommandBuffer(cmd,&bi));
        vkCmdResetQueryPool(cmd,queries,0,3);
        vkCmdWriteTimestamp(cmd,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,queries,0);
        if(upload){
            check(patchBytes<=in.data.size()*4 && !(patchBytes%4));
            size_t begin=patchBytes?in.data.size()*4-patchBytes:0;
            VkBufferCopy copy{begin,begin,patchBytes?patchBytes:in.bytes()};
            vkCmdCopyBuffer(cmd,staging.handle,gpu.handle,1,&copy);
            VkMemoryBarrier barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
            barrier.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;
            barrier.dstAccessMask=VK_ACCESS_INDEX_READ_BIT|VK_ACCESS_SHADER_READ_BIT;
            vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_VERTEX_INPUT_BIT|
                VK_PIPELINE_STAGE_VERTEX_SHADER_BIT,0,1,&barrier,0,nullptr,0,nullptr);
        }
        vkCmdWriteTimestamp(cmd,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,queries,1);
        VkClearValue clear[2]{};
        clear[0].color={{.045f,.065f,.10f,1.f}};
        clear[1].depthStencil={1,0};
        VkRenderPassBeginInfo begin{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
        begin.renderPass=pass;begin.framebuffer=target;begin.renderArea.extent={side,side};
        begin.pClearValues=clear;begin.clearValueCount=2;
        vkCmdBeginRenderPass(cmd,&begin,VK_SUBPASS_CONTENTS_INLINE);
        vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,pipes[mode==7?2:mode]);
        vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,layout,0,1,&set,0,nullptr);
        vkCmdPushConstants(cmd,layout,stages,0,sizeof(view),view.data());
        if(mode==6){
            vkCmdDraw(cmd,unsigned(in.data.size()/2)*6,1,0,0);
        }else{
            vkCmdBindIndexBuffer(cmd,gpu.handle,4*in.data.size(),VK_INDEX_TYPE_UINT32);
            unsigned batch=mode==7?64:in.instances;
            for(unsigned i=0;i<in.instances;i+=batch)
                vkCmdDrawIndexed(cmd,unsigned(in.indices.size()),std::min(batch,in.instances-i),0,0,i);
        }
        if(in.exceptionCount) {
            vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,pipes[3]);
            vkCmdDraw(cmd,in.exceptionCount,1,in.firstException,0);
        }
        vkCmdEndRenderPass(cmd);
        vkCmdWriteTimestamp(cmd,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,queries,2);
        if(pixels){
            VkBufferImageCopy read{};
            read.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};
            read.imageExtent={side,side,1};
            vkCmdCopyImageToBuffer(cmd,colour.handle,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,readback.handle,1,&read);
            VkMemoryBarrier barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
            barrier.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;
            barrier.dstAccessMask=VK_ACCESS_HOST_READ_BIT;
            vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&barrier,0,nullptr,0,nullptr);
        }
        vk(vkEndCommandBuffer(cmd));
        Times t{};
        t.encode=us(start);
        start=Clock::now();
        VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        submit.commandBufferCount=1;submit.pCommandBuffers=&cmd;
        vk(vkQueueSubmit(queue,1,&submit,VK_NULL_HANDLE));
        t.submit=us(start);
        start=Clock::now();
        vk(vkQueueWaitIdle(queue));
        uint64_t ticks[3];
        vk(vkGetQueryPoolResults(device,queries,0,3,sizeof(ticks),ticks,8,VK_QUERY_RESULT_64_BIT|VK_QUERY_RESULT_WAIT_BIT));
        t.wait=us(start);
        t.gpuCopy=upload?period*((ticks[1]-ticks[0])&mask):0;
        t.gpu=period*((ticks[2]-ticks[upload?1:0])&mask);
        if(pixels){
            pixels->resize(side*side);
            std::memcpy(pixels->data(),readback.map,pixelBytes);
        }
        return t;
    }
    ~Raster(){
        if(device){
            vkDeviceWaitIdle(device);
            release(gpu);release(staging);release(readback);
            for(auto p:pipes)vkDestroyPipeline(device,p,nullptr);
            vkDestroyPipelineLayout(device,layout,nullptr);
            vkDestroyDescriptorPool(device,descriptors,nullptr);
            vkDestroyDescriptorSetLayout(device,slots,nullptr);
            vkDestroyFramebuffer(device,target,nullptr);
            vkDestroyRenderPass(device,pass,nullptr);
            for(auto a:{colour,depth}){
                vkDestroyImageView(device,a.view,nullptr);
                vkDestroyImage(device,a.handle,nullptr);
                vkFreeMemory(device,a.memory,nullptr);
            }
            vkDestroyQueryPool(device,queries,nullptr);
            vkDestroyCommandPool(device,pool,nullptr);
            vkDestroyDevice(device,nullptr);
        }
        if(instance)vkDestroyInstance(instance,nullptr);
    }
};
#ifdef REN_SURVEY
#include "ren_survey.inl"
#endif
[[maybe_unused]] void benchmark(Raster &r,const Source &s,const fs::path &base,const std::string &scene,double sourceUs){
    const char *modes[]{"indexed","quad_list","quad_instance","grid","implicit","strip","index_free","split64"};
    std::array<Words,6> reference;
    bool stove=!s.faces.empty();
    constexpr double angles[]{-2.66,1.08,-.32};
    int count=stove?5:3;
    for(int round=0;round<count;++round)for(int k=0;k<count;++k) {
        int mode=(round+k)%count;
        mode=stove?(mode>=3?mode+3:mode):mode+3;
        auto begin=Clock::now();
        Input in=prepare(s,mode==7?2:mode);
        auto build=us(begin);
        begin=Clock::now();
        r.reserve(in);
        auto allocation=us(begin);
        begin=Clock::now();
        r.stage(in);
        auto stage=us(begin);
        auto initial=r.draw(in,mode,camera(s,angles[0],false),true);
        size_t diff=0,peak=0,covered=0;
        for(int i=0;i<(stove?6:3);++i){
            Words image;
            r.draw(in,mode,camera(s,angles[i%3],i>=3),false,&image);
            if(!round && !k)reference[i]=image;
            auto &control=reference[i];
            for(unsigned j=0;j<side*side;++j) {
                if(control[j]!=control[0])covered++;
                if(control[j]==image[j])continue;
                diff++;
                for(int b=0;b<32;b+=8){
                    int mismatch=int((control[j]>>b)&255)-int((image[j]>>b)&255);
                    peak=std::max(peak,size_t(std::abs(mismatch)));
                }
            }
            // Exact ID probes apply to flat faces. The grid interpolates
            // material colours and normals across each triangle.
            if(!round && !k && !i) {
                std::ofstream f(base/("ren-"+scene+".ppm"),std::ios::binary);
                f<<"P6\n"<<side<<" "<<side<<"\n255\n";
                for(auto c:image)f.write(reinterpret_cast<const char *>(&c),3);
                check(bool(f));
            }
        }
        check(covered>10000);
        if(diff) std::cerr<<scene<<" "<<modes[mode]<<" mismatch count="<<diff<<" peak="<<peak<<"\n";
        check(stove?!diff:peak<=1);
        for(int i=-8;i<48;++i){
            auto t=r.draw(in,mode,camera(s,angles[0]+i*.002,false),false);
            if(i<0)continue;
            std::cout<<scene<<','<<modes[mode]<<','<<round<<','<<i<<','<<sourceUs<<','<<s.extractionUs<<','<<s.bytes()<<','
                 <<in.data.size()*4<<','<<in.indices.size()*4<<','<<r.gpu.bytes<<','<<r.staging.bytes<<','<<r.common()
                 <<','<<build<<','<<allocation<<','<<stage<<','<<initial.gpuCopy<<','<<initial.gpu<<','<<diff<<','<<peak<<','<<covered
                 <<','<<t.encode<<','<<t.submit<<','<<t.wait<<','<<t.gpu<<'\n';
        }
    }
}
}
#ifdef ASLW_DIAGNOSTICS
#include <filesystem>
namespace clearing::ui {
std::string checkFaces(const fs::path &dir,const fs::path &asset) {
    Raster r;
    r.init(dir);
    std::array<unsigned,2> coverage{};
    for(unsigned test=0;test<2;++test) {
        Source s=test?landscape(-58,-63):stove(true,asset);
        Words reference;
        for(int j=0;j<3;++j) {
            int mode=int(test)*3+j;
            auto in=prepare(s,mode);
            r.reserve(in);
            r.stage(in);
            Words result;
            r.draw(in,mode,camera(s,1.08,false),true);
            r.draw(in,mode,camera(s,1.08,false),false,&result);
            if(!j)reference=result;
            check(reference.size()==result.size());
            for(size_t i=0;i<result.size();++i) {
                if(!j)coverage[test]+=result[i]!=reference[0];
                for(unsigned b=0;b<32;b+=8) {
                    int delta=int((reference[i]>>b)&255)-int((result[i]>>b)&255);
                    check(std::abs(delta)<=int(test));
                }
            }
        }
        check(coverage[test]>1000);
    }
    return "3 Vulkan layouts per scene\nCut stove    "+std::to_string(coverage[0])+
        " pixels    exact\nTerrain    "+std::to_string(coverage[1])+" pixels    within 1 level";
}
}
#else
int main(int argc,char **argv)try{
    fs::path dir=argc>1?fs::path(argv[1]):fs::absolute(argv[0]).parent_path();
    Raster r;
    r.init(dir);
#ifdef REN_SURVEY
    if(argc>=3) {
        for(int i=2;i<argc;i++)surveyTrial(r,argv[i],dir/("ren-site-"+std::to_string(i-1)+".ppm"));
        return 0;
    }
#endif
    std::cout<<"scene,mode,round,sample,source_us,extract_us,source_B,data_B,index_B,geometry_alloc_B,stage_alloc_B,common_alloc_B,"
                "build_us,allocate_us,stage_us,copy_gpu_us,first_gpu_us,diff_pixels,max_byte_error,covered,encode_us,submit_us,wait_us,draw_gpu_us\n";
    auto run=[&](std::string name,auto make){
        auto t=Clock::now();
        auto source=make();
        benchmark(r,source,dir,name,us(t));
    };
    run("stove",[]{return stove(false);});
    run("cut",[]{return stove(true);});
    run("grass",[]{return landscape(-139,-261);});
    run("scarp",[]{return landscape(-58,-63);});
    run("bed",[]{return landscape(-175,546);});
}catch(const std::exception &e){
    std::cerr<<e.what()<<'\n';
    return 1;
}
#endif
