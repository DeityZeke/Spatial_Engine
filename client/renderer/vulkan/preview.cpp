#include "preview.hpp"
#include "terrain_frame.hpp"
#include "regions.hpp"
#include <bit>
#include "grid_encoding.hpp"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define VK_USE_PLATFORM_WIN32_KHR
#include <vulkan/vulkan.h>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <optional>
#include <string_view>

namespace preview {
using namespace spatial;
namespace {
void check(VkResult r) {
    if (r != VK_SUCCESS)
        throw std::runtime_error("Vulkan error " + std::to_string(r));
}
struct F3 {
    float x, y, z;
    void set(Vec v) {
        x = float(v.x);
        y = float(v.y);
        z = float(v.z);
    }
};
struct Node {
    F3 low;
    unsigned end;
    F3 high;
    unsigned color;
    F3 a;
    unsigned triangle;
    F3 b;
    unsigned pad;
    F3 c;
    unsigned pad2;
};
static_assert(sizeof(Node) == 80 && sizeof(Camera) == 128 && sizeof(Cloud) == 32 && sizeof(WindTrail) == 48);
constexpr size_t maxTrails = 16, trailBytes = maxTrails * sizeof(WindTrail);
constexpr size_t installationBytes=sizeof(TerrainInstallation::Header)
    + TerrainInstallation::capacity*sizeof(TerrainInstallation::Node);
using Basis = std::array<float, 4>;
constexpr size_t maxNodes = 65536;
struct Primitive {
    Box bounds;
    const Item *item;
};
Box bounds(Box b) {
    return b;
}
Box bounds(GridBox g) {
    return g.bounds();
}
Box bounds(Triangle t) {
    auto a = t.a, b = t.b, c = t.c;
    Vec e{.00001, .00001, .00001};
    return {Vec{std::min({a.x, b.x, c.x}), std::min({a.y, b.y, c.y}), std::min({a.z, b.z, c.z})} - e,
            Vec{std::max({a.x, b.x, c.x}), std::max({a.y, b.y, c.y}), std::max({a.z, b.z, c.z})} + e};
}
// Preorder escape indices let a shader skip a subtree without a stack.
void bake(std::vector<Node> &out, std::span<Primitive> p) {
    auto [lo, hi] = p.front().bounds;
    for (auto &v : p) {
        auto [a, b] = v.bounds;
        lo = {std::min(lo.x, a.x), std::min(lo.y, a.y), std::min(lo.z, a.z)};
        hi = {std::max(hi.x, b.x), std::max(hi.y, b.y), std::max(hi.z, b.z)};
    }
    size_t index = out.size();
    Node node{};
    node.low.set(lo);
    node.high.set(hi);
    out.push_back(node);
    if (p.size() == 1) {
        auto &item = *p[0].item;
        node.color = item.color;
        if (auto t = std::get_if<Triangle>(&item.shape)) {
            node.triangle = 1;
            node.a.set(t->a);
            node.b.set(t->b - t->a);
            node.c.set(t->c - t->a);
        }
    } else {
        Vec size = hi - lo;
        int axis = size.x > size.y ? 0 : 1;
        if (size.z > size[axis])
            axis = 2;
        size_t mid = p.size() / 2;
        auto center = [axis](Primitive a) { return (a.bounds.lo + a.bounds.hi)[axis]; };
        std::nth_element(p.begin(), p.begin() + mid, p.end(),
                         [&](Primitive a, Primitive b) { return center(a) < center(b); });
        bake(out, p.first(mid));
        bake(out, p.subspan(mid));
    }
    node.end = unsigned(out.size());
    out[index] = node;
}
} // namespace
struct Vulkan::Device {
    struct Published {
        ScenePage page;
        unsigned root;
        Box bounds;
    };
    std::vector<Published> pages;
    size_t nodeCapacity=maxNodes;
    size_t sampleCount{};
    unsigned gridBits{};
    bool hasSecond = false;
    size_t fixedNodes = 0;
    bool hasPart = false;
    VkInstance instance{};
    VkPhysicalDevice gpu{};
    VkDevice dev{};
    VkQueue queue{};
    VkDescriptorSetLayout layout{};
    VkPipelineLayout pipelineLayout{};
    VkPipeline pipeline{},binPipeline{};
    VkShaderModule binModule{};
    unsigned binGroups{};
    VkDeviceSize binBytes{};
    VkShaderModule shader{};
    VkDescriptorPool descriptors{};
    VkDescriptorSet set{};
    VkCommandPool pool{};
    VkCommandBuffer cmd{};
    struct Storage {
        VkBuffer handle{};
        VkDeviceMemory memory{};
        void *data{};
    } buffers[6];
    #include "visibility.inl"
    size_t allocated{}, localBytes{}, nodeBytes{}, reservedBytes{};
    #include "presentation.inl"
    #include "raster.inl"
    bool immutable{},pull{};
    size_t wordAllocation{};
    bool wordLocal{};
    std::optional<TerrainFrame> terrain;
    void init(const char *path, HWND window, std::span<const uint32_t> storage,const char *prefix,size_t pageWords,ScreenPass bins) {
        auto startup=std::getenv("SPATIAL_STARTUP");
        bool timing=startup && std::string_view(startup)=="1" &&
            (std::string_view(path).ends_with("terrain.spv") || std::string_view(path).ends_with("shared.spv") ||
             std::string_view(path).ends_with("geography.spv"));
        auto mark=[&]{return timing?Clock::now():Clock::time_point{};};
        auto begin=mark();
        pull=pageWords!=0;
        // A page-only compute client may publish the entire buffer. Mesh
        // pull still requires its immutable source before any draws.
        if(pull && prefix && storage.empty()) throw std::invalid_argument("Missing page source");
        immutable = pull || !storage.empty();
        VkInstanceCreateInfo instanceInfo{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        const char *extensions[]{VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME};
        if (window) {
            instanceInfo.enabledExtensionCount = 2;
            instanceInfo.ppEnabledExtensionNames = extensions;
        }
        check(vkCreateInstance(&instanceInfo, nullptr, &instance));
        if (window) {
            VkWin32SurfaceCreateInfoKHR info{VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR};
            info.hinstance = GetModuleHandle(nullptr);
            info.hwnd = window;
            check(vkCreateWin32SurfaceKHR(instance, &info, nullptr, &surface));
            hwnd = window;
        }
        unsigned count = 0, family = 0;
        check(vkEnumeratePhysicalDevices(instance, &count, nullptr));
        std::vector<VkPhysicalDevice> devices(count);
        check(vkEnumeratePhysicalDevices(instance, &count, devices.data()));
        for (auto candidate : devices) {
            VkPhysicalDeviceProperties props;
            vkGetPhysicalDeviceProperties(candidate, &props);
            if (gpu && props.deviceType != VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
                continue;
            unsigned n = 0;
            vkGetPhysicalDeviceQueueFamilyProperties(candidate, &n, nullptr);
            std::vector<VkQueueFamilyProperties> families(n);
            vkGetPhysicalDeviceQueueFamilyProperties(candidate, &n, families.data());
            for (unsigned j = 0; j < n; j++)
                if (families[j].queueFlags & VK_QUEUE_COMPUTE_BIT) {
                    if(prefix && !(families[j].queueFlags&VK_QUEUE_GRAPHICS_BIT)) continue;
                    if (surface) {
                        VkBool32 supported{};
                        check(vkGetPhysicalDeviceSurfaceSupportKHR(candidate,j,surface,&supported));
                        if (!supported || !(families[j].queueFlags & VK_QUEUE_GRAPHICS_BIT))
                            continue;
                    }
                    timestampBits = families[j].timestampValidBits;
                    gpu = candidate;
                    family = j;
                    break;
                }
        }
        if (!gpu)
            throw std::runtime_error("A Vulkan compute queue is required");
        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(gpu, &props);
        period = props.limits.timestampPeriod;
        if (storage.size_bytes() > props.limits.maxStorageBufferRange ||
            pageWords>(props.limits.maxStorageBufferRange-storage.size_bytes())/4)
            throw std::length_error("Preview storage exceeds device limit");
        std::cout << "Vulkan: " << props.deviceName << std::endl;
        float priority = 1;
        VkDeviceQueueCreateInfo q{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        q.queueFamilyIndex = family;
        q.queueCount = 1;
        q.pQueuePriorities = &priority;
        VkDeviceCreateInfo create{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        create.queueCreateInfoCount = 1;
        create.pQueueCreateInfos = &q;
        VkPhysicalDeviceFeatures features{};
        if(modular) {
            VkPhysicalDeviceFeatures support{};
            vkGetPhysicalDeviceFeatures(gpu,&support);
            indirect=support.multiDrawIndirect && support.drawIndirectFirstInstance &&
                     props.limits.maxDrawIndirectCount>=instanceLimit;
            features.multiDrawIndirect=features.drawIndirectFirstInstance=indirect;
            create.pEnabledFeatures=&features;
        }
        const char *swap = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
        if (surface) {
            create.enabledExtensionCount = 1;
            create.ppEnabledExtensionNames = &swap;
        }
        check(vkCreateDevice(gpu, &create, nullptr, &dev));
        vkGetDeviceQueue(dev, family, 0, &queue);
        VkPhysicalDeviceMemoryProperties mem;
        vkGetPhysicalDeviceMemoryProperties(gpu, &mem);
        auto deviceReady=mark();
        initPresentation(mem);
        auto presentationReady=mark();
        VkDescriptorSetLayoutBinding bindings[7]{};
        VkDescriptorBufferInfo infos[6]{};
        for (unsigned i = 0; i < (modular?6u:5u); i++) {
            Storage &b = buffers[i];
            VkBufferCreateInfo buffer{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
            buffer.size = i == 5 ? visibilitySize : i == 4   ? (surface ? (pixelCount + hudHeader) * 4 : 4)
                          : i == 3 ? sizeof(FieldCell) * 4096 + 16
                          : i == 2 ? sizeof(Basis) + trailBytes + (pull && !prefix ? installationBytes :
                                     maxClouds * sizeof(Cloud) + (modular ? sizeof(Camera) : 0))
                          : i      ? (immutable ? storage.size_bytes()+4*pageWords : nodeCapacity * sizeof(Node))
                                   : width * height * (terrain ? 8 : 4);
            buffer.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
            if(i==3 && bins.shader) {
                binGroups=bins.groups;
                binBytes=VkDeviceSize((width+bins.tile-1)/bins.tile)*((height+bins.tile-1)/bins.tile)
                         *bins.wordsPerTile*sizeof(uint32_t);
                if(binBytes>props.limits.maxStorageBufferRange)
                    throw std::invalid_argument("Screen tiles exceed device storage range");
                buffer.size=std::max(buffer.size,binBytes);
                buffer.usage|=VK_BUFFER_USAGE_TRANSFER_DST_BIT;
            }
            if(i==5) buffer.usage|=VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT;
            if (pull && i==1) buffer.usage|=VK_BUFFER_USAGE_INDEX_BUFFER_BIT |
                VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
            if (surface && i == 0)
                buffer.usage |= VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
            if (surface && i == 4)
                buffer.usage |= VK_BUFFER_USAGE_TRANSFER_DST_BIT;
            check(vkCreateBuffer(dev, &buffer, nullptr, &b.handle));
            VkMemoryRequirements req;
            vkGetBufferMemoryRequirements(dev, b.handle, &req);
            VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
            alloc.allocationSize = req.size;
            unsigned flags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
            bool output = surface && !i;
            if (output)
                flags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
            unsigned preferred = i || output ? VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT : VK_MEMORY_PROPERTY_HOST_CACHED_BIT;
            // All-frame verification reads back through the HUD staging
            // buffer. Avoid thousands of uncached PCIe reads per image.
            if (((prefix || std::getenv("SPATIAL_ROUTE_VERIFY")) && i==4) || i==5)
                preferred=VK_MEMORY_PROPERTY_HOST_CACHED_BIT;
            unsigned choice = mem.memoryTypeCount;
            for (unsigned j = 0; j < mem.memoryTypeCount; ++j) {
                unsigned supported = mem.memoryTypes[j].propertyFlags;
                if (!(req.memoryTypeBits & (1u << j)) || (supported & flags) != flags)
                    continue;
                choice = j;
                if (supported & preferred)
                    break;
            }
            if (choice == mem.memoryTypeCount)
                throw std::runtime_error("No compatible coherent memory");
            alloc.memoryTypeIndex = choice;
            check(vkAllocateMemory(dev, &alloc, nullptr, &b.memory));
            allocated+=req.size;
            if (mem.memoryTypes[choice].propertyFlags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)
                localBytes += req.size;
            check(vkBindBufferMemory(dev, b.handle, b.memory, 0));
            if (!output)
                check(vkMapMemory(dev, b.memory, 0, req.size, 0, &b.data));
            if (i == 4)
                std::memset(b.data,0,4);
            if (i == 1 && immutable) {
                nodeBytes = storage.size_bytes();
                reservedBytes = size_t(buffer.size);
                wordAllocation=req.size;
                wordLocal=(mem.memoryTypes[choice].propertyFlags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)!=0;
                if(pull) indexCount=reservedBytes/4;
                if(nodeBytes)std::memcpy(b.data,storage.data(),nodeBytes);
            }
            bindings[i] = {i, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
            infos[i] = {b.handle, 0, buffer.size};
        }
        VkDescriptorSetLayoutCreateInfo info{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        if (prefix) {
            makePass();
            stages|=VK_SHADER_STAGE_VERTEX_BIT;
            bindings[3].stageFlags=stages;
            if(pull) bindings[1].stageFlags=stages;
            bindings[5]={5,VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,1,VK_SHADER_STAGE_COMPUTE_BIT,nullptr};
        }
        if(modular) {
            bindings[6]={6,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,stages,nullptr};
            std::memset(header(),0,32);
        }
        info.bindingCount = modular?7:prefix ? 6 : 5;
        info.pBindings = bindings;
        check(vkCreateDescriptorSetLayout(dev, &info, nullptr, &layout));
        VkDescriptorPoolSize size[]{{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,modular?6u:5u},{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,1}};
        VkDescriptorPoolCreateInfo dp{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        dp.maxSets = 1;
        dp.poolSizeCount = prefix ? 2 : 1;
        dp.pPoolSizes = size;
        check(vkCreateDescriptorPool(dev, &dp, nullptr, &descriptors));
        VkDescriptorSetAllocateInfo ds{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        ds.descriptorPool = descriptors;
        ds.descriptorSetCount = 1;
        ds.pSetLayouts = &layout;
        check(vkAllocateDescriptorSets(dev, &ds, &set));
        VkWriteDescriptorSet writes[7]{};
        for (unsigned i = 0; i < 5; i++) {
            writes[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            writes[i].dstSet = set;
            writes[i].dstBinding = i;
            writes[i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
            writes[i].descriptorCount = 1;
            writes[i].pBufferInfo = &infos[i];
        }
        VkDescriptorImageInfo view{VK_NULL_HANDLE,visibility.view,VK_IMAGE_LAYOUT_GENERAL};
        writes[5]={VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,nullptr,set,5,0,1,VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,&view};
        if(modular) writes[6]={VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,nullptr,set,6,0,1,
                               VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,nullptr,&infos[5],nullptr};
        vkUpdateDescriptorSets(dev, info.bindingCount, writes, 0, nullptr);
        VkPushConstantRange range{stages, 0, sizeof(Camera)};
        VkPipelineLayoutCreateInfo pl{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        pl.setLayoutCount = 1;
        pl.pSetLayouts = &layout;
        pl.pushConstantRangeCount = 1;
        pl.pPushConstantRanges = &range;
        check(vkCreatePipelineLayout(dev, &pl, nullptr, &pipelineLayout));
        auto layoutReady=mark();
        shader=moduleFrom(path);
        auto moduleReady=mark();
        if (prefix) makeRaster(prefix);
        if (indirect) makeCull(prefix);
        VkComputePipelineCreateInfo cp{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        cp.layout = pipelineLayout;
        cp.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        cp.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        cp.stage.module = shader;
        cp.stage.pName = "main";
        VkSpecializationMapEntry tile{0,0,sizeof(bins.tile)};
        VkSpecializationInfo sizeInfo{1,&tile,sizeof(bins.tile),&bins.tile};
        auto pipelineStart=mark();
        if(bins.shader) {
            binModule=moduleFrom(bins.shader);
            cp.stage.pSpecializationInfo=&sizeInfo;
            cp.stage.module=binModule;
            check(vkCreateComputePipelines(dev,VK_NULL_HANDLE,1,&cp,nullptr,&binPipeline));
            cp.stage.module=shader;
        }
        check(vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1, &cp, nullptr, &pipeline));
        auto pipelineReady=mark();
        VkCommandPoolCreateInfo poolInfo{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        poolInfo.queueFamilyIndex = family;
        check(vkCreateCommandPool(dev, &poolInfo, nullptr, &pool));
        VkCommandBufferAllocateInfo cb{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        cb.commandPool = pool;
        cb.commandBufferCount = 1;
        cb.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        check(vkAllocateCommandBuffers(dev, &cb, &cmd));
        if(timing) {
            auto elapsed=[](auto a,auto b){return std::chrono::duration<double,std::milli>(b-a).count();};
            auto ready=mark();
            // Wall time inside the driver call. A driver may reuse prior
            // work or defer compilation beyond pipeline creation.
            std::cout<<"Startup Vulkan device_ms="<<elapsed(begin,deviceReady)
                     <<" presentation_ms="<<elapsed(deviceReady,presentationReady)
                     <<" buffers_layout_ms="<<elapsed(presentationReady,layoutReady)
                     <<" read_module_ms="<<elapsed(layoutReady,moduleReady)
                     <<" compute_pipeline_ms="<<elapsed(pipelineStart,pipelineReady)
                     <<" commands_ms="<<elapsed(pipelineReady,ready)<<std::endl;
        }
    }
    ~Device() {
        if (dev) {
            vkDeviceWaitIdle(dev);
            destroyPresentation();
            destroyRaster();
            vkDestroyPipeline(dev,cull,nullptr);
            vkDestroyShaderModule(dev,cullShader,nullptr);
            vkDestroyCommandPool(dev, pool, nullptr);
            vkDestroyPipeline(dev,binPipeline,nullptr);
            vkDestroyShaderModule(dev,binModule,nullptr);
            vkDestroyPipeline(dev, pipeline, nullptr);
            vkDestroyShaderModule(dev, shader, nullptr);
            vkDestroyPipelineLayout(dev, pipelineLayout, nullptr);
            vkDestroyDescriptorPool(dev, descriptors, nullptr);
            vkDestroyDescriptorSetLayout(dev, layout, nullptr);
            for (auto b : buffers) {
                if (b.data)
                    vkUnmapMemory(dev, b.memory);
                vkDestroyBuffer(dev, b.handle, nullptr);
                vkFreeMemory(dev, b.memory, nullptr);
            }
            vkDestroyDevice(dev, nullptr);
        }
        if (surface)
            vkDestroySurfaceKHR(instance, surface, nullptr);
        if (instance)
            vkDestroyInstance(instance, nullptr);
    }
};
Vulkan::Vulkan(const char *path, void *window, std::span<const uint32_t> storage,const char *prefix,size_t pageWords,bool modular,size_t primitiveCapacity,Presentation policy,Retention retention,ScreenPass bins)
    : device(std::make_unique<Device>()) {
    if(modular && (!prefix || pageWords || !storage.empty())) throw std::invalid_argument("Invalid modular scene");
    if(primitiveCapacity<maxNodes/2 || primitiveCapacity>65536) throw std::invalid_argument("Invalid preview capacity");
    device->nodeCapacity=primitiveCapacity*2;
    device->modular=modular;
    device->requested=window?policy:Presentation::cpu;
    if(retention==Retention::terrain) {
        if(!window || !pageWords || prefix || modular)throw std::invalid_argument("Invalid retained terrain pipeline");
        device->terrain.emplace();
    }
    if(bins.shader && (!pageWords || prefix || modular || !bins.groups || bins.groups>65535 ||
                       !bins.wordsPerTile || (bins.tile!=8 && bins.tile!=16 && bins.tile!=32)))
        throw std::invalid_argument("Invalid screen candidate pass");
    device->init(path, static_cast<HWND>(window),storage,prefix,pageWords,bins);
}
size_t Vulkan::place(std::span<const Instance> instances) { return device->place(instances); }
bool Vulkan::indirect() const { return device->indirect; }
void Vulkan::visibility(Visibility v) {
    if(v>Visibility::region64 || (!device->indirect && (v==Visibility::gpu || v==Visibility::detail)))
        throw std::logic_error("Visibility method unavailable");
    device->mode=v;
}
void Vulkan::uploadWords(std::span<const Write> writes) {
    auto &d=*device;
    d.retire();
    for(auto &w:writes)
        if(!d.pull || w.first<d.nodeBytes/4 || w.first>d.indexCount || w.words.size()>d.indexCount-w.first)
            throw std::out_of_range("Invalid page write");
    if(d.terrain && !writes.empty())d.terrain->invalidate();
    for(auto &w:writes) if(!w.words.empty())
        std::memcpy(static_cast<uint32_t *>(d.buffers[1].data)+w.first,w.words.data(),w.words.size_bytes());
}
Vulkan::WordStats Vulkan::publishWords(WordBatch batch,const std::function<void()> &accept) {
    if(device->terrain)throw std::logic_error("Retained terrain uses fixed word pages");
    auto &d=*device;
    d.retire();
    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(d.gpu,&props);
    if(!d.pull || !batch.tailWords ||
       batch.tailWords>(props.limits.maxStorageBufferRange-d.nodeBytes)/4)
        throw std::length_error("Page allocation exceeds device limit");
    size_t words=d.nodeBytes/4+batch.tailWords;
    for(auto &w:batch.writes)
        if(w.first<d.nodeBytes/4 || w.first>words || w.words.size()>words-w.first)
            throw std::length_error("Page write exceeds staged buffer");
    auto samples=batch.samples;
    auto changed=batch.sampleIndices;
    if(samples.size_bytes()>4096*sizeof(FieldCell) || (!changed.empty() &&
        (samples.size()!=d.sampleCount || std::any_of(changed.begin(),changed.end(),
         [&](unsigned i){return i>=samples.size();}))))
        throw std::length_error("Invalid placement update");
    WordStats s{words*4,d.wordAllocation,d.wordAllocation};
    auto &active=d.buffers[1];
    Device::Storage staged;
    bool local=false;
    try {
        if(s.reserved!=d.reservedBytes) {
            VkBufferCreateInfo b{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
            b.size=s.reserved;
            b.usage=VK_BUFFER_USAGE_STORAGE_BUFFER_BIT|VK_BUFFER_USAGE_INDEX_BUFFER_BIT|
                    VK_BUFFER_USAGE_TRANSFER_SRC_BIT|VK_BUFFER_USAGE_TRANSFER_DST_BIT;
            check(vkCreateBuffer(d.dev,&b,nullptr,&staged.handle));
            VkMemoryRequirements req;
            vkGetBufferMemoryRequirements(d.dev,staged.handle,&req);
            VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
            s.allocation=alloc.allocationSize=req.size;
            VkPhysicalDeviceMemoryProperties mem;
            vkGetPhysicalDeviceMemoryProperties(d.gpu,&mem);
            constexpr auto required=VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
            alloc.memoryTypeIndex=d.memoryType(req.memoryTypeBits,required);
            for(unsigned i=0;i<mem.memoryTypeCount;++i) {
                constexpr auto preferred=required|VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
                if((req.memoryTypeBits&(1u<<i)) && (mem.memoryTypes[i].propertyFlags&preferred)==preferred) {
                    alloc.memoryTypeIndex=i;
                    local=true;
                    break;
                }
            }
            check(vkAllocateMemory(d.dev,&alloc,nullptr,&staged.memory));
            check(vkBindBufferMemory(d.dev,staged.handle,staged.memory,0));
            check(vkMapMemory(d.dev,staged.memory,0,req.size,0,&staged.data));
            // New paths rebuild the entire tail. Incremental changes retain
            // stable absolute addresses for the other placements.
            s.copied=batch.rebuild?d.nodeBytes:std::min(d.reservedBytes,s.reserved);
            // Avoid reading device-local, write-combined pages on the CPU.
            // This infrequent resize completes before committing an edit.
            check(vkResetCommandBuffer(d.cmd,0));
            VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
            begin.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
            check(vkBeginCommandBuffer(d.cmd,&begin));
            VkBufferCopy copy{0,0,s.copied};
            vkCmdCopyBuffer(d.cmd,active.handle,staged.handle,1,&copy);
            VkMemoryBarrier visible{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
            visible.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;
            visible.dstAccessMask=VK_ACCESS_MEMORY_READ_BIT;
            vkCmdPipelineBarrier(d.cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                                 0,1,&visible,0,nullptr,0,nullptr);
            check(vkEndCommandBuffer(d.cmd));
            VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
            submit.commandBufferCount=1;
            submit.pCommandBuffers=&d.cmd;
            check(vkQueueSubmit(d.queue,1,&submit,VK_NULL_HANDLE));
            check(vkQueueWaitIdle(d.queue));
        }
        accept();
    } catch(...) {
        d.release(staged);
        throw;
    }
    // Nothing fallible after accepting the host change. Raster and compute
    // share the same descriptor set and the next draw rebinds the indices.
    auto dest=static_cast<uint32_t *>(staged.handle?staged.data:active.data);
    for(auto &w:batch.writes)if(!w.words.empty())
        std::memcpy(dest+w.first,w.words.data(),w.words.size_bytes());
    if(!samples.empty()) {
        auto poses=static_cast<float *>(d.buffers[3].data);
        if(changed.empty()) {
            s.sampleBytes=samples.size_bytes();
            std::memcpy(poses,samples.data(),s.sampleBytes);
            d.sampleCount=samples.size();
        } else {
            s.sampleBytes=changed.size()*sizeof(float);
            for(auto i:changed)std::memcpy(poses+i,samples.data()+i,sizeof(float));
        }
    }
    if(staged.handle) {
        VkDescriptorBufferInfo info{staged.handle,0,s.reserved};
        VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,nullptr,d.set,1,0,1,
                                   VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,nullptr,&info};
        vkUpdateDescriptorSets(d.dev,1,&write,0,nullptr);
        d.release(active);
        active=staged;
        d.allocated=d.allocated-d.wordAllocation+s.allocation;
        d.localBytes=d.localBytes-(d.wordLocal?d.wordAllocation:0)+(local?s.allocation:0);
        d.wordLocal=local;
        d.wordAllocation=s.allocation;
        d.reservedBytes=s.reserved;
        d.indexCount=words;
    }
    return s;
}
void Vulkan::uploadMesh(const Indexed &m) { device->uploadMesh(m); }
bool Vulkan::direct() const { return device->surface != VK_NULL_HANDLE; }
Presentation Vulkan::policy() const {return device->effective;}
FrameStats Vulkan::retire() { return device->retire(); }
void Vulkan::present(std::span<std::uint32_t> overlay, bool capture) { device->present(overlay,capture); }
Vulkan::~Vulkan() = default;
size_t Vulkan::allocatedBytes() const {return device->allocated;}
size_t Vulkan::upload(const Scene &scene, const Scene *second, Packing packing,
                      std::span<const Scene *const> additional) {
    if (device->immutable) throw std::logic_error("Immutable preview storage");
    device->retire();
    if (!additional.empty() && (!second || packing != Packing::standard))
        throw std::invalid_argument("extra placements require a standard hierarchy");
    const size_t limit=device->nodeCapacity;
    if (scene.items.empty() || scene.items.size() > limit / 2 ||
        (second && (second->items.empty() || second->items.size() > limit / 2 - scene.items.size())))
        throw std::length_error("preview primitive limit");
    std::vector<Primitive> p;
    for (auto &item : scene.items)
        p.push_back({std::visit([](auto &a) { return bounds(a); }, item.shape), &item});
    std::vector<Node> nodes;
    bake(nodes, p);
    if (second) {
        p.clear();
        for (auto &item : second->items)
            p.push_back({std::visit([](auto &a) { return bounds(a); }, item.shape), &item});
        bake(nodes, p);
    }
    for (auto extra : additional) {
        if (!extra || extra->items.empty() || extra->items.size() > (limit - nodes.size()) / 2)
            throw std::length_error("extra preview hierarchy");
        p.clear();
        for (auto &item : extra->items)
            p.push_back({std::visit([](auto &a) { return bounds(a); }, item.shape), &item});
        bake(nodes, p);
    }
    size_t bytes = nodes.size() * sizeof(Node);
    unsigned gridBits = 0;
    if (packing != Packing::standard) {
        std::vector<GridBox> bounds;
        for (auto scenePtr : {&scene, second})
            if (scenePtr)
                for (auto &item : scenePtr->items) {
                    auto g = std::get_if<GridBox>(&item.shape);
                    if (!g)
                        throw std::invalid_argument("packing requires a grid-only allocation");
                    bounds.push_back(*g);
                }
        auto encoding = GridEncoding::choose(bounds, packing == Packing::adaptive);
        if (!encoding)
            throw std::range_error("grid extent exceeds allocation");
        gridBits = encoding->bits;
        std::vector<unsigned> words;
        words.reserve(4 + nodes.size() * (gridBits == 8 ? 4 : 5));
        for (auto cell : encoding->origin)
            words.push_back(std::bit_cast<unsigned>(float(cell * pitch)));
        words.push_back(std::bit_cast<unsigned>(float(encoding->stride * pitch)));
        // The baseline BVH is baked with float bounds. Reject any input for
        // which either baking or the shader's local reconstruction loses bits.
        auto encode = [&](Vec p) {
            auto value = encoding->encode(p);
            for (int i = 0; i < 3; i++)
                if (float(encoding->origin[i] * pitch) + float(value[i]) * float(encoding->stride * pitch) !=
                    p[i])
                    throw std::range_error("inexact local grid decode");
            return value;
        };
        for (auto &g : bounds) {
            encode(g.bounds().lo);
            encode(g.bounds().hi);
        }
        for (auto &node : nodes) {
            auto a = encode({node.low.x, node.low.y, node.low.z});
            auto b = encode({node.high.x, node.high.y, node.high.z});
            words.push_back(node.end);
            words.push_back(node.color);
            if (gridBits == 8) {
                for (auto v : {a, b})
                    words.push_back(v[0] | (v[1] << 8) | (v[2] << 16));
            } else
                for (int i = 0; i < 3; i++)
                    words.push_back(a[i] | (b[i] << 16));
        }
        bytes = words.size() * sizeof(unsigned);
        std::memcpy(device->buffers[1].data, words.data(), bytes);
    } else
        std::memcpy(device->buffers[1].data, nodes.data(), bytes);
    device->gridBits = gridBits;
    device->pages.clear();
    device->hasSecond = second != nullptr;
    device->fixedNodes = nodes.size();
    device->reservedBytes = device->nodeBytes = bytes;
    device->hasPart = false;
    return bytes;
}
size_t Vulkan::uploadPages(std::span<const ScenePage> pages) {
    if (device->immutable) throw std::logic_error("Immutable preview storage");
    // Root directory followed by independent ranges of preorder nodes. A
    // translation only changes the directory.
    device->retire();
    auto &d = *device;
    if (pages.empty() || pages.size() > maxNodes / 2)
        throw std::length_error("preview page count");
    size_t offset = 2 * pages.size();
    std::vector<Device::Published> next;
    std::vector<Item> entries;
    std::vector<std::pair<unsigned, std::vector<Node>>> updates;
    bool changed = pages.size() != d.pages.size();
    auto stage = [&](const std::vector<Item> &items, unsigned root) -> std::vector<Node> & {
        std::vector<Primitive> primitives;
        primitives.reserve(items.size());
        for (auto &item : items)
            primitives.push_back({std::visit([](auto &a) { return bounds(a); }, item.shape), &item});
        auto &nodes = updates.emplace_back(root, std::vector<Node>{}).second;
        nodes.reserve(2 * items.size() - 1);
        bake(nodes, primitives);
        for (auto &node : nodes)
            node.end += root;
        return nodes;
    };
    for (size_t i = 0; i < pages.size(); ++i) {
        auto &page = pages[i];
        if (!page.capacity || page.capacity > (maxNodes - offset) / 2)
            throw std::length_error("preview page capacity");
        if (!std::isfinite(length(page.translation)))
            throw std::invalid_argument("invalid preview translation");
        auto &slot = next.emplace_back(Device::Published{page, unsigned(offset), {}});
        offset += page.capacity * 2;
        auto old = i < d.pages.size() ? &d.pages[i] : nullptr;
        if (!page.scene) {
            changed |= old && bool(old->page.scene);
            continue;
        }
        const auto &items = page.scene->items;
        if (items.empty() || items.size() > page.capacity || !page.scene->unavailable.empty())
            throw std::length_error("incomplete or oversized preview page");
        if (old && old->root == slot.root && old->page.scene &&
            (old->page.scene == page.scene || old->page.scene->items == items)) {
            slot.bounds = old->bounds;
            changed |= old->page.translation != page.translation;
        } else {
            const auto &root = stage(items, slot.root).front();
            slot.bounds = {{root.low.x, root.low.y, root.low.z}, {root.high.x, root.high.y, root.high.z}};
            changed = true;
        }
        // Round the enclosing float box outwards to avoid losing thin triangles.
        auto translate = [&](Vec p, float sign) {
            auto v = p + page.translation;
            auto pad = [sign](double x) {
                float rounded = float(x);
                if (!std::isfinite(rounded))
                    throw std::invalid_argument("page outside float range");
                return std::nextafter(rounded, sign * std::numeric_limits<float>::infinity());
            };
            return Vec{pad(v.x), pad(v.y), pad(v.z)};
        };
        entries.push_back({0, Box{translate(slot.bounds.lo, -1), translate(slot.bounds.hi, 1)}, unsigned(i + 1)});
    }
    if (entries.empty())
        throw std::invalid_argument("no visible preview pages");
    if (!changed)
        return 0;
    auto &directory = stage(entries, 0);
    for (auto &node : directory) {
        if (!node.color)
            continue;
        auto &slot = next.at(node.color - 1);
        node.a.set(slot.page.translation);
        node.color = slot.root;
    }
    // No publication until every slot and directory entry has succeeded.
    size_t bytes = 0;
    for (auto &[root, nodes] : updates) {
        auto size = nodes.size() * sizeof(Node);
        std::memcpy(static_cast<char *>(d.buffers[1].data) + root * sizeof(Node), nodes.data(), size);
        bytes += size;
    }
    d.pages.swap(next);
    d.reservedBytes = offset*sizeof(Node);
    d.nodeBytes = directory.size()*sizeof(Node);
    for (auto &page : pages)
        if (page.scene)
            d.nodeBytes += (2*page.scene->items.size()-1)*sizeof(Node);
    d.gridBits = 0;
    d.hasSecond = d.hasPart = false;
    d.fixedNodes = 0;
    return bytes;
}
size_t Vulkan::uploadLights(const spatial::LightField &field,unsigned method) {
    static_assert(spatial::LightField::pitch==4);
    constexpr size_t slots=40;
    auto &d=*device;
    auto lights=field.sources();
    auto a=field.starts(),b=field.indices();
    size_t bytes=32+slots*sizeof(spatial::PointLight)+a.size_bytes()+b.size_bytes();
    if(!d.modular || d.sampleCount!=constructionFloats || method>2 || lights.size()>slots ||
       constructionFloats*sizeof(float)+bytes>4096*sizeof(FieldCell))
        throw std::length_error("Lighting buffer capacity or mode");
    d.retire();
    auto p=static_cast<char *>(d.buffers[3].data)+constructionFloats*sizeof(float);
    auto layout=field.layout();
    static_assert(sizeof(layout)==16);
    uint32_t info[]{uint32_t(lights.size()),method,uint32_t(a.size()),0};
    std::memcpy(p,&layout,16);
    std::memcpy(p+16,info,16);
    if(!lights.empty()) std::memcpy(p+32,lights.data(),lights.size_bytes());
    p+=32+slots*sizeof(spatial::PointLight);
    std::memcpy(p,a.data(),a.size_bytes());
    if(!b.empty()) std::memcpy(p+a.size_bytes(),b.data(),b.size_bytes());
    return 32+lights.size_bytes()+a.size_bytes()+b.size_bytes();
}
size_t Vulkan::uploadSamples(std::span<const float> samples, std::span<const unsigned> changed, bool full) {
    device->retire();
    if (samples.empty() || samples.size_bytes() > 4096 * sizeof(FieldCell))
        throw std::length_error("sample buffer capacity");
    auto out = static_cast<char *>(device->buffers[3].data);
    if (full) {
        std::memcpy(out, samples.data(), samples.size_bytes());
        device->sampleCount = samples.size();
        return samples.size_bytes();
    }
    if (device->sampleCount != samples.size() ||
        std::any_of(changed.begin(), changed.end(), [&](unsigned i) { return i >= samples.size(); }))
        throw std::invalid_argument("invalid sample patch");
    for (auto i : changed)
        std::memcpy(out + i * sizeof(float), &samples[i], sizeof(float));
    return changed.size() * sizeof(float);
}
void Vulkan::uploadField(std::span<const FieldCell> cells) {
    device->retire();
    static_assert(sizeof(FieldCell) == 32);
    if (cells.empty() || cells.size() > 4096)
        throw std::length_error("preview field size");
    auto *data = static_cast<char *>(device->buffers[3].data);
    device->sampleCount = 0;
    std::uint32_t count = static_cast<std::uint32_t>(cells.size());
    std::memcpy(data, &count, sizeof(count));
    std::memcpy(data + 16, cells.data(), cells.size_bytes());
}
size_t Vulkan::uploadPart(const Scene &scene) {
    device->retire();
    if (device->gridBits)
        throw std::logic_error("packed grid requires whole allocation publication");
    auto &d = *device;
    if (!d.hasSecond || scene.items.size() > (d.nodeCapacity - d.fixedNodes + 1) / 2)
        throw std::length_error("preview part capacity");
    if (scene.items.empty()) {
        d.nodeBytes = d.reservedBytes = d.fixedNodes * sizeof(Node);
        d.hasPart = false;
        return 0;
    }
    std::vector<Primitive> p;
    for (auto &item : scene.items)
        p.push_back({std::visit([](auto &a) { return bounds(a); }, item.shape), &item});
    std::vector<Node> nodes;
    bake(nodes, p);
    for (auto &node : nodes)
        node.end += static_cast<unsigned>(d.fixedNodes);
    d.nodeBytes = d.reservedBytes = (d.fixedNodes + nodes.size())*sizeof(Node);
    std::memcpy(static_cast<char *>(d.buffers[1].data) + d.fixedNodes * sizeof(Node), nodes.data(),
                nodes.size() * sizeof(Node));
    d.hasPart = true;
    return nodes.size() * sizeof(Node);
}
std::span<const std::uint32_t> Vulkan::draw(Camera view, std::span<const Cloud> clouds,
                                            std::span<const WindTrail> trails, Vec secondAxis,
                                            std::span<const FieldPlacement> pieces,
                                            std::span<const IndexRange> draws,
                                            const TerrainInstallation *installation) {
    device->retire();
    auto &d = *device;
    if (clouds.size() > maxClouds)
        throw std::length_error("Too many preview clouds");
    view.cloudCount = static_cast<unsigned>(clouds.size());
    if(d.modular && (!draws.empty() || (view.highlight>=6 && d.previous.empty())))
        throw std::invalid_argument("Module scene requires its own placement list");
    if(!draws.empty() && (!d.pass || (!d.pull && draws.size()>d.sampleCount/4) ||
        std::any_of(draws.begin(),draws.end(),[&](IndexRange r){
            return !r.count || r.count%3 || size_t(r.first)+r.count>d.indexCount ||
                   (d.pull && (r.first<d.nodeBytes/4 || r.placement>=d.sampleCount/4));
        }))) throw std::invalid_argument("Invalid indexed draw");
    if (view.highlight == 5 && (!(view.eye[0] == 64 || view.eye[0] == 128 || view.eye[0] == 256) ||
                                view.eye[0] * view.eye[0] / 2 != d.sampleCount))
        throw std::invalid_argument("invalid heat array view");
    if (d.gridBits && view.highlight < 2)
        throw std::logic_error("packed preview is lab only");
    // Compute-only page views can address a projection in the writable
    // tail with two flag bits. Construction uses a separate sample buffer.
    bool pageProjection=d.pull && !d.pass && !d.sampleCount &&
        (view.highlight>>2)>=d.nodeBytes/4 && (view.highlight>>2)<d.indexCount;
    if (!pageProjection && view.highlight >= 6 && (d.hasSecond || d.gridBits || d.sampleCount != constructionFloats))
        throw std::invalid_argument("invalid construction view");
    if (view.highlight >= 2 && view.highlight <= 5)
        view.time = float(d.gridBits);
    if (trails.size() > maxTrails)
        throw std::length_error("Too many wind trails");
    view.trailCount = static_cast<unsigned>(trails.size());
    auto *air = static_cast<char *>(d.buffers[2].data);
    static_assert(sizeof(FieldPlacement) == sizeof(WindTrail));
    if (!pieces.empty()) {
        if (view.highlight < 2 || pieces.size() > 4 || !trails.empty() || !d.hasSecond ||
            (d.gridBits && pieces.size() > 1))
            throw std::invalid_argument("invalid lab placements");
        view.trailCount = unsigned(pieces.size());
        std::memcpy(air + sizeof(Basis), pieces.data(), pieces.size_bytes());
    }
    Basis basis{float(secondAxis.x), float(secondAxis.z), float(d.hasSecond),
                !d.pages.empty() ? -1.f : d.hasPart ? float(d.fixedNodes) : 0.f};
    std::memcpy(air, basis.data(), sizeof(basis));
    if (!trails.empty())
        std::memcpy(air + sizeof(basis), trails.data(), trails.size_bytes());
    if (!clouds.empty())
        std::memcpy(air + sizeof(basis) + trailBytes, clouds.data(), clouds.size_bytes());
    if(installation) {
        if(!pageProjection || !clouds.empty() || !pieces.empty() || installation->nodes.empty() ||
           installation->nodes.size()>TerrainInstallation::capacity)
            throw std::invalid_argument("Invalid terrain installation");
        auto *target=air+sizeof(basis)+trailBytes;
        std::memcpy(target,&installation->header,sizeof(installation->header));
        std::memcpy(target+sizeof(installation->header),installation->nodes.data(),
                    installation->nodes.size()*sizeof(TerrainInstallation::Node));
    }
    // Keep the modular compute camera in the frame buffer. Reading it
    // from push constants produced small pixel changes during warm-up.
    static_assert(maxClouds==1024);
    if(d.modular)
        std::memcpy(air + sizeof(Basis) + trailBytes + maxClouds * sizeof(Cloud), &view, sizeof(view));
    check(vkResetCommandBuffer(d.cmd, 0));
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    check(vkBeginCommandBuffer(d.cmd, &begin));
    d.startTiming();
    if(d.terrain) {
        if(!pageProjection || !clouds.empty() || !pieces.empty())
            throw std::logic_error("Unexpected retained terrain inputs");
        bool replay=d.terrain->prepare(view,trails,installation);
        d.stats.reusedScene=replay;
        // Terrain reserves this push-constant lane. Only the dedicated
        // direct path allocates the second output plane.
        view.cloudCount=replay?2u:1u;
        if(replay) {
            VkMemoryBarrier barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
            barrier.srcAccessMask=VK_ACCESS_SHADER_WRITE_BIT;
            barrier.dstAccessMask=VK_ACCESS_SHADER_READ_BIT;
            vkCmdPipelineBarrier(d.cmd,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                                 0,1,&barrier,0,nullptr,0,nullptr);
        }
    }
    // The low two bits select frame retention. The site is also visible
    // in the CPU presentation path, where both of those bits stay zero.
    if(installation)view.cloudCount|=unsigned(installation->nodes.size())<<2;
    vkCmdPushConstants(d.cmd,d.pipelineLayout,d.stages,0,sizeof(view),&view);
    bool modules=d.modular && view.highlight>=6 && !d.previous.empty();
    d.drawRaster(draws,view,modules);
    if (!draws.empty() || modules) {
        d.timedRaster=true;
        d.stamp(3,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT);
    }
    vkCmdBindDescriptorSets(d.cmd,VK_PIPELINE_BIND_POINT_COMPUTE,d.pipelineLayout,0,1,&d.set,0,nullptr);
    if(d.binPipeline && !d.stats.reusedScene) {
        // No host round trip. Retire the previous frame before reusing this
        // scratch space, then publish all atomic updates to the main shader.
        vkCmdFillBuffer(d.cmd,d.buffers[3].handle,0,d.binBytes,0);
        VkMemoryBarrier barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
        barrier.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;
        barrier.dstAccessMask=VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_SHADER_WRITE_BIT;
        vkCmdPipelineBarrier(d.cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                             0,1,&barrier,0,nullptr,0,nullptr);
        vkCmdBindPipeline(d.cmd,VK_PIPELINE_BIND_POINT_COMPUTE,d.binPipeline);
        vkCmdDispatch(d.cmd,d.binGroups,1,1);
        barrier.srcAccessMask=VK_ACCESS_SHADER_WRITE_BIT;
        barrier.dstAccessMask=VK_ACCESS_SHADER_READ_BIT;
        vkCmdPipelineBarrier(d.cmd,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                             0,1,&barrier,0,nullptr,0,nullptr);
        d.timedBins=true;
        d.stamp(3,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT);
    }
    vkCmdBindPipeline(d.cmd,VK_PIPELINE_BIND_POINT_COMPUTE,d.pipeline);
    vkCmdDispatch(d.cmd, width / 8, height / 8, 1);
    d.stamp(1,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT);
    if (d.surface)
        return {};
    VkMemoryBarrier barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
    barrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
    vkCmdPipelineBarrier(d.cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1,
                         &barrier, 0, nullptr, 0, nullptr);
    d.stamp(2,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT);
    check(vkEndCommandBuffer(d.cmd));
    VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &d.cmd;
    auto start = Device::Clock::now();
    check(vkQueueSubmit(d.queue, 1, &submit, VK_NULL_HANDLE));
    d.stats.submitMs = Device::ms(start);
    start = Device::Clock::now();
    check(vkQueueWaitIdle(d.queue));
    d.stats.waitMs = Device::ms(start);
    d.stats.readbackBytes = Device::pixelCount*4;
    d.readTiming();
    return {static_cast<unsigned *>(d.buffers[0].data), width * height};
}
} // namespace preview
