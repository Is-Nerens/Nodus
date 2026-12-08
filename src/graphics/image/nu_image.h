#pragma once

/* Contains definitions and implentation of image resource management for Nodus
 * This includes image data and handles, atlases, filepath -> handle mapping,
 * Image loading / unloading, atlas packing, image CPU/GPU memory management
 */
#include <stdint.h>
#define STB_IMAGE_IMPLEMENTATION
#include <stddef.h>
#include "stb_image.h"
#include "nu_atlas_builder.h"

/* Creates an image resource that Vulkan can work with */
int ImageResource_Create(
    DisplayManager* displayManager,
    uint32 width,
    uint32 height,
    const unsigned char* buffer,
    ImageResource* imageResource)
{
    // Result
    imageResource->image = VK_NULL_HANDLE;
    imageResource->memory = VK_NULL_HANDLE;
    imageResource->view = VK_NULL_HANDLE;
    imageResource->currentLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    imageResource->width = (uint16)width;
    imageResource->height = (uint16)height;
    const VkFormat format        = VK_FORMAT_R8G8B8A8_UNORM;
    const VkDeviceSize imageSize = (VkDeviceSize)width * height * 4;
    VkBuffer stagingBuffer       = VK_NULL_HANDLE;
    VkDeviceMemory stagingMemory = VK_NULL_HANDLE;
    VkCommandBuffer cmd          = VK_NULL_HANDLE;
    VkFence fence                = VK_NULL_HANDLE;

    // Create image
    imageResource->width  = (uint16)width;
    imageResource->height = (uint16)height;
    VkImageCreateInfo imageInfo = {
        .sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType     = VK_IMAGE_TYPE_2D,
        .format        = format,
        .extent        = { width, height, 1 },
        .mipLevels     = 1,
        .arrayLayers   = 1,
        .samples       = VK_SAMPLE_COUNT_1_BIT,
        .tiling        = VK_IMAGE_TILING_OPTIMAL,
        .usage         = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
        .sharingMode   = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED
    };
    if (vkCreateImage(displayManager->device, &imageInfo, NULL, &imageResource->image) != VK_SUCCESS) goto fail;

    // Get memory requirements
    VkMemoryRequirements requirements;
    vkGetImageMemoryRequirements(displayManager->device, imageResource->image, &requirements);
    uint32 memoryTypeIndex = FindMemoryType(displayManager->physicalDevice, requirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (memoryTypeIndex == UINT32_MAX) goto fail;

    // Allocate image memory
    VkMemoryAllocateInfo allocInfo = {
        .sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize  = requirements.size,
        .memoryTypeIndex = memoryTypeIndex
    };
    if (vkAllocateMemory(displayManager->device, &allocInfo, NULL, &imageResource->memory) != VK_SUCCESS) goto fail;
    if (vkBindImageMemory(displayManager->device, imageResource->image, imageResource->memory, 0) != VK_SUCCESS) goto fail;

    // Staging buffer
    VkBufferCreateInfo bufferInfo = {
        .sType       = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size        = imageSize,
        .usage       = VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE
    };
    if (vkCreateBuffer(displayManager->device, &bufferInfo, NULL, &stagingBuffer) != VK_SUCCESS) goto fail;
    VkMemoryRequirements bufReqs;
    vkGetBufferMemoryRequirements(displayManager->device, stagingBuffer, &bufReqs);
    uint32 stagingTypeIndex = FindMemoryType(
        displayManager->physicalDevice,bufReqs.memoryTypeBits,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
    );
    if (stagingTypeIndex == UINT32_MAX) goto fail_staging;
    VkMemoryAllocateInfo stagingAlloc = {
        .sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize  = bufReqs.size,
        .memoryTypeIndex = stagingTypeIndex
    };
    if (vkAllocateMemory(displayManager->device, &stagingAlloc, NULL, &stagingMemory) != VK_SUCCESS) goto fail_staging;
    if (vkBindBufferMemory(displayManager->device, stagingBuffer, stagingMemory, 0) != VK_SUCCESS) goto fail_staging;
    void* mapped = NULL;
    if (vkMapMemory(displayManager->device, stagingMemory, 0, imageSize, 0, &mapped) != VK_SUCCESS) goto fail_staging;
    memcpy(mapped, buffer, (size_t)imageSize);
    vkUnmapMemory(displayManager->device, stagingMemory);

    // Record upload commands
    VkCommandBufferAllocateInfo cmdAlloc = {
        .sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool        = displayManager->commandPool,
        .level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = 1
    };
    if (vkAllocateCommandBuffers(displayManager->device, &cmdAlloc, &cmd) != VK_SUCCESS) goto fail_staging;
    VkCommandBufferBeginInfo beginInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT
    };
    vkBeginCommandBuffer(cmd, &beginInfo);

    // UNDEFINED -> TRANSFER_DST_OPTIMAL
    VkImageMemoryBarrier toTransfer = {
        .sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
        .srcAccessMask       = 0,
        .dstAccessMask       = VK_ACCESS_TRANSFER_WRITE_BIT,
        .oldLayout           = VK_IMAGE_LAYOUT_UNDEFINED,
        .newLayout           = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image               = imageResource->image,
        .subresourceRange    = {
            .aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
            .baseMipLevel   = 0,
            .levelCount     = 1,
            .baseArrayLayer = 0,
            .layerCount     = 1
        }
    };
    vkCmdPipelineBarrier(cmd,
        VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        0, 0, NULL, 0, NULL, 1, &toTransfer);
    VkBufferImageCopy region = {
        .bufferOffset      = 0,
        .bufferRowLength   = 0,
        .bufferImageHeight = 0,
        .imageSubresource  = {
            .aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
            .mipLevel       = 0,
            .baseArrayLayer = 0,
            .layerCount     = 1
        },
        .imageOffset = { 0, 0, 0 },
        .imageExtent = { width, height, 1 }
    };
    vkCmdCopyBufferToImage(cmd, stagingBuffer, imageResource->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

    // TRANSFER_DST_OPTIMAL -> SHADER_READ_ONLY_OPTIMAL
    VkImageMemoryBarrier toShader = {
        .sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
        .srcAccessMask       = VK_ACCESS_TRANSFER_WRITE_BIT,
        .dstAccessMask       = VK_ACCESS_SHADER_READ_BIT,
        .oldLayout           = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        .newLayout           = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image               = imageResource->image,
        .subresourceRange    = {
            .aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
            .baseMipLevel   = 0,
            .levelCount     = 1,
            .baseArrayLayer = 0,
            .layerCount     = 1
        }
    };
    vkCmdPipelineBarrier(cmd,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
        0, 0, NULL, 0, NULL, 1, &toShader);
    vkEndCommandBuffer(cmd);

    // Submit and wait
    VkFenceCreateInfo fenceInfo = { .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
    if (vkCreateFence(displayManager->device, &fenceInfo, NULL, &fence) != VK_SUCCESS) goto fail_cmd;
    VkSubmitInfo submit = {
        .sType              = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .commandBufferCount = 1,
        .pCommandBuffers    = &cmd
    };
    if (vkQueueSubmit(displayManager->graphicsQueue, 1, &submit, fence) != VK_SUCCESS) goto fail_fence;
    vkWaitForFences(displayManager->device, 1, &fence, VK_TRUE, UINT64_MAX);
    vkDestroyFence(displayManager->device, fence, NULL);
    vkFreeCommandBuffers(displayManager->device, displayManager->commandPool, 1, &cmd);
    vkDestroyBuffer(displayManager->device, stagingBuffer, NULL);
    vkFreeMemory(displayManager->device, stagingMemory, NULL);

    // Create the view
    VkImageViewCreateInfo viewInfo = {
        .sType    = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image    = imageResource->image,
        .viewType = VK_IMAGE_VIEW_TYPE_2D,
        .format   = format,
        .subresourceRange = {
            .aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
            .baseMipLevel   = 0,
            .levelCount     = 1,
            .baseArrayLayer = 0,
            .layerCount     = 1
        }
    };
    if (vkCreateImageView(displayManager->device, &viewInfo, NULL, &imageResource->view) != VK_SUCCESS) goto fail;

    imageResource->currentLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

    return 1;

fail_fence:
    vkDestroyFence(displayManager->device, fence, NULL);
fail_cmd:
    vkFreeCommandBuffers(displayManager->device, displayManager->commandPool, 1, &cmd);
fail_staging:
    if (stagingBuffer) vkDestroyBuffer(displayManager->device, stagingBuffer, NULL);
    if (stagingMemory) vkFreeMemory(displayManager->device, stagingMemory, NULL);
fail:
    if (imageResource->view) vkDestroyImageView(displayManager->device, imageResource->view, NULL);
    if (imageResource->image) vkDestroyImage(displayManager->device, imageResource->image, NULL);
    if (imageResource->memory) vkFreeMemory(displayManager->device, imageResource->memory, NULL);
    *imageResource = (ImageResource){0};
    return 0;
}

void ImageResource_Destroy(ImageResource* imageResource, VkDevice device)
{
    if (imageResource->view) vkDestroyImageView(device, imageResource->view, NULL);
    if (imageResource->image) vkDestroyImage(device, imageResource->image, NULL);
    if (imageResource->memory) vkFreeMemory(device, imageResource->memory, NULL);
}

/* Creates the shared Vulkan infrastructure for the bindless image descriptor set:
 * layout, pool, sampler, and a 1x1 white dummy image used to fill unused
 * slots in the bindless array. Call once, after DisplayManager has a
 * valid device, and before ImageResourceManager_FlushImagesToGPU. */
int ImageResourceManager_CreateVulkanDevices(ImageResourceManager* resourceManager, DisplayManager* displayManager)
{
    VkDevice device = displayManager->device;
    VkPhysicalDevice physicalDevice = displayManager->physicalDevice;

    // 0. Query bindless texture cap
    VkPhysicalDeviceDescriptorIndexingProperties indexingProps = {0};
    indexingProps.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_PROPERTIES;
    VkPhysicalDeviceProperties2 props2 = {0};
    props2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    props2.pNext = &indexingProps;
    vkGetPhysicalDeviceProperties2(physicalDevice, &props2);
    resourceManager->bindlessMaxTextures = 4096;
    if (indexingProps.maxPerStageDescriptorUpdateAfterBindSampledImages < resourceManager->bindlessMaxTextures) {
        resourceManager->bindlessMaxTextures = indexingProps.maxPerStageDescriptorUpdateAfterBindSampledImages;
    }

    // 1. Descriptor set layout: binding 0 = sampler2D uTextures[], fragment stage
    VkDescriptorSetLayoutBinding texBinding = {0};
    texBinding.binding            = 0;
    texBinding.descriptorType     = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    texBinding.descriptorCount    = resourceManager->bindlessMaxTextures;
    texBinding.stageFlags         = VK_SHADER_STAGE_FRAGMENT_BIT;
    texBinding.pImmutableSamplers = NULL;

    VkDescriptorBindingFlags bindingFlags =
        VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT |
        VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT;

    VkDescriptorSetLayoutBindingFlagsCreateInfo bindingFlagsInfo = {0};
    bindingFlagsInfo.sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO;
    bindingFlagsInfo.bindingCount  = 1;
    bindingFlagsInfo.pBindingFlags = &bindingFlags;

    VkDescriptorSetLayoutCreateInfo lci = {0};
    lci.sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    lci.pNext        = &bindingFlagsInfo;
    lci.flags        = VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT;
    lci.bindingCount = 1;
    lci.pBindings    = &texBinding;
    if (vkCreateDescriptorSetLayout(device, &lci, NULL, &resourceManager->setLayout) != VK_SUCCESS) {
        ErrorSystem_AddError(&GUI.errorSystem, "<Vulkan Error> image descriptor set layout failed");
        return 0;
    }

    // 2. Descriptor pool: 1 set × bindlessMaxTextures combined-image-samplers
    VkDescriptorPoolSize poolSize = {0};
    poolSize.type            = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    poolSize.descriptorCount = resourceManager->bindlessMaxTextures;

    VkDescriptorPoolCreateInfo pci = {0};
    pci.sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    pci.flags         = VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT;
    pci.maxSets       = 1;
    pci.poolSizeCount = 1;
    pci.pPoolSizes    = &poolSize;
    if (vkCreateDescriptorPool(device, &pci, NULL, &resourceManager->pool) != VK_SUCCESS) {
        vkDestroyDescriptorSetLayout(device, resourceManager->setLayout, NULL);
        resourceManager->setLayout = VK_NULL_HANDLE;
        ErrorSystem_AddError(&GUI.errorSystem, "<Vulkan Error> image descriptor pool failed");
        return 0;
    }

    // 3. Shared sampler: linear + clamp-to-edge
    VkSamplerCreateInfo samplerInfo = {0};
    samplerInfo.sType        = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    samplerInfo.magFilter    = VK_FILTER_LINEAR;
    samplerInfo.minFilter    = VK_FILTER_LINEAR;
    samplerInfo.mipmapMode   = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.anisotropyEnable = VK_FALSE;
    samplerInfo.maxLod       = 0.0f;
    samplerInfo.borderColor  = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
    samplerInfo.unnormalizedCoordinates = VK_FALSE;
    if (vkCreateSampler(device, &samplerInfo, NULL, &resourceManager->sampler) != VK_SUCCESS) {
        vkDestroyDescriptorPool(device, resourceManager->pool, NULL);
        vkDestroyDescriptorSetLayout(device, resourceManager->setLayout, NULL);
        resourceManager->pool = VK_NULL_HANDLE;
        resourceManager->setLayout = VK_NULL_HANDLE;
        ErrorSystem_AddError(&GUI.errorSystem, "<Vulkan Error> image sampler failed");
        return 0;
    }

    // 4. 1x1 white dummy image (fills unused slots in the bindless array)
    static const unsigned char whitePixel[4] = { 255, 255, 255, 255 };
    ImageResource dummy;
    if (!ImageResource_Create(displayManager, 1, 1, whitePixel, &dummy)) {
        vkDestroySampler(device, resourceManager->sampler, NULL);
        vkDestroyDescriptorPool(device, resourceManager->pool, NULL);
        vkDestroyDescriptorSetLayout(device, resourceManager->setLayout, NULL);
        resourceManager->sampler   = VK_NULL_HANDLE;
        resourceManager->pool      = VK_NULL_HANDLE;
        resourceManager->setLayout = VK_NULL_HANDLE;
        ErrorSystem_AddError(&GUI.errorSystem, "<Vulkan Error> image dummy creation failed");
        return 0;
    }
    resourceManager->dummyImage  = dummy.image;
    resourceManager->dummyMemory = dummy.memory;
    resourceManager->dummyView   = dummy.view;

    // 5. Allocate the single bindless set and fill every slot with the dummy
    VkDescriptorSetAllocateInfo ai = {0};
    ai.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    ai.descriptorPool     = resourceManager->pool;
    ai.descriptorSetCount = 1;
    ai.pSetLayouts        = &resourceManager->setLayout;
    if (vkAllocateDescriptorSets(device, &ai, &resourceManager->bindlessSet) != VK_SUCCESS) {
        vkDestroyImageView(device, resourceManager->dummyView, NULL);
        vkDestroyImage(device, resourceManager->dummyImage, NULL);
        vkFreeMemory(device, resourceManager->dummyMemory, NULL);
        vkDestroySampler(device, resourceManager->sampler, NULL);
        vkDestroyDescriptorPool(device, resourceManager->pool, NULL);
        vkDestroyDescriptorSetLayout(device, resourceManager->setLayout, NULL);
        resourceManager->dummyView   = VK_NULL_HANDLE;
        resourceManager->dummyImage  = VK_NULL_HANDLE;
        resourceManager->dummyMemory = VK_NULL_HANDLE;
        resourceManager->sampler     = VK_NULL_HANDLE;
        resourceManager->pool        = VK_NULL_HANDLE;
        resourceManager->setLayout   = VK_NULL_HANDLE;
        ErrorSystem_AddError(&GUI.errorSystem, "<Vulkan Error> bindless descriptor set allocation failed");
        return 0;
    }

    VkDescriptorImageInfo* initialInfos = malloc(sizeof(VkDescriptorImageInfo) * resourceManager->bindlessMaxTextures);
    if (!initialInfos) {
        ErrorSystem_AddError(&GUI.errorSystem, "<Vulkan Error> bindless dummy init allocation failed");
        return 0;
    }
    for (uint32 i = 0; i < resourceManager->bindlessMaxTextures; i++) {
        initialInfos[i].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        initialInfos[i].sampler     = resourceManager->sampler;
        initialInfos[i].imageView   = resourceManager->dummyView;
    }
    VkWriteDescriptorSet initialWrite = {0};
    initialWrite.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    initialWrite.dstSet          = resourceManager->bindlessSet;
    initialWrite.dstBinding      = 0;
    initialWrite.dstArrayElement = 0;
    initialWrite.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    initialWrite.descriptorCount = resourceManager->bindlessMaxTextures;
    initialWrite.pImageInfo      = initialInfos;
    vkUpdateDescriptorSets(device, 1, &initialWrite, 0, NULL);
    free(initialInfos);

    return 1;
}

/* Initialises an image resource manager and its underlying datastructures */
void ImageResourceManager_Init(ImageResourceManager* resourceManager, DisplayManager* displayManager)
{
    resourceManager->buildersCreated = 0;
    Array_Init(&resourceManager->imageViews, sizeof(ImageView), 128);
    Array_Init(&resourceManager->imageResources, sizeof(ImageResource), 64);
    Array_Init(&resourceManager->imagesAwaitingDescriptorSets, sizeof(int), 32);
    Array_Init(&resourceManager->viewFreeSlots, sizeof(int), 32);
    Array_Init(&resourceManager->resourceFreeSlots, sizeof(int), 32);
    LinearStringmap_Init(&resourceManager->filepathToHandleMap, sizeof(ImageFilepathHandle), 20, 512);
    ImageResourceManager_CreateVulkanDevices(resourceManager, displayManager);
}

/* Frees datastructures and image memory belonging to an image resource manager */
void ImageResourceManager_Free(ImageResourceManager* resourceManager, DisplayManager* displayManager)
{
    VkDevice device = displayManager->device;

    // Destroy descriptor pool
    if (resourceManager->pool != VK_NULL_HANDLE) {
        vkDestroyDescriptorPool(device, resourceManager->pool, NULL);
        resourceManager->pool = VK_NULL_HANDLE;
    }

    // Destroy set layout
    if (resourceManager->setLayout != VK_NULL_HANDLE) {
        vkDestroyDescriptorSetLayout(device, resourceManager->setLayout, NULL);
        resourceManager->setLayout = VK_NULL_HANDLE;
    }

    // The sampler is no longer referenced once the descriptor sets are gone.
    if (resourceManager->sampler != VK_NULL_HANDLE) {
        vkDestroySampler(device, resourceManager->sampler, NULL);
        resourceManager->sampler = VK_NULL_HANDLE;
    }

    // The 1x1 white dummy image: view, then image, then memory (in that
    // order — memory must outlive the image bound to it).
    if (resourceManager->dummyView != VK_NULL_HANDLE) {
        vkDestroyImageView(device, resourceManager->dummyView, NULL);
        resourceManager->dummyView = VK_NULL_HANDLE;
    }
    if (resourceManager->dummyImage != VK_NULL_HANDLE) {
        vkDestroyImage(device, resourceManager->dummyImage, NULL);
        resourceManager->dummyImage = VK_NULL_HANDLE;
    }
    if (resourceManager->dummyMemory != VK_NULL_HANDLE) {
        vkFreeMemory(device, resourceManager->dummyMemory, NULL);
        resourceManager->dummyMemory = VK_NULL_HANDLE;
    }

    // Free Image Resources
    for (size_t i=0; i<Array_Length(&resourceManager->imageResources); i++) {
        ImageResource* image = Array_Get(&resourceManager->imageResources, i);
        ImageResource_Destroy(image, displayManager->device);
    }
    Array_Free(&resourceManager->imageResources);

    // Free Image Views
    Array_Free(&resourceManager->imageViews);

    // Free Atlas Builders
    for (int i=0; i<resourceManager->buildersCreated; i++) {
        AtlasBuilder_Free(&resourceManager->builders[i]);
    }

    // Free other structures
    Array_Free(&resourceManager->imagesAwaitingDescriptorSets);
    Array_Free(&resourceManager->viewFreeSlots);
    Array_Free(&resourceManager->resourceFreeSlots);
    LinearStringmap_Free(&resourceManager->filepathToHandleMap);
}

/* Creates image resources / atlases from any remaining "in-progress" atlas builds */
void ImageResourceManager_CreateImageResourcesFromPartialAtlasBuilds(ImageResourceManager* resourceManager, DisplayManager* displayManager)
{
    for (int i=0; i<resourceManager->buildersCreated; i++) {
        AtlasBuilder* builder = &resourceManager->builders[i];

        // Builder is empty -> skip
        if (builder->imageResourceIndex == -1) continue;

        // Create image resource
        ImageResource* imageResource = Array_Get(&resourceManager->imageResources, builder->imageResourceIndex);
        ImageResource_Create(displayManager, builder->w, builder->h, builder->buffer, imageResource);

        // Add to array of images waiting to be added to a descriptorset
        Array_Push(&resourceManager->imagesAwaitingDescriptorSets, &builder->imageResourceIndex);

        // Clear builder
        AtlasBuilder_Clear(builder);
    }
    resourceManager->buildersCreated = 0;
}

static void ImageResourceManager_WriteDescriptorSlot(ImageResourceManager* resourceManager, DisplayManager* displayManager, uint32 imageResourceIndex)
{
    if (imageResourceIndex >= resourceManager->bindlessMaxTextures) return;

    // Write slot
    ImageResource* resource = Array_Get(&resourceManager->imageResources, imageResourceIndex);
    VkDescriptorImageInfo info = {0};
    info.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    info.sampler     = resourceManager->sampler;
    info.imageView   = resource->view != VK_NULL_HANDLE ? resource->view : resourceManager->dummyView;
    VkWriteDescriptorSet write = {0};
    write.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    write.dstSet          = resourceManager->bindlessSet;
    write.dstBinding      = 0;
    write.dstArrayElement = imageResourceIndex;
    write.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    write.descriptorCount = 1;
    write.pImageInfo      = &info;
    vkUpdateDescriptorSets(displayManager->device, 1, &write, 0, NULL);
}

void ImageResourceManager_ClearDescriptorSlot(ImageResourceManager* resourceManager, DisplayManager* displayManager, uint32 imageResourceIndex)
{
    if (imageResourceIndex >= resourceManager->bindlessMaxTextures) return;
    VkDescriptorImageInfo info = {0};
    info.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    info.sampler     = resourceManager->sampler;
    info.imageView   = resourceManager->dummyView;
    VkWriteDescriptorSet write = {0};
    write.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    write.dstSet          = resourceManager->bindlessSet;
    write.dstBinding      = 0;
    write.dstArrayElement = imageResourceIndex;
    write.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    write.descriptorCount = 1;
    write.pImageInfo      = &info;
    vkUpdateDescriptorSets(displayManager->device, 1, &write, 0, NULL);
}

void ImageResourceManager_FlushImagesToGPU(ImageResourceManager* resourceManager, DisplayManager* displayManager)
{
    // Create images from partial atlas builds
    ImageResourceManager_CreateImageResourcesFromPartialAtlasBuilds(resourceManager, displayManager);

    // Flush pending descriptor updates
    uint32 count = Array_Length(&resourceManager->imagesAwaitingDescriptorSets);
    for (uint32 i=0; i<count; i++) {
        uint32* imageResourceIndex = Array_Get(&resourceManager->imagesAwaitingDescriptorSets, i);
        ImageResourceManager_WriteDescriptorSlot(resourceManager, displayManager, *imageResourceIndex);
    }
    Array_Clear(&resourceManager->imagesAwaitingDescriptorSets);
}

/* Returns the width and height of an image, given an image handle */
void ImageResourceManager_GetImageSize(ImageResourceManager* resourceManager, int imageHandle, uint16* w, uint16* h)
{
    ImageView* imageView = Array_Get(&resourceManager->imageViews, imageHandle - 1);
    *w = imageView->w;
    *h = imageView->h;
}

/* Returns image handle of a loaded image, given its filepath */
int ImageResourceManager_ImageHandleFromFilepath(ImageResourceManager* resourceManager, const char* filepath)
{
    void* found = LinearStringmap_Get(&resourceManager->filepathToHandleMap, filepath);
    if (found == NULL) return 0;
    return ((ImageFilepathHandle*)found)->imageHandle;
}

int ImageResourceManager_AddNewImageResource(ImageResourceManager* resourceManager)
{
    if (Array_Length(&resourceManager->imageResources) >= resourceManager->bindlessMaxTextures) {
        ErrorSystem_AddError(&GUI.errorSystem, "<Vulkan Error> bindless texture cap exceeded");
        return -1;
    }
    uint32 resourceFreeSlotsLen = Array_Length(&resourceManager->resourceFreeSlots);
    int resourceIndex;
    if (resourceFreeSlotsLen > 0) {
        resourceIndex = *(int*)Array_Get(&resourceManager->resourceFreeSlots, resourceFreeSlotsLen - 1);
        Array_DeleteBackfill(&resourceManager->resourceFreeSlots, resourceFreeSlotsLen - 1);
    }
    else {
        Array_PushEmpty(&resourceManager->imageResources);
        resourceIndex = Array_Length(&resourceManager->imageResources) - 1;
    }
    ImageResource* imageResource = Array_Get(&resourceManager->imageResources, resourceIndex);
    imageResource->imageViewCount = 0;
    return resourceIndex;
}

int ImageResourceManager_AddNewImageView(ImageResourceManager* resourceManager, int imageResourceIndex, const char* imageFilepath)
{
    uint32 viewFreeSlotsLen = Array_Length(&resourceManager->viewFreeSlots);
    int viewIndex;
    if (viewFreeSlotsLen > 0) {
        viewIndex = *(int*)Array_Get(&resourceManager->viewFreeSlots, viewFreeSlotsLen - 1);
        Array_DeleteBackfill(&resourceManager->viewFreeSlots, viewFreeSlotsLen - 1);
    }
    else {
        Array_PushEmpty(&resourceManager->imageViews);
        viewIndex = Array_Length(&resourceManager->imageViews) - 1;
    }
    ImageView* imageView = Array_Get(&resourceManager->imageViews, viewIndex);
    ImageResource* imageResource = Array_Get(&resourceManager->imageResources, imageResourceIndex);
    imageResource->imageViewCount++;
    imageView->imageResourceIndex = imageResourceIndex;
    imageView->filepath = imageFilepath;
    imageView->nodeReferenceCount = 0;
    imageView->styleReferenceCount = 0;
    return viewIndex;
}

/* Loads an image from disk, small images are packed into atlasses. returns image handle */

int ImageResourceManager_LoadImage(ImageResourceManager* resourceManager, DisplayManager* displayManager, const char* filepath)
{
    // Load from disk using STB_Image
    int w, h, n;
    byte* buffer = stbi_load(filepath, &w, &h, &n, 4); // Force RGBA
    if (!buffer) return 0;

    // Get / create filepathHandle struct and store / get stored image filepath string
    const char* storedStableFilepathString;
    ImageFilepathHandle* storedFilepathHandle;
    storedFilepathHandle = (ImageFilepathHandle*)LinearStringmap_Get(&resourceManager->filepathToHandleMap, filepath);
    if (storedFilepathHandle) {
        storedStableFilepathString = storedFilepathHandle->filepath;
    }
    else // if filepath has not been added before -> save filepath string and add handle to map
    {
        ImageFilepathHandle filepathHandle;
        filepathHandle.imageHandle = 0;
        filepathHandle.filepath = NULL;
        storedStableFilepathString = LinearStringmap_Set(&resourceManager->filepathToHandleMap, filepath, &filepathHandle);
        storedFilepathHandle = (ImageFilepathHandle*)LinearStringmap_Get(&resourceManager->filepathToHandleMap, filepath);
        storedFilepathHandle->filepath = storedStableFilepathString;
    }

    int imageHandle;

    // If image is small -> pack into an atlas builder
    if (w <= 128 && h <= 128)
    {
        int atlasSize = 256;

        // Search atlas builders to find one that the image can fit into
        AtlasBuilder* builder = NULL;
        for (int i=0; i<resourceManager->buildersCreated; i++) {
            AtlasBuilder* candidateBuilder = &resourceManager->builders[i];
            if (AtlasBuilder_CanFit(candidateBuilder, w, h)) {
                builder = candidateBuilder;
                break;
            }
        }

        // Did not find a builder
        if (!builder)
        {
            // Less than 3 builders have been created -> create a new one lazily
            if (resourceManager->buildersCreated < 3)
            {
                // Create builder
                builder = &resourceManager->builders[resourceManager->buildersCreated];
                AtlasBuilder_Init(builder, 256, 256);

                // Create a new empty image resource struct for the new builder
                int imageResourceIndex = ImageResourceManager_AddNewImageResource(resourceManager);
                if (imageResourceIndex < 0) { stbi_image_free(buffer); return 0; }
                builder->imageResourceIndex = imageResourceIndex;

                // Increment
                resourceManager->buildersCreated++;
            }
            // Commit the most full builder atlas, clear and reuse it
            else
            {
                // Find the most full atlas builder
                AtlasBuilder* mostFullBuilder = &resourceManager->builders[0];
                uint16 maxShelfHeight = mostFullBuilder->shelfHeight;
                for (int i=1; i<resourceManager->buildersCreated; i++) {
                    AtlasBuilder* candidateBuilder = &resourceManager->builders[i];
                    if (candidateBuilder->shelfHeight > maxShelfHeight) {
                        maxShelfHeight = candidateBuilder->shelfHeight;
                        mostFullBuilder = candidateBuilder;
                    }
                }

                // Create the image resource that the most full builder was working on
                ImageResource* imageResource = Array_Get(&resourceManager->imageResources, mostFullBuilder->imageResourceIndex);
                ImageResource_Create(displayManager, mostFullBuilder->w, mostFullBuilder->h, mostFullBuilder->buffer, imageResource);

                // Add to array of images waiting to be added to a descriptorset
                Array_Push(&resourceManager->imagesAwaitingDescriptorSets, &mostFullBuilder->imageResourceIndex);

                // Set and clear
                builder = mostFullBuilder;
                AtlasBuilder_Clear(mostFullBuilder);

                // Create a new empty image resource struct for the recycled builder
                int imageResourceIndex = ImageResourceManager_AddNewImageResource(resourceManager);
                if (imageResourceIndex < 0) { stbi_image_free(buffer); return 0; }
                builder->imageResourceIndex = imageResourceIndex;
            }
        }

        // Blit image onto builder atlas and compute UVs
        uint16 x, y;
        AtlasBuilder_AddImage(builder, buffer, w, h, &x, &y);
        int imageViewIndex = ImageResourceManager_AddNewImageView(resourceManager, builder->imageResourceIndex, storedStableFilepathString);
        ImageView* imageView = Array_Get(&resourceManager->imageViews, imageViewIndex);
        float atlasW = (float)builder->w;
        float atlasH = (float)builder->h;
        imageView->u0 = (float)x / atlasW;
        imageView->v0 = (float)y / atlasH;
        imageView->u1 = (float)(x + w) / atlasW;
        imageView->v1 = (float)(y + h) / atlasH;
        imageView->w = w;
        imageView->h = h;

        // Get image handle
        imageHandle = imageViewIndex + 1;
    }
    // Image is large
    else
    {
        // Create an image resource
        int imageResourceIndex = ImageResourceManager_AddNewImageResource(resourceManager);
        if (imageResourceIndex < 0) { stbi_image_free(buffer); return 0; }
        ImageResource* imageResource = Array_Get(&resourceManager->imageResources, imageResourceIndex);
        ImageResource_Create(displayManager, w, h, buffer, imageResource);

        // Add to array of images waiting to be added to a descriptorset
        Array_Push(&resourceManager->imagesAwaitingDescriptorSets, &imageResourceIndex);

        // Create an image view
        int imageViewIndex = ImageResourceManager_AddNewImageView(resourceManager, imageResourceIndex, storedStableFilepathString);
        ImageView* imageView = Array_Get(&resourceManager->imageViews, imageViewIndex);
        imageView->u0 = 0.0f;
        imageView->v0 = 0.0f;
        imageView->u1 = 1.0f;
        imageView->v1 = 1.0f;
        imageView->w = w;
        imageView->h = h;

        // Get image handle
        imageHandle = imageViewIndex + 1;
    }

    // Store the handle
    storedFilepathHandle->imageHandle = imageHandle;

    // free stb image bufffer
    stbi_image_free(buffer);

    // Success
    return imageHandle;
}

inline int ImageResourceManager_GetImageHandle(ImageResourceManager* resourceManager, const char* filepath)
{
    void* found = LinearStringmap_Get(&resourceManager->filepathToHandleMap, filepath);
    if (found == NULL) return 0;
    ImageFilepathHandle* filepathHandle = (ImageFilepathHandle*)found;
    return filepathHandle->imageHandle;
}

inline ImageResource* ImageResourceManager_GetImageResource(ImageResourceManager* resourceManager, int imageHandle)
{
    ImageView* imageView = Array_Get(&resourceManager->imageViews, imageHandle - 1);
    ImageResource* imageResource = Array_Get(&resourceManager->imageResources, imageView->imageResourceIndex);
    return imageResource;
}

inline ImageView* ImageResourceManager_GetImageView(ImageResourceManager* resourceManager, int imageHandle)
{
    ImageView* imageView = Array_Get(&resourceManager->imageViews, imageHandle - 1);
    return imageView;
}

inline void ImageResourceManager_IncrementImageStyleReferenceCount(ImageResourceManager* resourceManager, int imageHandle)
{
    ImageView* imageView = ImageResourceManager_GetImageView(resourceManager, imageHandle);
    imageView->styleReferenceCount++;
}

inline void ImageResourceManager_DecrementImageStyleReferenceCount(ImageResourceManager* resourceManager, int imageHandle)
{
    ImageView* imageView = ImageResourceManager_GetImageView(resourceManager, imageHandle);
    imageView->styleReferenceCount--;
}

inline void ImageResourceManager_IncrementImageNodeReferenceCount(ImageResourceManager* resourceManager, int imageHandle)
{
    ImageView* imageView = ImageResourceManager_GetImageView(resourceManager, imageHandle);
    imageView->nodeReferenceCount++;
}

inline void ImageResourceManager_DecrementImageNodeReferenceCount(ImageResourceManager* resourceManager, int imageHandle)
{
    ImageView* imageView = ImageResourceManager_GetImageView(resourceManager, imageHandle);
    imageView->nodeReferenceCount--;
}

bool ImageResourceManager_FreeImage(ImageResourceManager* resourceManager, DisplayManager* displayManager, int imageHandle)
{
    ImageView* imageView = ImageResourceManager_GetImageView(resourceManager, imageHandle);

    // Cannot free if already freed OR image is still in use (prevents serious bugs)
    if (imageView->imageResourceIndex < 0 || imageView->nodeReferenceCount > 0 || imageView->styleReferenceCount > 0) return false;

    ImageResource* imageResource = Array_Get(&resourceManager->imageResources, imageView->imageResourceIndex);
    imageResource->imageViewCount--;

    // Safe to delete the image resource
    if (imageResource->imageViewCount == 0) {
        ImageResource_Destroy(imageResource, displayManager->device);
        ImageResourceManager_ClearDescriptorSlot(resourceManager, displayManager, imageView->imageResourceIndex);
        Array_Push(&resourceManager->resourceFreeSlots, &imageView->imageResourceIndex);
    }

    // Update filepath mapping to set image handle to 0
    ImageFilepathHandle* filepathHandle = (ImageFilepathHandle*)LinearStringmap_Get(&resourceManager->filepathToHandleMap, imageView->filepath);
    if (filepathHandle) filepathHandle->imageHandle = 0;

    // Delete image view
    imageView->filepath = NULL;
    imageView->imageResourceIndex = -1;
    imageView->nodeReferenceCount = 0;
    imageView->styleReferenceCount = 0;
    int viewIndex = imageHandle - 1;
    Array_Push(&resourceManager->viewFreeSlots, &viewIndex);

    // Success
    return true;
}
