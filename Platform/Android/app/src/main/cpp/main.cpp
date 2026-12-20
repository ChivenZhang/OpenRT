/*=================================================
* Copyright © 2020-2026 ChivenZhang.
* All Rights Reserved.
* =====================Note=========================
*
* Android (Vulkan + NativeActivity) sample: draw one triangle with OpenRT.
*
* ====================History=======================
* Created by chivenzhang@gmail.com.
*
* =================================================*/
#include "OpenRT.h"
#include "Vulkan-Default11.h"
#include <android/log.h>
#include <android/native_window.h>
#include <android_native_app_glue.h>
#define VK_USE_PLATFORM_ANDROID_KHR
#include <vulkan/vulkan.h>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <vector>

#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "OpenRT", __VA_ARGS__)
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "OpenRT", __VA_ARGS__)

static ANativeWindow* window = nullptr;
static bool paused = false;

static VkInstance instance = nullptr;
static VkPhysicalDevice physical = nullptr;
static VkDevice device = nullptr;
static VkQueue queue = nullptr;
static VkCommandPool cmdPool = nullptr;
static VkCommandBuffer cmdBuffer = nullptr;
static VkSurfaceKHR surface = nullptr;
static VkSwapchainKHR swapchain = nullptr;
static VkExtent2D extent = {};
static std::vector<VkImage> swapImages;
static VkSemaphore imageAvailable = nullptr;
static VkSemaphore renderFinished = nullptr;
static VkFence fence = nullptr;
static uint32_t queueFamily = 0;
static bool openrtLoaded = false;
static uint32_t swapchainWidth = 0;
static uint32_t swapchainHeight = 0;

static rt_mesh_t create_triangle_mesh()
{
    static const float positions[] = {
        -0.5f, -0.5f, 0.0f,
         0.5f, -0.5f, 0.0f,
         0.0f,  0.5f, 0.0f,
    };
    static const float normals[] = {
        0.0f, 0.0f, 1.0f,
        0.0f, 0.0f, 1.0f,
        0.0f, 0.0f, 1.0f,
    };
    static const float uvs[] = {
        0.0f, 0.0f,
        1.0f, 0.0f,
        0.5f, 1.0f,
    };
    static const unsigned int indices[] = {0, 1, 2};
    return rt_create_mesh(positions, normals, uvs, 3, indices, 3);
}

static rt_texture_t create_color_texture(uint32_t width, uint32_t height)
{
    return rt_create_texture({
        .width = width, .height = height, .depth = 1, .mipmaps = 1, .target = RT_TEXTURE_2D,
        .format = RT_TEXTURE_RGBA8UNORM,
        .usages = RT_TEXTURE_USAGE_COPY_SRC | RT_TEXTURE_USAGE_COPY_DST | RT_TEXTURE_USAGE_RENDER_ATTACHMENT,
        .min_filter = RT_LINEAR, .mag_filter = RT_LINEAR,
        .address_u = RT_CLAMP_TO_EDGE, .address_v = RT_CLAMP_TO_EDGE, .address_w = RT_CLAMP_TO_EDGE,
    });
}

static bool create_instance()
{
    const char* extensions[] = {
        VK_KHR_SURFACE_EXTENSION_NAME,
        VK_KHR_ANDROID_SURFACE_EXTENSION_NAME,
    };
    VkApplicationInfo appInfo = {};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = "OpenRT-Android-Vulkan";
    appInfo.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo info = {};
    info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    info.pApplicationInfo = &appInfo;
    info.enabledExtensionCount = (uint32_t)std::size(extensions);
    info.ppEnabledExtensionNames = extensions;
    if (vkCreateInstance(&info, nullptr, &instance) != VK_SUCCESS)
    {
        LOGE("vkCreateInstance failed");
        instance = nullptr;
        return false;
    }
    return true;
}

static bool create_surface(ANativeWindow* nativeWindow)
{
    VkAndroidSurfaceCreateInfoKHR info = {};
    info.sType = VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR;
    info.window = nativeWindow;
    if (vkCreateAndroidSurfaceKHR(instance, &info, nullptr, &surface) != VK_SUCCESS)
    {
        LOGE("vkCreateAndroidSurfaceKHR failed");
        surface = nullptr;
        return false;
    }
    return true;
}

static bool create_device()
{
    uint32_t deviceCount = 0;
    vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr);
    std::vector<VkPhysicalDevice> devices(deviceCount);
    if (deviceCount) vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data());

    uint32_t family = 0;
    VkPhysicalDeviceProperties selectedProps = {};
    for (auto candidate : devices)
    {
        VkPhysicalDeviceProperties props = {};
        vkGetPhysicalDeviceProperties(candidate, &props);
        if (props.apiVersion < VK_API_VERSION_1_1) continue;
        uint32_t familyCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(candidate, &familyCount, nullptr);
        std::vector<VkQueueFamilyProperties> families(familyCount);
        vkGetPhysicalDeviceQueueFamilyProperties(candidate, &familyCount, families.data());
        for (uint32_t i = 0; i < familyCount; ++i)
        {
            VkBool32 support = VK_FALSE;
            vkGetPhysicalDeviceSurfaceSupportKHR(candidate, i, surface, &support);
            constexpr auto universalBits = VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT;
            if ((families[i].queueFlags & universalBits) == universalBits && support)
            {
                physical = candidate;
                family = i;
                selectedProps = props;
                break;
            }
        }
        if (physical) break;
    }
    if (!physical)
    {
        LOGE("no Vulkan 1.1 physical device with present support");
        return false;
    }
    queueFamily = family;
    const bool useDynamicRendering = selectedProps.apiVersion >= VK_API_VERSION_1_3;
    LOGI("Vulkan device: %s (API %u.%u.%u), %s render path",
         selectedProps.deviceName,
         VK_VERSION_MAJOR(selectedProps.apiVersion),
         VK_VERSION_MINOR(selectedProps.apiVersion),
         VK_VERSION_PATCH(selectedProps.apiVersion),
         useDynamicRendering ? "dynamic-rendering" : "legacy-render-pass");

    float priority = 1.0f;
    VkDeviceQueueCreateInfo queueInfo = {};
    queueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queueInfo.queueFamilyIndex = queueFamily;
    queueInfo.queueCount = 1;
    queueInfo.pQueuePriorities = &priority;

    VkPhysicalDeviceVulkan11Features features11 = {};
    features11.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES;
    VkPhysicalDeviceVulkan12Features features12 = {};
    features12.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
    features12.pNext = &features11;
    VkPhysicalDeviceVulkan13Features features13 = {};
    features13.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
    features13.pNext = &features12;

    if (useDynamicRendering)
    {
        VkPhysicalDeviceVulkan11Features supported11 = {};
        supported11.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES;
        VkPhysicalDeviceVulkan12Features supported12 = {};
        supported12.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
        supported12.pNext = &supported11;
        VkPhysicalDeviceVulkan13Features supported13 = {};
        supported13.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
        supported13.pNext = &supported12;
        VkPhysicalDeviceFeatures2 supported2 = {};
        supported2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        supported2.pNext = &supported13;
        vkGetPhysicalDeviceFeatures2(physical, &supported2);

        if (!supported13.dynamicRendering)
        {
            LOGE("device does not support dynamicRendering");
            return false;
        }

        features11.shaderDrawParameters = supported11.shaderDrawParameters;
        bool indexing = supported12.descriptorIndexing == VK_TRUE;
        features12.descriptorIndexing = indexing;
        features12.shaderSampledImageArrayNonUniformIndexing = indexing && supported12.shaderSampledImageArrayNonUniformIndexing;
        features12.shaderStorageBufferArrayNonUniformIndexing = indexing && supported12.shaderStorageBufferArrayNonUniformIndexing;
        features12.descriptorBindingSampledImageUpdateAfterBind = indexing && supported12.descriptorBindingSampledImageUpdateAfterBind;
        features12.descriptorBindingStorageBufferUpdateAfterBind = indexing && supported12.descriptorBindingStorageBufferUpdateAfterBind;
        features12.descriptorBindingPartiallyBound = indexing && supported12.descriptorBindingPartiallyBound;
        features12.runtimeDescriptorArray = indexing && supported12.runtimeDescriptorArray;
        features13.dynamicRendering = VK_TRUE;
    }

    const char* deviceExtensions[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
    VkDeviceCreateInfo deviceInfo = {};
    deviceInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    deviceInfo.pNext = useDynamicRendering ? &features13 : nullptr;
    deviceInfo.queueCreateInfoCount = 1;
    deviceInfo.pQueueCreateInfos = &queueInfo;
    deviceInfo.enabledExtensionCount = (uint32_t)std::size(deviceExtensions);
    deviceInfo.ppEnabledExtensionNames = deviceExtensions;
    if (vkCreateDevice(physical, &deviceInfo, nullptr, &device) != VK_SUCCESS)
    {
        LOGE("vkCreateDevice failed");
        device = nullptr;
        return false;
    }
    vkGetDeviceQueue(device, queueFamily, 0, &queue);

    VkCommandPoolCreateInfo poolInfo = {};
    poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    poolInfo.queueFamilyIndex = queueFamily;
    if (vkCreateCommandPool(device, &poolInfo, nullptr, &cmdPool) != VK_SUCCESS)
    {
        LOGE("vkCreateCommandPool failed");
        return false;
    }
    VkCommandBufferAllocateInfo allocInfo = {};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.commandPool = cmdPool;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandBufferCount = 1;
    if (vkAllocateCommandBuffers(device, &allocInfo, &cmdBuffer) != VK_SUCCESS)
    {
        LOGE("vkAllocateCommandBuffers failed");
        return false;
    }

    VkSemaphoreCreateInfo semInfo = {};
    semInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    vkCreateSemaphore(device, &semInfo, nullptr, &imageAvailable);
    vkCreateSemaphore(device, &semInfo, nullptr, &renderFinished);
    VkFenceCreateInfo fenceInfo = {};
    fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    vkCreateFence(device, &fenceInfo, nullptr, &fence);

    rt_load_library({.backend = RT_VULKAN, .vulkan = {.instance = instance, .physical = physical, .device = device, .queue = queue, .cmdbuf = cmdBuffer, .family = queueFamily}});
    openrtLoaded = true;
    return true;
}

static void destroy_swapchain()
{
    if (swapchain)
    {
        vkDestroySwapchainKHR(device, swapchain, nullptr);
        swapchain = nullptr;
    }
    swapImages.clear();
    swapchainWidth = 0;
    swapchainHeight = 0;
}

static bool create_swapchain()
{
    VkSurfaceCapabilitiesKHR caps = {};
    if (vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical, surface, &caps) != VK_SUCCESS)
    {
        LOGE("vkGetPhysicalDeviceSurfaceCapabilitiesKHR failed");
        return false;
    }
    uint32_t formatCount = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(physical, surface, &formatCount, nullptr);
    std::vector<VkSurfaceFormatKHR> formats(formatCount);
    if (formatCount) vkGetPhysicalDeviceSurfaceFormatsKHR(physical, surface, &formatCount, formats.data());
    VkSurfaceFormatKHR chosen = formats.empty() ? VkSurfaceFormatKHR{VK_FORMAT_B8G8R8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR} : formats[0];
    for (auto& format : formats)
        if (format.format == VK_FORMAT_R8G8B8A8_UNORM || format.format == VK_FORMAT_B8G8R8A8_UNORM) { chosen = format; break; }

    if (caps.currentExtent.width != 0xFFFFFFFFu && caps.currentExtent.height != 0xFFFFFFFFu)
    {
        extent = caps.currentExtent;
    }
    else
    {
        int32_t w = std::max(1, ANativeWindow_getWidth(window));
        int32_t h = std::max(1, ANativeWindow_getHeight(window));
        extent.width = std::min((uint32_t)w, caps.maxImageExtent.width);
        extent.height = std::min((uint32_t)h, caps.maxImageExtent.height);
        extent.width = std::max(extent.width, caps.minImageExtent.width);
        extent.height = std::max(extent.height, caps.minImageExtent.height);
    }
    if (extent.width < 1 || extent.height < 1)
    {
        LOGE("invalid swapchain extent");
        return false;
    }

    uint32_t imageCount = caps.minImageCount + 1;
    if (caps.maxImageCount && imageCount > caps.maxImageCount) imageCount = caps.maxImageCount;

    VkCompositeAlphaFlagBitsKHR compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    if (!(caps.supportedCompositeAlpha & compositeAlpha))
    {
        if (caps.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR) compositeAlpha = VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR;
        else if (caps.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR) compositeAlpha = VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR;
        else if (caps.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR) compositeAlpha = VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR;
    }

    VkSwapchainCreateInfoKHR swapInfo = {};
    swapInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    swapInfo.surface = surface;
    swapInfo.minImageCount = imageCount;
    swapInfo.imageFormat = chosen.format;
    swapInfo.imageColorSpace = chosen.colorSpace;
    swapInfo.imageExtent = extent;
    swapInfo.imageArrayLayers = 1;
    swapInfo.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    swapInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    swapInfo.preTransform = caps.currentTransform;
    swapInfo.compositeAlpha = compositeAlpha;
    swapInfo.presentMode = VK_PRESENT_MODE_FIFO_KHR;
    swapInfo.clipped = VK_TRUE;
    swapInfo.oldSwapchain = VK_NULL_HANDLE;
    if (vkCreateSwapchainKHR(device, &swapInfo, nullptr, &swapchain) != VK_SUCCESS)
    {
        LOGE("vkCreateSwapchainKHR failed");
        swapchain = nullptr;
        return false;
    }
    uint32_t swapCount = 0;
    vkGetSwapchainImagesKHR(device, swapchain, &swapCount, nullptr);
    swapImages.resize(swapCount);
    vkGetSwapchainImagesKHR(device, swapchain, &swapCount, swapImages.data());
    swapchainWidth = extent.width;
    swapchainHeight = extent.height;
    LOGI("swapchain %ux%u, images=%u", extent.width, extent.height, swapCount);
    return true;
}

static void present(rt_texture_t& color, VkCommandBuffer cmd, uint32_t width, uint32_t height)
{
    vkResetCommandBuffer(cmd, 0);
    VkCommandBufferBeginInfo beginInfo = {};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    if (vkBeginCommandBuffer(cmd, &beginInfo) != VK_SUCCESS)
    {
        LOGE("failed to begin command buffer");
        return;
    }

    uint32_t imageIndex = 0;
    VkResult acquireResult = vkAcquireNextImageKHR(device, swapchain, UINT64_MAX, imageAvailable, VK_NULL_HANDLE, &imageIndex);
    if (acquireResult != VK_SUCCESS && acquireResult != VK_SUBOPTIMAL_KHR)
    {
        vkResetCommandBuffer(cmd, 0);
        LOGE("vkAcquireNextImageKHR failed (%d)", (int)acquireResult);
        return;
    }
    VkImage src = *reinterpret_cast<VkImage*>(color.native);
    VkImage dst = swapImages[imageIndex];

    VkImageMemoryBarrier srcToTransfer = {};
    srcToTransfer.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    srcToTransfer.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    srcToTransfer.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
    srcToTransfer.oldLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    srcToTransfer.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    srcToTransfer.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    srcToTransfer.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    srcToTransfer.image = src;
    srcToTransfer.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    srcToTransfer.subresourceRange.baseMipLevel = 0;
    srcToTransfer.subresourceRange.levelCount = 1;
    srcToTransfer.subresourceRange.baseArrayLayer = 0;
    srcToTransfer.subresourceRange.layerCount = 1;

    VkImageMemoryBarrier dstToTransfer = {};
    dstToTransfer.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    dstToTransfer.srcAccessMask = 0;
    dstToTransfer.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    dstToTransfer.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    dstToTransfer.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    dstToTransfer.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    dstToTransfer.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    dstToTransfer.image = dst;
    dstToTransfer.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    dstToTransfer.subresourceRange.baseMipLevel = 0;
    dstToTransfer.subresourceRange.levelCount = 1;
    dstToTransfer.subresourceRange.baseArrayLayer = 0;
    dstToTransfer.subresourceRange.layerCount = 1;

    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &srcToTransfer);
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &dstToTransfer);

    VkImageBlit blit = {};
    blit.srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    blit.srcSubresource.mipLevel = 0;
    blit.srcSubresource.baseArrayLayer = 0;
    blit.srcSubresource.layerCount = 1;
    blit.srcOffsets[0] = {0, 0, 0};
    blit.srcOffsets[1] = {(int32_t)width, (int32_t)height, 1};
    blit.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    blit.dstSubresource.mipLevel = 0;
    blit.dstSubresource.baseArrayLayer = 0;
    blit.dstSubresource.layerCount = 1;
    blit.dstOffsets[0] = {0, 0, 0};
    blit.dstOffsets[1] = {(int32_t)swapchainWidth, (int32_t)swapchainHeight, 1};
    vkCmdBlitImage(cmd, src, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, dst, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &blit, VK_FILTER_LINEAR);

    VkImageMemoryBarrier dstToPresent = {};
    dstToPresent.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    dstToPresent.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    dstToPresent.dstAccessMask = 0;
    dstToPresent.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    dstToPresent.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    dstToPresent.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    dstToPresent.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    dstToPresent.image = dst;
    dstToPresent.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    dstToPresent.subresourceRange.baseMipLevel = 0;
    dstToPresent.subresourceRange.levelCount = 1;
    dstToPresent.subresourceRange.baseArrayLayer = 0;
    dstToPresent.subresourceRange.layerCount = 1;

    VkImageMemoryBarrier srcToColor = {};
    srcToColor.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    srcToColor.srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
    srcToColor.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    srcToColor.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    srcToColor.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    srcToColor.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    srcToColor.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    srcToColor.image = src;
    srcToColor.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    srcToColor.subresourceRange.baseMipLevel = 0;
    srcToColor.subresourceRange.levelCount = 1;
    srcToColor.subresourceRange.baseArrayLayer = 0;
    srcToColor.subresourceRange.layerCount = 1;

    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0, 0, nullptr, 0, nullptr, 1, &dstToPresent);
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, 0, 0, nullptr, 0, nullptr, 1, &srcToColor);

    vkEndCommandBuffer(cmd);
    vkResetFences(device, 1, &fence);
    VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
    VkSubmitInfo submit = {};
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit.waitSemaphoreCount = 1;
    submit.pWaitSemaphores = &imageAvailable;
    submit.pWaitDstStageMask = &waitStage;
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &cmd;
    submit.signalSemaphoreCount = 1;
    submit.pSignalSemaphores = &renderFinished;
    vkQueueSubmit(queue, 1, &submit, fence);
    vkWaitForFences(device, 1, &fence, VK_TRUE, UINT64_MAX);

    VkPresentInfoKHR presentInfo = {};
    presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = &renderFinished;
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = &swapchain;
    presentInfo.pImageIndices = &imageIndex;
    vkQueuePresentKHR(queue, &presentInfo);
    vkResetCommandBuffer(cmd, 0);
}

static void frame(int width, int height)
{
    if (!openrtLoaded || !swapchain || width < 1 || height < 1) return;
    static auto layout = rt_create_layout({});
    static auto module = rt_create_module_render({
        .layout = layout,
        .vshader = {.code = (const char*)VS, .size = sizeof(VS), .entry = VS_ENTRY},
        .fshader = {.code = (const char*)FS, .size = sizeof(FS), .entry = FS_ENTRY},
        .colors = {{.format = RT_TEXTURE_RGBA8UNORM,}},
        .vertex = {rt_vertex_vertex, rt_vertex_normal, rt_vertex_uv,},
    });
    static uint32_t colorWidth = 0, colorHeight = 0;
    static rt_texture_t pass_color = {};
    if (pass_color.handle == 0 || colorWidth != (uint32_t)width || colorHeight != (uint32_t)height)
    {
        if (pass_color.handle) rt_destroy_texture(pass_color);
        pass_color = create_color_texture((uint32_t)width, (uint32_t)height);
        colorWidth = (uint32_t)width;
        colorHeight = (uint32_t)height;
    }
    {
        rt_pass_render_t pass = {.colors = {{.texture = pass_color.default_view, .clear = true,}},};
        rt_begin_render(pass);
        rt_bind_module_render(module);

        static auto mesh = create_triangle_mesh();
        rt_draw_mesh(mesh);

        rt_end_render(pass);
    }

    rt_submit();
    present(pass_color, cmdBuffer, (uint32_t)width, (uint32_t)height);
}

static void handle_cmd(android_app* app, int32_t cmd)
{
    switch (cmd)
    {
        case APP_CMD_INIT_WINDOW:
            if (app->window)
            {
                window = app->window;
                if (!instance && !create_instance()) return;
                if (!surface && !create_surface(window)) return;
                if (!device && !create_device()) return;
                if (!swapchain && !create_swapchain()) return;
                LOGI("window initialized");
            }
            break;
        case APP_CMD_TERM_WINDOW:
            if (device) vkDeviceWaitIdle(device);
            if (device) destroy_swapchain();
            if (surface)
            {
                vkDestroySurfaceKHR(instance, surface, nullptr);
                surface = nullptr;
            }
            window = nullptr;
            break;
        case APP_CMD_WINDOW_RESIZED:
            if (device && surface && window)
            {
                vkDeviceWaitIdle(device);
                destroy_swapchain();
                create_swapchain();
            }
            break;
        case APP_CMD_PAUSE:
            paused = true;
            break;
        case APP_CMD_RESUME:
            paused = false;
            break;
        case APP_CMD_DESTROY:
            break;
    }
}

void android_main(android_app* app)
{
    app->userData = nullptr;
    app->onAppCmd = handle_cmd;

    while (!app->destroyRequested)
    {
        struct android_poll_source* source = nullptr;
        int events = 0;
        int timeout = (swapchain && !paused) ? 16 : -1;
        int ident = ALooper_pollOnce(timeout, nullptr, &events, reinterpret_cast<void**>(&source));
        if (ident >= 0 && source)
            source->process(app, source);
        if (app->destroyRequested) break;

        if (swapchain && !paused && window && openrtLoaded)
        {
            int w = ANativeWindow_getWidth(window);
            int h = ANativeWindow_getHeight(window);
            if (w > 0 && h > 0) frame(w, h);
        }
    }

    if (device) vkDeviceWaitIdle(device);
    if (openrtLoaded)
    {
        rt_unload_library();
        openrtLoaded = false;
    }
    if (device)
    {
        destroy_swapchain();
        if (surface)
        {
            vkDestroySurfaceKHR(instance, surface, nullptr);
            surface = nullptr;
        }
        if (fence) vkDestroyFence(device, fence, nullptr);
        if (renderFinished) vkDestroySemaphore(device, renderFinished, nullptr);
        if (imageAvailable) vkDestroySemaphore(device, imageAvailable, nullptr);
        if (cmdPool) vkDestroyCommandPool(device, cmdPool, nullptr);
        vkDestroyDevice(device, nullptr);
        device = nullptr;
    }
    if (instance)
    {
        vkDestroyInstance(instance, nullptr);
        instance = nullptr;
    }
}
