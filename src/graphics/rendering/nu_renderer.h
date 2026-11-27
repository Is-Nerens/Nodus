#pragma once

#include "nu_renderer_structures.h"
void NU_DrawVertexSDFList(
    Window* window,
    DisplayManager* displayManager,
    VertexSDFList* vertexList,
    float offsetX,
    float offsetY,
    float scissorTop,
    float scissorBottom,
    float scissorLeft,
    float scissorRight,
    bool MSAA_4X)
{
    // Skip draw if there is no data
    if (VertexSDFList_VertexCount(vertexList) == 0 || VertexSDFList_IndexCount(vertexList) == 0) return;

    // Get the command buffer
    VkCommandBuffer cmd = Window_CurrentCommandBuffer(window);

    // Bind pipeline
    vkCmdBindPipeline(
        cmd,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        MSAA_4X ? displayManager->pipelines.vertexRGBPipelineMSAA4X.handle : displayManager->pipelines.vertexRGBPipeline.handle
    );

    // Viewport / scissor
    VkViewport vp = {
        0.0f, 0.0f,
        Swapchain_Width(&window->swapchain),
        Swapchain_Height(&window->swapchain),
        0.0f, 1.0f
    };
    VkRect2D sc = {
        .offset = {
            .x = (uint32)scissorLeft,
            .y = (uint32)scissorTop },
        .extent = {
            .width  = (uint32)(scissorRight - scissorLeft),
            .height = (uint32)(scissorBottom - scissorTop)
        }
    };
    vkCmdSetViewport(cmd, 0, 1, &vp);
    vkCmdSetScissor(cmd, 0, 1, &sc);

    // Push constants
    // 4 floats: screenW, screenH, offsetX, offsetY
    float push[4] = {
        Swapchain_Width(&window->swapchain),
        Swapchain_Height(&window->swapchain),
        offsetX,
        offsetY
    };
    vkCmdPushConstants(cmd, displayManager->pipelines.vertexRGBPipeline.layout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(push), push);

    // Allocate vertex buffer space in the GPU arena
    VkDeviceSize vertBytes = VertexSDFList_VertexBytes(vertexList);
    ArenaAllocGPU vertAlloc = ArenaAllocatorGPU_Alloc(&displayManager->gpuArenaAlloc, vertBytes, 16);
    if (vertAlloc.buffer == VK_NULL_HANDLE) {
        ErrorSystem_AddError(&GUI.errorSystem, "<Vulkan Error> vertexRGB vertex arena alloc failed");
        return;
    }
    memcpy((char*)vertAlloc.mapped + vertAlloc.offset, vertexList->vertices, (size_t)vertBytes);

    // Allocate index buffer space in the GPU arean
    VkDeviceSize idxBytes = VertexSDFList_IndexBytes(vertexList);
    ArenaAllocGPU idxAlloc = ArenaAllocatorGPU_Alloc(&displayManager->gpuArenaAlloc, idxBytes, 16);
    if (idxAlloc.buffer == VK_NULL_HANDLE) {
        ErrorSystem_AddError(&GUI.errorSystem, "<Vulkan Error> vertexRGB index arena alloc failed");
        return;
    }
    memcpy((char*)idxAlloc.mapped + idxAlloc.offset, vertexList->indices, (size_t)idxBytes);

    // Bind vertex + index buffers
    vkCmdBindVertexBuffers(cmd, 0, 1, &vertAlloc.buffer, &vertAlloc.offset);
    vkCmdBindIndexBuffer(cmd, idxAlloc.buffer, idxAlloc.offset, VK_INDEX_TYPE_UINT32);

    // Draw
    vkCmdDrawIndexed(cmd, VertexSDFList_IndexCount(vertexList), 1, 0, 0, 0);
}

void NU_DrawBorderRects(
    Window* window,
    DisplayManager* displayManager,
    Array* borderRects,
    bool MSAA_4X)
{
    if (Array_Length(borderRects) == 0) return;

    VkCommandBuffer cmd = Window_CurrentCommandBuffer(window);


    // Bind pipeline
    vkCmdBindPipeline(
        cmd,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        MSAA_4X ? displayManager->pipelines.borderRectPipelineMSAA4X.handle : displayManager->pipelines.borderRectPipeline.handle
    );

    // Dynamic viewport / scissor (full window)
    VkViewport vp = {
        0.0f, 0.0f,
        Swapchain_Width(&window->swapchain),
        Swapchain_Height(&window->swapchain),
        0.0f, 1.0f
    };
    VkRect2D sc = {
        {0, 0},
        {
            Swapchain_Width(&window->swapchain),
            Swapchain_Height(&window->swapchain)
        }
    };
    vkCmdSetViewport(cmd, 0, 1, &vp);
    vkCmdSetScissor(cmd, 0, 1, &sc);

    // Push consstants
    float push[3] = {
        Swapchain_Width(&window->swapchain),
        Swapchain_Height(&window->swapchain),
        window->renderScale
    };
    vkCmdPushConstants(cmd, displayManager->pipelines.borderRectPipeline.layout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(push), push);

    // ---- Allocate instance data from the arena ----
    //
    // The arena gives us a (VkBuffer, VkDeviceSize offset) pair that stays
    // valid until the slot is swapped back in N frames. We write directly
    // into the mapped pointer.
    VkDeviceSize bytes = borderRects->size * borderRects->elementSize;

    // Vertex attributes need 4-byte alignment at minimum, and some drivers
    // prefer 16. 16 is the safe choice and costs nothing.
    ArenaAllocGPU alloc = ArenaAllocatorGPU_Alloc(&displayManager->gpuArenaAlloc, bytes, 16);
    if (alloc.buffer == VK_NULL_HANDLE) {
        ErrorSystem_AddError(&GUI.errorSystem, "<Vulkan Error> border rect arena alloc failed");
        return;
    }

    // Find the mapped pointer for this (buffer, offset).
    //
    // The arena doesn't return the mapped pointer directly, only the buffer
    // and offset. You need a way to get from a VkBuffer back to its mapped
    // memory. Two options:
    //
    //   (a) add a `void* mapped` field to ArenaAllocGPU so the allocator
    //       returns it (recommended — one-line change to the arena).
    //
    //   (b) walk arena->slots[arena->currentSlot].chunks[] to find the
    //       chunk with matching VkBuffer, then use its `mapped`.
    //
    // Option (a) is much nicer. Assuming you've added `void* mapped` to
    // ArenaAllocGPU:
    memcpy((char*)alloc.mapped + alloc.offset, borderRects->data, (size_t)bytes);

    // ---- Bind quad + instance buffers ----
    VkBuffer bufs[2] = { quadBuffer, alloc.buffer };
    VkDeviceSize offsets[2] = { 0, alloc.offset };
    vkCmdBindVertexBuffers(cmd, 0, 2, bufs, offsets);

    // ---- Draw ----
    vkCmdDraw(cmd, 6, (uint32)Array_Length(borderRects), 0, 0);
}

void NU_DrawCanvasRenderTarget(
    Window* window,
    DisplayManager* displayManager,
    ImageRenderData* imageRenderData,
    VkDescriptorSet renderTargetDescriptorSet,
    bool MSAA_4X)
{
    VkCommandBuffer cmd = Window_CurrentCommandBuffer(window);
    NuPipeline pipeline = MSAA_4X ? displayManager->pipelines.imagePipelineMSAA4X : displayManager->pipelines.imagePipeline;

    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline.handle);

    // Dynamic viewport / scissor (full window)
    VkViewport vp = {
        0.0f, 0.0f,
        Swapchain_Width(&window->swapchain),
        Swapchain_Height(&window->swapchain),
        0.0f, 1.0f
    };
    VkRect2D sc = {
        {0, 0},
        {
            Swapchain_Width(&window->swapchain),
            Swapchain_Height(&window->swapchain)
        }
    };
    vkCmdSetViewport(cmd, 0, 1, &vp);
    vkCmdSetScissor(cmd, 0, 1, &sc);

    // Push constants: screen W/H + image offset
    float push[4] = {
        Swapchain_Width(&window->swapchain),
        Swapchain_Height(&window->swapchain),
        0.0f,
        0.0f
    };
    vkCmdPushConstants(cmd, pipeline.layout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(push), push);

    // Bind the canvas descriptor set (slot 0 = resolved view)
    VkDescriptorSet sets[1] = { renderTargetDescriptorSet };
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline.layout, 0, 1, sets, 0, NULL);

    // Upload instance data
    VkDeviceSize bytes = sizeof(ImageRenderData);
    ArenaAllocGPU alloc = ArenaAllocatorGPU_Alloc(&displayManager->gpuArenaAlloc, bytes, 16);
    if (alloc.buffer == VK_NULL_HANDLE) {
        ErrorSystem_AddError(&GUI.errorSystem, "<Vulkan Error> canvas image arena alloc failed");
        return;
    }
    memcpy((char*)alloc.mapped + alloc.offset, imageRenderData, sizeof(ImageRenderData));

    // Bind quad buffer + instance buffer
    VkBuffer bufs[2] = { quadBuffer, alloc.buffer };
    VkDeviceSize offsets[2] = { 0, alloc.offset };
    vkCmdBindVertexBuffers(cmd, 0, 2, bufs, offsets);

    vkCmdDraw(cmd, 6, 1, 0, 0);
}

void NU_DrawImages(
    Window* window,
    DisplayManager* displayManager,
    ImageResourceManager* imageResourceManager,
    ImageRenderGroup* imageRenderGroup,
    bool MSAA_4X)
{
    Array* imagesRenderData = &imageRenderGroup->imagesRenderData;
    if (Array_Length(imagesRenderData) == 0) return;

    // Bounds-check the group index against the descriptor set array
    if (imageRenderGroup->groupIndex < 0 ||
        (uint32)imageRenderGroup->groupIndex >= Array_Length(&imageResourceManager->groupDescriptorSets)) {
        ErrorSystem_AddError(&GUI.errorSystem, "<Vulkan Error> image group index out of range");
        return;
    }

    // Get command buffer
    VkCommandBuffer cmd = Window_CurrentCommandBuffer(window);

    // Image pipeline
    NuPipeline pipeline = MSAA_4X ? displayManager->pipelines.imagePipelineMSAA4X : displayManager->pipelines.imagePipeline;

    // Bind pipeline
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline.handle);

    // Dynamic viewport / scissor (full window)
    VkViewport vp = {
        0.0f, 0.0f,
        Swapchain_Width(&window->swapchain),
        Swapchain_Height(&window->swapchain),
        0.0f, 1.0f
    };
    VkRect2D sc = {
        {0, 0},
        {
            Swapchain_Width(&window->swapchain),
            Swapchain_Height(&window->swapchain)
        }
    };
    vkCmdSetViewport(cmd, 0, 1, &vp);
    vkCmdSetScissor(cmd, 0, 1, &sc);

    // Push constants: screen W/H + image offset
    float push[5] = {
        Swapchain_Width(&window->swapchain),
        Swapchain_Height(&window->swapchain),
        0.0f,
        0.0f,
        window->renderScale
    };
    vkCmdPushConstants(cmd, pipeline.layout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(push), push);

    // Bind this group's descriptor set (set 0: uTextures[8])
    VkDescriptorSet sets[1] = {
        ((VkDescriptorSet*)imageResourceManager->groupDescriptorSets.data)[imageRenderGroup->groupIndex]
    };
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline.layout, 0, 1, sets, 0, NULL);

    // Upload instance data
    VkDeviceSize bytes = imagesRenderData->size * imagesRenderData->elementSize;
    ArenaAllocGPU alloc = ArenaAllocatorGPU_Alloc(&displayManager->gpuArenaAlloc, bytes, 16);
    if (alloc.buffer == VK_NULL_HANDLE) {
        ErrorSystem_AddError(&GUI.errorSystem, "<Vulkan Error> image arena alloc failed");
        return;
    }

    // Copy instance data
    memcpy((char*)alloc.mapped + alloc.offset, imagesRenderData->data, (size_t)bytes);

    // Bind quad buffer + instance buffer
    VkBuffer bufs[2] = { quadBuffer, alloc.buffer };
    VkDeviceSize offsets[2] = { 0, alloc.offset };
    vkCmdBindVertexBuffers(cmd, 0, 2, bufs, offsets);

    // Draw
    vkCmdDraw(cmd, 6, (uint32)Array_Length(imagesRenderData), 0, 0);
}

void NU_DrawText(
    Window* window,
    DisplayManager* displayManager,
    Font* font,
    Array* textRenderData,
    float offsetX,
    float offsetY,
    bool MSAA_4X)
{
    if (Array_Length(textRenderData) == 0) return;

    // Get command buffer
    VkCommandBuffer cmd = Window_CurrentCommandBuffer(window);

    // Select pipeline
    NuPipeline pipeline = MSAA_4X ? displayManager->pipelines.monoTextPipelineMSAA4X : displayManager->pipelines.monoTextPipeline;
    if (font->subpixelRendering) pipeline = MSAA_4X ? displayManager->pipelines.subpixelTextPipelineMSAA4X : displayManager->pipelines.subpixelTextPipeline;

    // Bind pipeline
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline.handle);

    // Dynamic viewport / scissor (full window)
    VkViewport vp = {
        0.0f, 0.0f,
        Swapchain_Width(&window->swapchain),
        Swapchain_Height(&window->swapchain),
        0.0f, 1.0f
    };
    VkRect2D sc = {
        {0, 0},
        {
            Swapchain_Width(&window->swapchain),
            Swapchain_Height(&window->swapchain)
        }
    };
    vkCmdSetViewport(cmd, 0, 1, &vp);
    vkCmdSetScissor(cmd, 0, 1, &sc);

    // Push constants: screen W/H + text offset
    float push[5] = {
        Swapchain_Width(&window->swapchain),
        Swapchain_Height(&window->swapchain),
        offsetX,
        offsetY,
        window->renderScale
    };
    vkCmdPushConstants(cmd, pipeline.layout,VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(push), push);

    // Bind the font atlas descriptor set (set 0)
    VkDescriptorSet sets[1] = { font->atlas.fontImageGPU.descriptorSet };
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline.layout, 0, 1, sets, 0, NULL);

    // Upload instance data
    VkDeviceSize bytes = textRenderData->size * textRenderData->elementSize;
    ArenaAllocGPU alloc = ArenaAllocatorGPU_Alloc(&displayManager->gpuArenaAlloc, bytes, 16);
    if (alloc.buffer == VK_NULL_HANDLE) {
        ErrorSystem_AddError(&GUI.errorSystem, "<Vulkan Error> text arena alloc failed");
        return;
    }

    // Copy instance data
    memcpy((char*)alloc.mapped + alloc.offset, textRenderData->data, (size_t)bytes);

    // Bind quad buffer
    VkBuffer bufs[2] = { quadBuffer, alloc.buffer };
    VkDeviceSize offsets[2] = { 0, alloc.offset };
    vkCmdBindVertexBuffers(cmd, 0, 2, bufs, offsets);

    // Draw
    vkCmdDraw(cmd, 6, (uint32)Array_Length(textRenderData), 0, 0);
}

void NU_DrawClippedText(
    Window* window,
    DisplayManager* displayManager,
    Font* font,
    Array* textRenderData,
    float offsetX,
    float offsetY,
    bool MSAA_4X)
{
    if (Array_Length(textRenderData) == 0) return;

    // Get command buffer
    VkCommandBuffer cmd = Window_CurrentCommandBuffer(window);

    // Select pipeline
    NuPipeline pipeline = MSAA_4X ? displayManager->pipelines.clippedMonoTextPipelineMSAA4X : displayManager->pipelines.clippedMonoTextPipeline;
    if (font->subpixelRendering) pipeline = MSAA_4X ? displayManager->pipelines.clippedSubpixelTextPipelineMSAA4X : displayManager->pipelines.clippedSubpixelTextPipeline;

    // Bind pipeline
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline.handle);

    // Dynamic viewport / scissor (full window)
    VkViewport vp = {
        0.0f, 0.0f,
        Swapchain_Width(&window->swapchain),
        Swapchain_Height(&window->swapchain),
        0.0f, 1.0f
    };
    VkRect2D sc = {
        {0, 0},
        {
            Swapchain_Width(&window->swapchain),
            Swapchain_Height(&window->swapchain)
        }
    };
    vkCmdSetViewport(cmd, 0, 1, &vp);
    vkCmdSetScissor(cmd, 0, 1, &sc);

    // Push constants: screen W/H + text offset
    float push[5] = {
        Swapchain_Width(&window->swapchain),
        Swapchain_Height(&window->swapchain),
        offsetX,
        offsetY,
        window->renderScale
    };
    vkCmdPushConstants(cmd, pipeline.layout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(push), push);

    // Bind the font atlas descriptor set (set 0)
    VkDescriptorSet sets[1] = { font->atlas.fontImageGPU.descriptorSet };
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline.layout, 0, 1, sets, 0, NULL);

    // Upload instance data
    VkDeviceSize bytes = textRenderData->size * textRenderData->elementSize;
    ArenaAllocGPU alloc = ArenaAllocatorGPU_Alloc(&displayManager->gpuArenaAlloc, bytes, 16);
    if (alloc.buffer == VK_NULL_HANDLE) {
        ErrorSystem_AddError(&GUI.errorSystem, "<Vulkan Error> clipped text arena alloc failed");
        return;
    }

    // Copy instance data
    memcpy((char*)alloc.mapped + alloc.offset, textRenderData->data, (size_t)bytes);

    // Bind quad buffer
    VkBuffer bufs[2] = { quadBuffer, alloc.buffer };
    VkDeviceSize offsets[2] = { 0, alloc.offset };
    vkCmdBindVertexBuffers(cmd, 0, 2, bufs, offsets);

    // Draw
    vkCmdDraw(cmd, 6, (uint32)Array_Length(textRenderData), 0, 0);
}
