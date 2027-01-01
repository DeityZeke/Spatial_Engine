// Private Vulkan::Device implementation. One frame owns the mapped scene
// buffers until its fence signals. Presentation semaphores belong to images.
using Clock = std::chrono::steady_clock;
static double ms(Clock::time_point t) {
    return std::chrono::duration<double, std::milli>(Clock::now()-t).count();
}
static constexpr unsigned pixelCount = width*height, hudHeader = 1 + pixelCount/64;
static constexpr VkFormat format = VK_FORMAT_B8G8R8A8_UNORM;
static constexpr VkImageSubresourceRange colorRange{VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
static constexpr VkImageSubresourceLayers colorLayer{VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};
HWND hwnd{};
Presentation requested{Presentation::fifo},effective{Presentation::cpu};
VkSurfaceKHR surface{};
VkSwapchainKHR chain{};
VkExtent2D extent{};
VkImage intermediate{};
VkDeviceMemory intermediateMemory{};
VkSemaphore acquired{};
std::vector<VkImage> images;
std::vector<VkSemaphore> ready;
VkFence fence{};
VkQueryPool queries{};
unsigned timestampBits{};
double period{};
bool pending{}, outdated{};
FrameStats stats;
bool timedRaster{},timedBins{};

void stamp(unsigned i, VkPipelineStageFlagBits stage) {
    if (queries)
        vkCmdWriteTimestamp(cmd,stage,queries,i);
}
void startTiming() {
    stats = {};
    timedRaster=timedBins=false;
    stats.nodeBytes = nodeBytes;
    stats.reservedNodeBytes = reservedBytes;
    stats.localBytes = localBytes;
    if (queries) {
        vkCmdResetQueryPool(cmd,queries,0,4);
        stamp(0,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT);
    }
}
void readTiming() {
    if(modular && timedRaster) readSelection();
    if (!queries)
        return;
    uint64_t ticks[4]{};
    check(vkGetQueryPoolResults(dev,queries,0,(timedRaster||timedBins)?4:3,sizeof(ticks),ticks,sizeof(uint64_t),VK_QUERY_RESULT_64_BIT));
    uint64_t mask = UINT64_MAX >> (64-timestampBits);
    stats.computeMs = ((ticks[1]-ticks[0]) & mask)*period/1e6;
    if(timedBins) stats.binMs=((ticks[3]-ticks[0]) & mask)*period/1e6;
    if(timedRaster) stats.rasterMs=((ticks[3]-ticks[0]) & mask)*period/1e6;
    stats.transferMs = ((ticks[2]-ticks[1]) & mask)*period/1e6;
}
FrameStats retire() {
    if (pending) {
        auto start = Clock::now();
        check(vkWaitForFences(dev,1,&fence,VK_TRUE,UINT64_MAX));
        stats.waitMs = ms(start);
        pending = false;
        readTiming();
    }
    return stats;
}
void dropChain() {
    for (auto s : ready)
        vkDestroySemaphore(dev,s,nullptr);
    ready.clear();
    images.clear();
    vkDestroySwapchainKHR(dev,chain,nullptr);
    chain = {};
}
void destroyPresentation() {
    if (surface) {
        dropChain();
        vkDestroyFence(dev,fence,nullptr);
        vkDestroySemaphore(dev,acquired,nullptr);
        vkDestroyImage(dev,intermediate,nullptr);
        vkFreeMemory(dev,intermediateMemory,nullptr);
    }
    vkDestroyQueryPool(dev,queries,nullptr);
}
bool rebuild() {
    VkSurfaceCapabilitiesKHR caps;
    check(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(gpu,surface,&caps));
    extent = caps.currentExtent;
    if (!extent.width || !extent.height)
        return false;
    if (!(caps.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT))
        throw std::runtime_error("Swapchain does not accept image transfers");
    if (chain) {
        // Resize also retires the presentation engine's semaphore references.
        check(vkDeviceWaitIdle(dev));
        dropChain();
    }
    VkSwapchainCreateInfoKHR info{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
    info.surface = surface;
    info.minImageCount = std::max(3u,caps.minImageCount);
    if (caps.maxImageCount)
        info.minImageCount = std::min(info.minImageCount,caps.maxImageCount);
    info.imageFormat = format;
    info.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    info.imageExtent = extent;
    info.imageArrayLayers = 1;
    info.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    info.preTransform = caps.currentTransform;
    info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    unsigned modeCount=0;
    check(vkGetPhysicalDeviceSurfacePresentModesKHR(gpu,surface,&modeCount,nullptr));
    std::vector<VkPresentModeKHR> modes(modeCount);
    check(vkGetPhysicalDeviceSurfacePresentModesKHR(gpu,surface,&modeCount,modes.data()));
    auto supports=[&](VkPresentModeKHR mode){return std::find(modes.begin(),modes.end(),mode)!=modes.end();};
    bool mailbox=supports(VK_PRESENT_MODE_MAILBOX_KHR),immediate=supports(VK_PRESENT_MODE_IMMEDIATE_KHR);
    effective=selectPresentation(requested,mailbox,immediate);
    info.presentMode = effective==Presentation::mailbox?VK_PRESENT_MODE_MAILBOX_KHR:
                       effective==Presentation::immediate?VK_PRESENT_MODE_IMMEDIATE_KHR:VK_PRESENT_MODE_FIFO_KHR;
    info.clipped = VK_TRUE;
    check(vkCreateSwapchainKHR(dev,&info,nullptr,&chain));
    unsigned n = 0;
    check(vkGetSwapchainImagesKHR(dev,chain,&n,nullptr));
    images.resize(n);
    check(vkGetSwapchainImagesKHR(dev,chain,&n,images.data()));
    ready.resize(n);
    VkSemaphoreCreateInfo sem{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    for (auto &s : ready)
        check(vkCreateSemaphore(dev,&sem,nullptr,&s));
    std::cout<<"Vulkan modes fifo"<<(mailbox?" mailbox":"")<<(immediate?" immediate":"")
             <<", requested "<<name(requested)<<", using "<<name(effective)<<", "<<images.size()<<" images, "
             <<timestampBits<<" timestamp bits"<<std::endl;
    outdated = false;
    return true;
}
void initPresentation(const VkPhysicalDeviceMemoryProperties &mem) {
    if (timestampBits) {
        VkQueryPoolCreateInfo q{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
        q.queryType = VK_QUERY_TYPE_TIMESTAMP;
        q.queryCount = 4;
        check(vkCreateQueryPool(dev,&q,nullptr,&queries));
    }
    if (!surface)
        return;
    VkFenceCreateInfo f{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    check(vkCreateFence(dev,&f,nullptr,&fence));
    if(requested==Presentation::offscreen) {
        effective=requested;
        return; // Same direct output buffer, no swapchain or readback.
    }
    unsigned count = 0;
    check(vkGetPhysicalDeviceSurfaceFormatsKHR(gpu,surface,&count,nullptr));
    std::vector<VkSurfaceFormatKHR> formats(count);
    check(vkGetPhysicalDeviceSurfaceFormatsKHR(gpu,surface,&count,formats.data()));
    bool compatible = false;
    for (auto f : formats)
        compatible |= (f.format == format || f.format == VK_FORMAT_UNDEFINED) &&
                      f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    VkFormatProperties props;
    vkGetPhysicalDeviceFormatProperties(gpu,format,&props);
    constexpr unsigned blit = VK_FORMAT_FEATURE_BLIT_SRC_BIT | VK_FORMAT_FEATURE_BLIT_DST_BIT |
                              VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT;
    if (!compatible || (props.optimalTilingFeatures & blit) != blit)
        throw std::runtime_error("Cannot present BGRA8 with scaled blits");
    VkSemaphoreCreateInfo s{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    check(vkCreateSemaphore(dev,&s,nullptr,&acquired));
    VkImageCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    info.imageType = VK_IMAGE_TYPE_2D;
    info.format = format;
    info.extent = {width,height,1};
    info.mipLevels = info.arrayLayers = 1;
    info.samples = VK_SAMPLE_COUNT_1_BIT;
    info.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    check(vkCreateImage(dev,&info,nullptr,&intermediate));
    VkMemoryRequirements req;
    vkGetImageMemoryRequirements(dev,intermediate,&req);
    VkMemoryAllocateInfo allocation{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    allocation.allocationSize = req.size;
    unsigned i = 0;
    for (; i<mem.memoryTypeCount; ++i)
        if ((req.memoryTypeBits & (1u<<i)) && (mem.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT))
            break;
    if (i == mem.memoryTypeCount)
        throw std::runtime_error("No device-local presentation memory");
    allocation.memoryTypeIndex = i;
    check(vkAllocateMemory(dev,&allocation,nullptr,&intermediateMemory));
    allocated += req.size;
    localBytes += req.size;
    check(vkBindImageMemory(dev,intermediate,intermediateMemory,0));
    rebuild();
}
void transition(VkImage image, VkImageLayout from, VkImageLayout to) {
    VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    b.oldLayout = from;
    b.newLayout = to;
    b.image = image;
    b.subresourceRange = colorRange;
    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    if (from == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL)
        b.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    if (to == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL)
        b.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    else if (to == VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL)
        b.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
    vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,
                         0,0,nullptr,0,nullptr,1,&b);
}
void copyFrame(VkImage target) {
    constexpr auto dst = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    constexpr auto src = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    transition(target,VK_IMAGE_LAYOUT_UNDEFINED,dst);
    bool scale = extent.width != width || extent.height != height;
    if (scale)
        transition(intermediate,VK_IMAGE_LAYOUT_UNDEFINED,dst);
    VkBufferImageCopy copy{};
    copy.imageSubresource = colorLayer;
    copy.imageExtent = {width,height,1};
    vkCmdCopyBufferToImage(cmd,buffers[0].handle,scale ? intermediate : target,dst,1,&copy);
    if (scale) {
        transition(intermediate,dst,src);
        int x = int(extent.width), y = int(extent.height);
        int a = std::max(1,std::min(x,y*16/9)), b = std::max(1,a*9/16);
        if (a != x || b != y) {
            VkClearColorValue black{};
            vkCmdClearColorImage(cmd,target,dst,&black,1,&colorRange);
            transition(target,dst,dst);
        }
        VkImageBlit region{};
        region.srcSubresource = region.dstSubresource = colorLayer;
        region.srcOffsets[1] = {width,height,1};
        region.dstOffsets[0] = {(x-a)/2,(y-b)/2,0};
        region.dstOffsets[1] = {(x-a)/2+a,(y-b)/2+b,1};
        vkCmdBlitImage(cmd,intermediate,src,target,dst,1,&region,VK_FILTER_LINEAR);
    }
    transition(target,dst,VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
}
void present(std::span<uint32_t> overlay, bool capture) {
    if (!surface || pending || overlay.size()!=pixelCount)
        throw std::logic_error("Invalid Vulkan presentation state");
    auto start = Clock::now();
    auto *hud = static_cast<uint32_t *>(buffers[4].data);
    constexpr uint32_t blank[64]{};
    unsigned end = hudHeader;
    for (unsigned i=0; i<pixelCount; i+=64) {
        auto *row = overlay.data()+i;
        bool active = std::memcmp(row,blank,sizeof(blank)) != 0;
        hud[1+i/64] = active ? end : 0;
        if (active) {
            std::memcpy(hud+end,row,sizeof(blank));
            std::memset(row,0,sizeof(blank));
            end += 64;
        }
    }
    hud[0] = end > hudHeader;
    stats.overlayBytes = end*4;
    stats.overlayMs = ms(start);
    start = Clock::now();
    unsigned index = 0;
    bool show = false;
    if(effective!=Presentation::offscreen) {
        RECT rect{};
        GetClientRect(hwnd,&rect);
        outdated |= !chain || LONG(extent.width)!=rect.right || LONG(extent.height)!=rect.bottom;
    }
    for (int retry=0; effective!=Presentation::offscreen && retry<2; ++retry) {
        if (outdated && !rebuild())
            break;
        auto result = vkAcquireNextImageKHR(dev,chain,UINT64_MAX,acquired,VK_NULL_HANDLE,&index);
        outdated = result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR;
        if (result == VK_ERROR_OUT_OF_DATE_KHR)
            continue;
        if (!outdated)
            check(result);
        show = true;
        break;
    }
    stats.images = unsigned(images.size());
    if(effective!=Presentation::offscreen)stats.acquireMs = ms(start);
    VkMemoryBarrier barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
    barrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT | VK_ACCESS_SHADER_READ_BIT;
    barrier.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT | VK_ACCESS_TRANSFER_WRITE_BIT;
    if(modular) barrier.dstAccessMask |= VK_ACCESS_HOST_READ_BIT;
    vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                         VK_PIPELINE_STAGE_TRANSFER_BIT | (modular ? VK_PIPELINE_STAGE_HOST_BIT : 0),
                         0,1,&barrier,0,nullptr,0,nullptr);
    if (show)
        copyFrame(images[index]);
    if (capture) {
        // Reuse the HUD staging allocation after its last shader read.
        VkBufferCopy copy{0,0,pixelCount*4};
        vkCmdCopyBuffer(cmd,buffers[0].handle,buffers[4].handle,1,&copy);
        barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        barrier.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
        vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_HOST_BIT,
                             0,1,&barrier,0,nullptr,0,nullptr);
    }
    stamp(2,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT);
    check(vkEndCommandBuffer(cmd));
    VkSubmitInfo work{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    work.commandBufferCount = 1;
    work.pCommandBuffers = &cmd;
    VkPipelineStageFlags stage = VK_PIPELINE_STAGE_TRANSFER_BIT;
    if (show) {
        work.waitSemaphoreCount = work.signalSemaphoreCount = 1;
        work.pWaitSemaphores = &acquired;
        work.pWaitDstStageMask = &stage;
        work.pSignalSemaphores = &ready[index];
    }
    start = Clock::now();
    check(vkResetFences(dev,1,&fence));
    check(vkQueueSubmit(queue,1,&work,fence));
    pending = true;
    if(terrain)terrain->submitted();
    stats.submitMs = ms(start);
    if (show) {
        VkPresentInfoKHR present{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
        present.waitSemaphoreCount = present.swapchainCount = 1;
        present.pWaitSemaphores = &ready[index];
        present.pSwapchains = &chain;
        present.pImageIndices = &index;
        start = Clock::now();
        auto result = vkQueuePresentKHR(queue,&present);
        stats.presentMs = ms(start);
        if (result == VK_SUBOPTIMAL_KHR || result == VK_ERROR_OUT_OF_DATE_KHR)
            outdated = true;
        else
            check(result);
    }
    if (capture) {
        retire();
        std::memcpy(overlay.data(),hud,overlay.size_bytes());
        stats.readbackBytes = overlay.size_bytes();
    }
}
