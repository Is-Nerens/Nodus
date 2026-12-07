#pragma once

// Represents and image that can exist on the GPU
typedef struct {
    VkImage image;
    VkDeviceMemory memory;
    VkImageView view;
    VkImageLayout currentLayout;
    uint16 width;
    uint16 height;
    uint16 imageViewCount;
} ImageResource;

typedef struct {
    unsigned char* buffer;
    uint16 w, h;
    uint16 x, y, shelfHeight;
    int32 imageResourceIndex;
} AtlasBuilder;

/* Represents a region of an image resource
 * An image resource may have 1 or many views (if the resource is an atlas)
 */
typedef struct {
    const char* filepath;
    float32 u0, v0;
    float32 u1, v1;
    uint16 w, h;
    int32 imageResourceIndex;
    uint32 nodeReferenceCount;
    uint32 styleReferenceCount;
} ImageView;

typedef struct ImageFilepathHandle {
    int imageHandle;
    const char* filepath;
} ImageFilepathHandle;

typedef struct {
    LinearStringmap filepathToHandleMap;
    AtlasBuilder builders[3]; // Builders pack small images into image resources at startup
    int32 buildersCreated;
    Array imageViews;
    Array imageResources;
    Array imagesAwaitingDescriptorSets;
    Array viewFreeSlots;
    Array resourceFreeSlots;

    VkDescriptorSet bindlessSet;
    uint32 bindlessMaxTextures;

    // Shared Vulkan infrastructure for bindless descriptor set
    VkDescriptorSetLayout setLayout;     // binding 0: sampler2D[], fragment stage
    VkDescriptorPool      pool;          // sized for bindlessMaxTextures descriptors, 1 set
    VkSampler             sampler;       // shared; linear + clamp for now

    // 1x1 white, fills unused slots in the bindless array
    VkImage               dummyImage;
    VkDeviceMemory        dummyMemory;
    VkImageView           dummyView;
} ImageResourceManager;
