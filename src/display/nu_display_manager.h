#pragma once

#include "vulkan/vulkan_core.h"
#include <display/nu_display_structs.h>
#include <display/nu_gpu_arena_alloc.h>
#include <display/nu_window.h>
#include <display/nu_windows.c>

int DisplayManager_CreateVulkanDevices(DisplayManager* displayManager)
{
#if defined(PLATFORM_MACOS) && VULKAN_BACKEND_MOLTENVK
    setenv("MVK_CONFIG_SYNCHRONOUS_QUEUE_SUBMITS", "0", 1);
#endif

    // Application info
    VkApplicationInfo app = {0};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = "Nodus";
    app.apiVersion = VK_API_VERSION_1_2;

    // Create instance info
    VkInstanceCreateInfo ci = {0};
    ci.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    ci.pApplicationInfo = &app;
    const char* validationLayers[] = {
        "VK_LAYER_KHRONOS_validation"
    };

    // Get instance extensions required by SDL3
    Uint32 sdlExtensionCount = 0;
    const char* const* sdlExtensions = SDL_Vulkan_GetInstanceExtensions(&sdlExtensionCount);
    if (!sdlExtensions) {
        ErrorSystem_AddError(&GUI.errorSystem, "<Vulkan Error> Failed to get SDL Vulkan extensions");
        return 0;
    }

    // Get instance extensions
#if defined(PLATFORM_MACOS) && VULKAN_BACKEND_MOLTENVK
    const Uint32 extraExtCount = 1;
#else
    const Uint32 extraExtCount = 0;
#endif

    const char** instanceExts = malloc(sizeof(const char*) * (sdlExtensionCount + extraExtCount));
    if (!instanceExts) {
        ErrorSystem_AddError(&GUI.errorSystem, "<Vulkan Error> Failed to allocate instance extensions");
        return 0;
    }

    Uint32 instanceExtCount = 0;
    for (Uint32 i = 0; i < sdlExtensionCount; i++) {
#if defined(PLATFORM_MACOS) && VULKAN_BACKEND_KOSMICKRISP
        if (strcmp(sdlExtensions[i], VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME) == 0) continue;
#endif
        instanceExts[instanceExtCount++] = sdlExtensions[i];
    }

#if defined(PLATFORM_MACOS) && VULKAN_BACKEND_MOLTENVK
    instanceExts[instanceExtCount++] = VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME;
    ci.flags = VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
#endif

    ci.enabledLayerCount = 1;
    ci.ppEnabledLayerNames = validationLayers;
    ci.enabledExtensionCount = instanceExtCount;
    ci.ppEnabledExtensionNames = instanceExts;

    // Create Vulkan instance
    VkInstance instance = VK_NULL_HANDLE;
    VkResult r = vkCreateInstance(&ci, NULL, &instance);
    free(instanceExts);
    if (r != VK_SUCCESS) {
        ErrorSystem_AddError(&GUI.errorSystem, "<Vulkan Error> Failed to create a Vulkan instance");
        return 0;
    }

    // Get device count
    uint32 deviceCount = 0;
    vkEnumeratePhysicalDevices(instance, &deviceCount, NULL);
    VkPhysicalDevice devices[8];
    if (deviceCount > 8) deviceCount = 8;
    vkEnumeratePhysicalDevices(instance, &deviceCount, devices);
    for (uint32_t i=0; i<deviceCount; i++) {
        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(devices[i], &props);
    }

    // Choose a physical device
    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
    uint32 graphicsFamily = 0;
    for (uint32 i=0; i<deviceCount; i++) {
        uint32 familyCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(devices[i], &familyCount, NULL);
        VkQueueFamilyProperties families[16];
        if (familyCount > 16) familyCount = 16;
        vkGetPhysicalDeviceQueueFamilyProperties(devices[i], &familyCount, families);
        for (uint32 f=0; f<familyCount; f++) {
            if (families[f].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
                physicalDevice = devices[i];
                graphicsFamily = f;
                break;
            }
        }
        if (physicalDevice != VK_NULL_HANDLE) break;
    }
    if (physicalDevice == VK_NULL_HANDLE) {
        ErrorSystem_AddError(&GUI.errorSystem, "<Vulkan Error> Could not find a physical device");
        return 0;
    }

    // Check present wait support
    VkBool32 presentWaitSupported = VK_FALSE;
#if !(defined(PLATFORM_MACOS) && VULKAN_BACKEND_MOLTENVK)
    uint32 extensionCount = 0;
    vkEnumerateDeviceExtensionProperties(physicalDevice, NULL, &extensionCount, NULL);
    VkExtensionProperties* extensions = malloc(sizeof(VkExtensionProperties) * extensionCount);
    if (extensions) {
        vkEnumerateDeviceExtensionProperties(physicalDevice, NULL, &extensionCount, extensions);
        VkBool32 hasPresentId = VK_FALSE;
        VkBool32 hasPresentWait = VK_FALSE;
        for (uint32 i=0; i<extensionCount; i++) {
            if (strcmp(extensions[i].extensionName, VK_KHR_PRESENT_ID_EXTENSION_NAME) == 0) hasPresentId = VK_TRUE;
            if (strcmp(extensions[i].extensionName, VK_KHR_PRESENT_WAIT_EXTENSION_NAME) == 0) hasPresentWait = VK_TRUE;
        }
        free(extensions);

        if (hasPresentId && hasPresentWait) {
            VkPhysicalDevicePresentWaitFeaturesKHR presentWaitFeatures = {0};
            presentWaitFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_WAIT_FEATURES_KHR;
            VkPhysicalDevicePresentIdFeaturesKHR presentIdFeatures = {0};
            presentIdFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_ID_FEATURES_KHR;
            presentIdFeatures.pNext = &presentWaitFeatures;
            VkPhysicalDeviceFeatures2 features2 = {0};
            features2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
            features2.pNext = &presentIdFeatures;
            vkGetPhysicalDeviceFeatures2(physicalDevice, &features2);
            presentWaitSupported = presentIdFeatures.presentId && presentWaitFeatures.presentWait;
        }
    }
#endif

    // Bindless descriptor indexing support (required)
    VkPhysicalDeviceDescriptorIndexingFeatures indexingFeatures = {0};
    indexingFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_FEATURES;
    VkPhysicalDeviceVulkan12Features vk12Features = {0};
    vk12Features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
    vk12Features.pNext = &indexingFeatures;
    VkPhysicalDeviceFeatures2 bindlessQuery = {0};
    bindlessQuery.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    bindlessQuery.pNext = &vk12Features;
    vkGetPhysicalDeviceFeatures2(physicalDevice, &bindlessQuery);
    if (!vk12Features.descriptorIndexing ||
        !indexingFeatures.shaderSampledImageArrayNonUniformIndexing ||
        !indexingFeatures.descriptorBindingPartiallyBound ||
        !indexingFeatures.descriptorBindingSampledImageUpdateAfterBind ||
        !indexingFeatures.runtimeDescriptorArray) {
        ErrorSystem_AddError(&GUI.errorSystem, "<Vulkan Error> Device does not support required bindless descriptor indexing features");
        return 0;
    }

    // Create a logical device
    float priority = 1.0f;
    VkDeviceQueueCreateInfo qci = {0};
    qci.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    qci.queueFamilyIndex = graphicsFamily;
    qci.queueCount = 1;
    qci.pQueuePriorities = &priority;

    const char* deviceExts[4];
    uint32 deviceExtCount = 0;
    deviceExts[deviceExtCount++] = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
#if defined(PLATFORM_MACOS) && VULKAN_BACKEND_MOLTENVK
    deviceExts[deviceExtCount++] = "VK_KHR_portability_subset";
#endif
    if (presentWaitSupported) {
        deviceExts[deviceExtCount++] = VK_KHR_PRESENT_ID_EXTENSION_NAME;
        deviceExts[deviceExtCount++] = VK_KHR_PRESENT_WAIT_EXTENSION_NAME;
    }

    // Vsync await feature
    VkPhysicalDevicePresentWaitFeaturesKHR presentWaitFeatures = {0};
    presentWaitFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_WAIT_FEATURES_KHR;
    presentWaitFeatures.presentWait = presentWaitSupported;
    VkPhysicalDevicePresentIdFeaturesKHR presentIdFeatures = {0};
    presentIdFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_ID_FEATURES_KHR;
    presentIdFeatures.presentId = presentWaitSupported;
    presentIdFeatures.pNext = &presentWaitFeatures;

    // Bindless descriptor indexing feature chain
    VkPhysicalDeviceDescriptorIndexingFeatures indexing = {0};
    indexing.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_FEATURES;
    indexing.shaderSampledImageArrayNonUniformIndexing = VK_TRUE;
    indexing.descriptorBindingPartiallyBound = VK_TRUE;
    indexing.descriptorBindingSampledImageUpdateAfterBind = VK_TRUE;
    indexing.runtimeDescriptorArray = VK_TRUE;

    VkPhysicalDeviceVulkan12Features vk12 = {0};
    vk12.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
    vk12.descriptorIndexing = VK_TRUE;
    vk12.pNext = &indexing;
    if (presentWaitSupported) {
        indexing.pNext = &presentIdFeatures;
    }

    // Dual source blend feature
    VkPhysicalDeviceFeatures features = {0};
    features.dualSrcBlend = VK_TRUE;

    // Device create info
    VkDeviceCreateInfo dci = {0};
    dci.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    dci.queueCreateInfoCount = 1;
    dci.pQueueCreateInfos = &qci;
    dci.enabledExtensionCount = deviceExtCount;
    dci.ppEnabledExtensionNames = deviceExts;
    dci.pEnabledFeatures = &features;
    dci.pNext = &vk12;

    // Create device
    VkDevice device = VK_NULL_HANDLE;
    if (vkCreateDevice(physicalDevice, &dci, NULL, &device) != VK_SUCCESS) {
        ErrorSystem_AddError(&GUI.errorSystem, "<Vulkan Error> Failed to create a device");
        return 0;
    }
    displayManager->presentWaitSupported = presentWaitSupported;
    displayManager->bindlessSetLayout = VK_NULL_HANDLE;
    VkQueue graphicsQueue = VK_NULL_HANDLE;
    vkGetDeviceQueue(device, graphicsFamily, 0, &graphicsQueue);

    displayManager->vkWaitForPresentKHR = (PFN_vkWaitForPresentKHR)vkGetDeviceProcAddr(
        device,
        "vkWaitForPresentKHR"
    );

    // Command pool create info
    VkCommandPoolCreateInfo poolInfo = {
        .sType            = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .flags            = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
        .queueFamilyIndex = graphicsFamily
    };

    // Create command pool
    VkCommandPool commandPool;
    if (vkCreateCommandPool(device, &poolInfo, NULL, &commandPool) != VK_SUCCESS) {
        ErrorSystem_AddError(&GUI.errorSystem, "<Vulkan Error> Failed to create display manager command pool");
        return 0;
    }

    // Font descriptor set layout (binding 0: sampler2D, fragment stage)
    VkDescriptorSetLayoutBinding fontBinding = {0};
    fontBinding.binding         = 0;
    fontBinding.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    fontBinding.descriptorCount = 1;
    fontBinding.stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT;
    fontBinding.pImmutableSamplers = NULL;

    VkDescriptorSetLayoutCreateInfo fontLayoutInfo = {0};
    fontLayoutInfo.sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    fontLayoutInfo.bindingCount = 1;
    fontLayoutInfo.pBindings    = &fontBinding;
    if (vkCreateDescriptorSetLayout(device, &fontLayoutInfo, NULL, &displayManager->fontSetLayout) != VK_SUCCESS) {
        ErrorSystem_AddError(&GUI.errorSystem, "<Vulkan Error> font descriptor set layout failed");
        return 0;
    }

    // Font descriptor pool (one set per font)
    const uint32 maxFonts = 32;
    VkDescriptorPoolSize fontPoolSize = {0};
    fontPoolSize.type            = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    fontPoolSize.descriptorCount = maxFonts;
    VkDescriptorPoolCreateInfo fontPoolInfo = {0};
    fontPoolInfo.sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    fontPoolInfo.flags         = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
    fontPoolInfo.maxSets       = maxFonts;
    fontPoolInfo.poolSizeCount = 1;
    fontPoolInfo.pPoolSizes    = &fontPoolSize;
    if (vkCreateDescriptorPool(device, &fontPoolInfo, NULL, &displayManager->fontPool) != VK_SUCCESS) {
        vkDestroyDescriptorSetLayout(device, displayManager->fontSetLayout, NULL);
        displayManager->fontSetLayout = VK_NULL_HANDLE;
        ErrorSystem_AddError(&GUI.errorSystem, "<Vulkan Error> font descriptor pool failed");
        return 0;
    }

    // Bindless descriptor set layout (binding 0: sampler2D[], fragment stage)
    VkDescriptorSetLayoutBinding bindlessBinding = {0};
    bindlessBinding.binding            = 0;
    bindlessBinding.descriptorType     = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    bindlessBinding.descriptorCount    = 4096;
    bindlessBinding.stageFlags         = VK_SHADER_STAGE_FRAGMENT_BIT;
    bindlessBinding.pImmutableSamplers = NULL;

    VkDescriptorBindingFlags bindlessBindingFlags =
        VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT |
        VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT;
    VkDescriptorSetLayoutBindingFlagsCreateInfo bindlessBindingFlagsInfo = {0};
    bindlessBindingFlagsInfo.sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO;
    bindlessBindingFlagsInfo.bindingCount  = 1;
    bindlessBindingFlagsInfo.pBindingFlags = &bindlessBindingFlags;

    VkDescriptorSetLayoutCreateInfo bindlessLayoutInfo = {0};
    bindlessLayoutInfo.sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    bindlessLayoutInfo.pNext        = &bindlessBindingFlagsInfo;
    bindlessLayoutInfo.flags        = VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT;
    bindlessLayoutInfo.bindingCount = 1;
    bindlessLayoutInfo.pBindings    = &bindlessBinding;
    if (vkCreateDescriptorSetLayout(device, &bindlessLayoutInfo, NULL, &displayManager->bindlessSetLayout) != VK_SUCCESS) {
        vkDestroyDescriptorPool(device, displayManager->fontPool, NULL);
        vkDestroyDescriptorSetLayout(device, displayManager->fontSetLayout, NULL);
        displayManager->fontPool = VK_NULL_HANDLE;
        displayManager->fontSetLayout = VK_NULL_HANDLE;
        ErrorSystem_AddError(&GUI.errorSystem, "<Vulkan Error> bindless descriptor set layout failed");
        return 0;
    }

    displayManager->instance = instance;
    displayManager->physicalDevice = physicalDevice;
    displayManager->device = device;
    displayManager->graphicsQueue = graphicsQueue;
    displayManager->graphicsFamily = graphicsFamily;
    displayManager->commandPool = commandPool;
    displayManager->sharedRenderPass = NULL;
    displayManager->sharedRenderPassMSAA4X = NULL;

    return 1;
}

void DisplayManager_DestroyVulkanDevices(DisplayManager* displayManager)
{
    if (displayManager->sharedRenderPass != VK_NULL_HANDLE) {
        vkDestroyRenderPass(displayManager->device, displayManager->sharedRenderPass, NULL);
    }
    if (displayManager->sharedRenderPassMSAA4X != VK_NULL_HANDLE) {
        vkDestroyRenderPass(displayManager->device, displayManager->sharedRenderPassMSAA4X, NULL);
    }
    if (displayManager->device != VK_NULL_HANDLE) {
        if (displayManager->commandPool != VK_NULL_HANDLE) {
            vkDestroyCommandPool(displayManager->device, displayManager->commandPool, NULL);
        }
        if (displayManager->fontPool != VK_NULL_HANDLE) {
            vkDestroyDescriptorPool(displayManager->device, displayManager->fontPool, NULL);
        }
        if (displayManager->fontSetLayout != VK_NULL_HANDLE) {
            vkDestroyDescriptorSetLayout(displayManager->device, displayManager->fontSetLayout, NULL);
        }
        if (displayManager->bindlessSetLayout != VK_NULL_HANDLE) {
            vkDestroyDescriptorSetLayout(displayManager->device, displayManager->bindlessSetLayout, NULL);
        }
        vkDeviceWaitIdle(displayManager->device);
        vkDestroyDevice(displayManager->device, NULL);
    }
    if (displayManager->instance != VK_NULL_HANDLE) {
        vkDestroyInstance(displayManager->instance, NULL);
    }
}

int DisplayManager_Init(DisplayManager* displayManager)
{
    // Create vulkan devices
    if (!DisplayManager_CreateVulkanDevices(displayManager)) return 0;

    // Init GPU memory allocator
    ArenaAllocatorGPU_Init(&displayManager->gpuArenaAlloc, displayManager->device, displayManager->physicalDevice);

    // Create quad buffer
    NU_CreateQuadBuffer(displayManager->physicalDevice, displayManager->device);

    // Init render pipelines to NULL
    displayManager->pipelines.borderRectPipeline.handle = VK_NULL_HANDLE;

    // Init datastructures
    displayManager->uiChanged = true;
    displayManager->numWindowsWaitingToPresent = 0;
    displayManager->recycledSDLWindowCount = 0;
    displayManager->lastClickedWindow = NULL;
    Array_Init(&displayManager->absoluteRootNodes, sizeof(Node*), 8);
    Array_Init(&displayManager->clipArray, sizeof(ClipBounds), 32);
    Windows_Init(&displayManager->windows);

    // Success
    return 1;
}

void DisplayManager_Free(DisplayManager* displayManager)
{
    // 1. Wait for the GPU to finish everything
    if (displayManager->device != VK_NULL_HANDLE) {
        vkDeviceWaitIdle(displayManager->device);
    }

    // 2. Destroy GPU arena allocator
    ArenaAllocatorGPU_Destroy(&displayManager->gpuArenaAlloc);

    // 3. Destroy render pipelines
    NU_DestroyPipeline(displayManager, &displayManager->pipelines.borderRectPipeline);
    NU_DestroyPipeline(displayManager, &displayManager->pipelines.boxShadowPipeline);
    NU_DestroyPipeline(displayManager, &displayManager->pipelines.imagePipeline);
    NU_DestroyPipeline(displayManager, &displayManager->pipelines.monoTextPipeline);
    NU_DestroyPipeline(displayManager, &displayManager->pipelines.clippedMonoTextPipeline);
    NU_DestroyPipeline(displayManager, &displayManager->pipelines.subpixelTextPipeline);
    NU_DestroyPipeline(displayManager, &displayManager->pipelines.clippedSubpixelTextPipeline);
    NU_DestroyPipeline(displayManager, &displayManager->pipelines.vertexRGBPipeline);
    NU_DestroyPipeline(displayManager, &displayManager->pipelines.borderRectPipelineMSAA4X);
    NU_DestroyPipeline(displayManager, &displayManager->pipelines.boxShadowPipelineMSAA4X);
    NU_DestroyPipeline(displayManager, &displayManager->pipelines.imagePipelineMSAA4X);
    NU_DestroyPipeline(displayManager, &displayManager->pipelines.monoTextPipelineMSAA4X);
    NU_DestroyPipeline(displayManager, &displayManager->pipelines.clippedMonoTextPipelineMSAA4X);
    NU_DestroyPipeline(displayManager, &displayManager->pipelines.subpixelTextPipelineMSAA4X);
    NU_DestroyPipeline(displayManager, &displayManager->pipelines.clippedSubpixelTextPipelineMSAA4X);
    NU_DestroyPipeline(displayManager, &displayManager->pipelines.vertexRGBPipelineMSAA4X);

    // 4. Destroy quad buffer
    NU_DestroyQuadBuffer(displayManager->device);

    // 5. Destroy per-window Vulkan objects, then SDL window and free memory
    for (int i=0; i<Windows_Count(&displayManager->windows); i++) {
        Window* win = Windows_WindowAt(&displayManager->windows, i);
        Window_DestroyVulkanDevices(win, displayManager);
        if (win->sdlWin) SDL_DestroyWindow(win->sdlWin);
        Array_Free(&win->drawlist.drawNodes);
        Array_Free(&win->drawlist.clippedDrawNodes);
        Array_Free(&win->drawlist.canvasNodes);
    }

    // 6. Destroy recycled SDL windows
    for (int i=0; i<displayManager->recycledSDLWindowCount; i++) {
        SDL_DestroyWindow(displayManager->recycledSDLWindows[i]);
    }
    displayManager->recycledSDLWindowCount = 0;

    // 7. Destroy display manager vulkan devices
    DisplayManager_DestroyVulkanDevices(displayManager);

    // 8. Free display manager allocations
    Array_Free(&displayManager->absoluteRootNodes);
    Array_Free(&displayManager->clipArray);
    displayManager->hoveredWindowNode = NULL;
}

int DisplayManager_CreateWindow(DisplayManager* displayManager, Node* node, const char* title, int width, int height)
{
    // Create / recycle SDL window
    SDL_Window* sdlWin = NULL;
    if (displayManager->recycledSDLWindowCount > 0) {
        sdlWin = displayManager->recycledSDLWindows[displayManager->recycledSDLWindowCount-1];
    }
    else {
        sdlWin = SDL_CreateWindow(title, width, height, SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
        NU_MacOS_EnableWindowCrossfade(sdlWin);
    }

    // Allocate a window
    int8 windowID = Windows_AddWindow(&displayManager->windows);
    if (windowID == -1) { // Allocation failed (too many windows)
        return 0;
    }

    Window* newWindow = Windows_Window(&displayManager->windows, windowID);
    newWindow->sdlWin = sdlWin;
    newWindow->windowNode = node;
    newWindow->repaint = true;
    newWindow->waitingToPresent = false;
    Window_UpdateRenderScaleAndDisplaySize(newWindow);

    // Create a swapchain, framebuffer and renderpass
    if (!Window_CreateVulkanDevices(newWindow, displayManager)) return 0;

    // Create render pipelines here lazily if not created already
    if (displayManager->pipelines.borderRectPipeline.handle == VK_NULL_HANDLE) {

        // Non-MSAA
        NU_CreateBorderRectPipeline(displayManager, &displayManager->pipelines.borderRectPipeline, false);
        NU_CreateBoxShadowPipeline(displayManager, &displayManager->pipelines.boxShadowPipeline, false);
        NU_CreateVertexRGBPipeline(displayManager, &displayManager->pipelines.vertexRGBPipeline, false);
        NU_CreateImagePipeline(displayManager, &displayManager->pipelines.imagePipeline, false);
        NU_CreateMonoTextPipeline(displayManager, &displayManager->pipelines.monoTextPipeline, false);
        NU_CreateSubpixelTextPipeline(displayManager, &displayManager->pipelines.subpixelTextPipeline, false);
        NU_CreateClippedMonoTextPipeline(displayManager, &displayManager->pipelines.clippedMonoTextPipeline, false);
        NU_CreateClippedSubpixelTextPipeline(displayManager, &displayManager->pipelines.clippedSubpixelTextPipeline, false);

        // MSAA4X
        NU_CreateBorderRectPipeline(displayManager, &displayManager->pipelines.borderRectPipelineMSAA4X, true);
        NU_CreateBoxShadowPipeline(displayManager, &displayManager->pipelines.boxShadowPipelineMSAA4X, true);
        NU_CreateVertexRGBPipeline(displayManager, &displayManager->pipelines.vertexRGBPipelineMSAA4X, true);
        NU_CreateImagePipeline(displayManager, &displayManager->pipelines.imagePipelineMSAA4X, true);
        NU_CreateMonoTextPipeline(displayManager, &displayManager->pipelines.monoTextPipelineMSAA4X, true);
        NU_CreateSubpixelTextPipeline(displayManager, &displayManager->pipelines.subpixelTextPipelineMSAA4X, true);
        NU_CreateClippedMonoTextPipeline(displayManager, &displayManager->pipelines.clippedMonoTextPipelineMSAA4X, true);
        NU_CreateClippedSubpixelTextPipeline(displayManager, &displayManager->pipelines.clippedSubpixelTextPipelineMSAA4X, true);
    }

    // Init drawlist
    Array_Init(&newWindow->drawlist.drawNodes, sizeof(Node*), 512);
    Array_Init(&newWindow->drawlist.clippedDrawNodes, sizeof(Node*), 64);
    Array_Init(&newWindow->drawlist.canvasNodes, sizeof(Node*), 16);

    // Set node windowID
    node->windowID = windowID;

    // Success
    return 1;
}

void DisplayManager_DestroyWindow(DisplayManager* displayManager, Node* node)
{
    Window* nuWin = Windows_Window(&displayManager->windows, node->windowID);

    // Set last clicked window to NULL if it was destroyed
    if (nuWin->sdlWin == displayManager->lastClickedWindow) {
        displayManager->lastClickedWindow = NULL;
    }

    // Recycle window if possible
    if (displayManager->recycledSDLWindowCount < NU_RECYCLED_WINDOWS_CAPACITY) {
        displayManager->recycledSDLWindows[displayManager->recycledSDLWindowCount] = nuWin->sdlWin;
        displayManager->recycledSDLWindowCount++;
    }
    else {
        SDL_DestroyWindow(nuWin->sdlWin);
    }

    // Destroy vulkan devices
    Window_DestroyVulkanDevices(nuWin, displayManager);

    // Free window allocations
    Array_Free(&nuWin->drawlist.drawNodes);
    Array_Free(&nuWin->drawlist.clippedDrawNodes);
    Array_Free(&nuWin->drawlist.canvasNodes);

    // Remove window from display manager
    Windows_RemoveWindow(&displayManager->windows, node->windowID);
}

inline Window* DisplayManager_GetNodeWindow(DisplayManager* displayManager, Node* node)
{
    return Windows_Window(&displayManager->windows, node->windowID);
}

Window* DisplayManager_GetWindowWithSDLWindow(DisplayManager* displayManager, SDL_Window* window)
{
    for (int i=0; i<Windows_Count(&displayManager->windows); i++) {
        Window* win = Windows_WindowAt(&displayManager->windows, i);
        if (win->sdlWin == window) {
            return win;
        }
    }
    return NULL;
}

inline SDL_Window* DisplayManager_GetNodeSDLWindow(DisplayManager* displayManager, Node* node)
{
    Window* win = Windows_Window(&displayManager->windows, node->windowID);
    return win->sdlWin;
}

Node* DisplayManager_GetWindowNodeWithSDLWindow(DisplayManager* displayManager, SDL_Window* window)
{
    for (int i=0; i<Windows_Count(&displayManager->windows); i++) {
        Window* win = Windows_WindowAt(&displayManager->windows, i);
        if (win->sdlWin == window) {
            return win->windowNode;
        }
    }
    return NULL;
}

void DisplayManager_GetLocalMouseCoords(DisplayManager* displayManager, float* outX, float* outY)
{
    if (displayManager->hoveredWindowNode == NULL) {
        *outX = 0;
        *outY = 0;
        return;
    }
    Window* win = Windows_Window(&displayManager->windows, displayManager->hoveredWindowNode->windowID);
    float globalPtsX, globalPtsY;
    int windowPtsX, windowPtsY;
    SDL_GetGlobalMouseState(&globalPtsX, &globalPtsY);
    SDL_GetWindowPosition(win->sdlWin, &windowPtsX, &windowPtsY);
    *outX = globalPtsX - windowPtsX;
    *outY = globalPtsY - windowPtsY;
}

void DisplayManager_SetHoveredWindow(DisplayManager* displayManager, SDL_Window* window)
{
    for (int i=0; i<Windows_Count(&displayManager->windows); i++) {
        Window* win = Windows_WindowAt(&displayManager->windows, i);
        if (win->sdlWin == window) {
            displayManager->hoveredWindowNode = win->windowNode;
            return;
        }
    }
    displayManager->hoveredWindowNode = NULL;
}

inline void SetNodeWindowRepaint(Node* node)
{
    Windows_Window(&GUI.displayManager.windows, node->windowID)->repaint = true;
    GUI.displayManager.uiChanged = true;
}

inline void SetWindowRepaint(Window* window)
{
    window->repaint = true;
    GUI.displayManager.uiChanged = true;
}

inline Window* WindowWithID(int8 windowID)
{
    return Windows_Window(&GUI.displayManager.windows, windowID);
}






int GetFrametime()
{
    int frameTimeMs = 16;
    SDL_DisplayID display = SDL_GetPrimaryDisplay();
    const SDL_DisplayMode* mode = SDL_GetCurrentDisplayMode(display);
    if (mode && mode->refresh_rate > 0) {
        frameTimeMs = 1000 / mode->refresh_rate;
    }
    return frameTimeMs;
}

inline void SetNodeDrawlist_Draw(DisplayManager* displayManager, Node* node)
{
    Window* win = Windows_Window(&displayManager->windows, node->windowID);
    NuWindowDrawlist* list = &win->drawlist;
    Array_Push(&list->drawNodes, &node);
}

inline void SetNodeDrawlist_Clipped(DisplayManager* displayManager, Node* node)
{
    Window* win = Windows_Window(&displayManager->windows, node->windowID);
    NuWindowDrawlist* list = &win->drawlist;
    Array_Push(&list->clippedDrawNodes, &node);
}

inline void SetNodeDrawlist_Canvas(DisplayManager* displayManager, Node* node)
{
    Window* win = Windows_Window(&displayManager->windows, node->windowID);
    NuWindowDrawlist* list = &win->drawlist;
    Array_Push(&list->canvasNodes, &node);
}
