#pragma once
#include "vulkan/vulkan_core.h"
#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_MULTIPLE_MASTERS_H
#include "nu_default_font.h"
#include "nu_font_gpu_image.h"

FT_Library nu_global_freetype;

enum FontAtlasState {
    FONT_ATLAS_STATE_MUST_UPLOAD,
    FONT_ATLAS_STATE_UPDATED,
    FONT_ATLAS_STATE_MUST_PATCH,
    FONT_ATLAS_STATE_MUST_RESIZE,
};

typedef struct {
    FT_UInt index;
    float32 width;
    float32 height;
    float32 bearingX;
    float32 bearingY;
    float32 advance;
    float32 u, v;    // top-left UV (not normalised)
} Glyph;

typedef struct {
    unsigned char* buffer;
    int32 width;
    int32 height;
    float32 invWidth;
    float32 invHeight;
    int32 penX;           // For construction only
    int32 penY;           // For construction only
    int32 tallestInRow;   // For construction only;
    FontImageGPU fontImageGPU;
    enum FontAtlasState updateState;
    bool subpixelRendering;
} FontAtlas;

typedef struct
{
    FT_Face face;
    FontAtlas atlas;
    Array Ascii_Glyphs;
    Hashmap UTF8_Glyphs;
    String filepath;
    int32 height;
    int32 heightPixels;
    int32 fontWeight;
    float32 y_max;
    float32 y_min;
    float32 ascent;
    float32 descent;
    float32 line_height;
    float32 ellipsesWidth;
    float32 dpiScale;
    float32 inverseDpiScale;
    FT_Int32 loadFlags;
    FT_Int32 renderFlags;
    int32 nextDpiVariationFontIdx;
    bool subpixelRendering;
    bool queuedOrCreated;
} Font;

void FontAtlas_Create(FontAtlas* atlas, int32 width, int32 height, bool subpixelRendering)
{
    int32 channels = 1; if (subpixelRendering) channels = 4;
    atlas->buffer = calloc(width * height, channels);
    atlas->width = width;
    atlas->height = height;
    atlas->invWidth = 1.0f / (float32)(atlas->width);
    atlas->invHeight = 1.0f / (float32)(atlas->height);
    atlas->penX = 0;
    atlas->penY = 0;
    atlas->tallestInRow = 0;
    atlas->subpixelRendering = subpixelRendering;
    atlas->updateState = FONT_ATLAS_STATE_MUST_UPLOAD;
}

void FontAtlas_AddGlyph(FontAtlas* atlas, Font* font, Glyph* glyph, FT_Bitmap* bmp)
{
    float dpiScale = font->dpiScale;
    int32 glyphWPx = (int32)(glyph->width * dpiScale);
    int32 glyphHPx = (int32)(glyph->height * dpiScale);

    // Wrap onto new row if necessary
    int32 width_remaining = atlas->width - atlas->penX;
    if (width_remaining < glyphWPx) {
        atlas->penX = 0;
        atlas->penY += atlas->tallestInRow;
        atlas->tallestInRow = 0;
    }
    atlas->tallestInRow = MAX(atlas->tallestInRow, glyphHPx);

    // Set glyph UVs
    glyph->u = (float32)atlas->penX;
    glyph->v = (float32)atlas->penY;

    int32 channels = 1; if (atlas->subpixelRendering) channels = 4;

    // Resize atlas if needed
    if (atlas->penY + glyphHPx >= atlas->height) {
        size_t old_size = channels * atlas->width * atlas->height;
        atlas->height += max(atlas->height / 2, glyphHPx);
        size_t new_size = channels * atlas->width * atlas->height;
        unsigned char* new_buffer = realloc(atlas->buffer, new_size);
        memset(new_buffer + old_size, 0, new_size - old_size);
        atlas->invWidth = 1.0f / (float32)(atlas->width);
        atlas->invHeight = 1.0f / (float32)(atlas->height);
        atlas->buffer = new_buffer;
        if (atlas->updateState != FONT_ATLAS_STATE_MUST_UPLOAD) atlas->updateState = FONT_ATLAS_STATE_MUST_RESIZE;
    }
    else {
        if (atlas->updateState != FONT_ATLAS_STATE_MUST_UPLOAD) atlas->updateState = FONT_ATLAS_STATE_MUST_PATCH;
    }

    // Copy row by row
    for (int32 row = 0; row < glyphHPx; row++) {
        unsigned char* src = bmp->buffer + row * bmp->pitch;
        unsigned char* dst = atlas->buffer + ((atlas->penY + row) * atlas->width + atlas->penX) * channels;

        if (atlas->subpixelRendering) {
            // FreeType LCD bitmap is 3 bytes/px; atlas is 4 bytes/px (RGBA)
            for (int32 x = 0; x < glyphWPx; x++) {
                dst[x * 4 + 0] = src[x * 3 + 0];
                dst[x * 4 + 1] = src[x * 3 + 1];
                dst[x * 4 + 2] = src[x * 3 + 2];
                dst[x * 4 + 3] = 255;
            }
        }
        else {
            memcpy(dst, src, glyphWPx);
        }
    }

    atlas->penX += glyphWPx;
}

void Font_Init(Font* font, const char* filepath, int32 height, int32 fontWeight)
{
    font->filepath = StringCreate(filepath);
    font->height = height;
    font->fontWeight = fontWeight;
    font->nextDpiVariationFontIdx = -1;
}

int32 Font_UpdateGPU(
    Font* font,
    VkDevice device,
    VkPhysicalDevice physicalDevice,
    VkCommandPool commandPool,
    VkQueue graphicsQueue,
    VkDescriptorPool fontPool,
    VkDescriptorSetLayout fontSetLayout)
{
    if (!font) return 0;
    FontAtlas* atlas = &font->atlas;
    if (!atlas->buffer) return 0;

    // First upload
    if (atlas->updateState == FONT_ATLAS_STATE_MUST_UPLOAD) {
        FontImageGPU_Create(&atlas->fontImageGPU, device, physicalDevice, commandPool, graphicsQueue, fontPool, fontSetLayout, atlas->width, atlas->height, atlas->buffer, !atlas->subpixelRendering);
    }
    // Patch update
    else if (atlas->updateState == FONT_ATLAS_STATE_MUST_PATCH) {
        FontImageGPU_Patch(&atlas->fontImageGPU, device, physicalDevice, commandPool, graphicsQueue, 0, 0, atlas->width, atlas->height, atlas->buffer);
    }
    // Resize update
    else if (atlas->updateState == FONT_ATLAS_STATE_MUST_RESIZE) {
        FontImageGPU_Resize(&atlas->fontImageGPU, device, physicalDevice, commandPool, graphicsQueue, atlas->width, atlas->height, atlas->buffer);
    }

    // Set update state
    atlas->updateState = FONT_ATLAS_STATE_UPDATED;

    // Success
    return 1;
}

inline float32 Font_GetKerning(Font* font, FT_UInt leftIndex, FT_UInt rightIndex)
{
    FT_Vector kern; kern.x = 0.0f;
    FT_Get_Kerning(font->face, leftIndex, rightIndex, FT_KERNING_UNSCALED, &kern);
    return (kern.x >> 6) * font->inverseDpiScale;
}

void Font_CreateFromFace(Font* font, FT_Face face, float dpiScale, bool subpixelRendering)
{
    font->heightPixels = min(font->height * dpiScale, 256);
    font->dpiScale = dpiScale;
    font->inverseDpiScale = 1.0f / dpiScale;
    font->subpixelRendering = subpixelRendering;

    int32 channels = 1;
    font->loadFlags = FT_LOAD_DEFAULT | FT_LOAD_FORCE_AUTOHINT | FT_LOAD_TARGET_LIGHT;
    font->renderFlags = FT_RENDER_MODE_NORMAL;
    if (font->subpixelRendering) {
        channels = 4;
        font->loadFlags |= FT_LOAD_TARGET_LCD;
        font->renderFlags = FT_RENDER_MODE_LCD;
    }

    // Set font height
    FT_Set_Pixel_Sizes(face, 0, (FT_UInt)font->heightPixels);

    // Set font weight (if variable font)
    if (face->face_flags & FT_FACE_FLAG_MULTIPLE_MASTERS) {
        FT_MM_Var* mm = NULL;
        if (FT_Get_MM_Var(face, &mm) == 0) {
            // Allocate coords for ALL axes
            FT_Fixed* coords = (FT_Fixed*)malloc(mm->num_axis * sizeof(FT_Fixed));

            // Get current design coordinates first
            FT_Get_Var_Design_Coordinates(face, mm->num_axis, coords);

            for (int32 i = 0; i < mm->num_axis; i++) {
                if (mm->axis[i].tag == FT_MAKE_TAG('w','g','h','t')) {
                    FT_Var_Axis* axis = &mm->axis[i];
                    float32 t = (font->fontWeight - 100.0f) / 800.0f;
                    t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
                    coords[i] = axis->minimum + (FT_Fixed)((axis->maximum - axis->minimum) * t);
                    break;
                }
            }

            FT_Set_Var_Design_Coordinates(face, mm->num_axis, coords);
            free(coords);
            FT_Done_MM_Var(face->glyph->library, mm);
        }
    }

    FT_Size_Metrics* metrics = &face->size->metrics;
    font->height        = (metrics->height >> 6) * font->inverseDpiScale;
    font->y_max         = (float32)(face->bbox.yMax >> 6) * font->inverseDpiScale;
    font->y_min         = (float32)(face->bbox.yMin >> 6) * font->inverseDpiScale;
    font->ascent        = (float32)(face->size->metrics.ascender >> 6) * font->inverseDpiScale;
    font->descent       = (float32)(face->size->metrics.descender >> 6) * font->inverseDpiScale;
    font->line_height   = (float32)(face->size->metrics.height >> 6) * font->inverseDpiScale;

    // Init font storage and datastructures
    Array_Init(&font->Ascii_Glyphs, sizeof(Glyph), 128);
    Hashmap_Init(&font->UTF8_Glyphs, sizeof(uint32), sizeof(Glyph), 256);
    FontAtlas_Create(&font->atlas, 512, 512, subpixelRendering);

    // Render and save each ASCII glyph 32..126
    for (char glyph_char = 32; glyph_char < 127; glyph_char++)
    {
        FT_ULong character = glyph_char;
        FT_UInt glyph_index = FT_Get_Char_Index(face, character);
        if (FT_Load_Glyph(face, glyph_index, font->loadFlags)) continue;
        if (FT_Render_Glyph(face->glyph, font->renderFlags)) continue;
        FT_Bitmap* bmp = &face->glyph->bitmap;

        // Store glyph metrics (convert pixels to logical units)
        Glyph glyph;
        glyph.index    = glyph_index;
        glyph.width    = (float32)(bmp->width) * font->inverseDpiScale;
        glyph.height   = (float32)(bmp->rows) * font->inverseDpiScale;
        glyph.bearingX = (float32)(face->glyph->bitmap_left) * font->inverseDpiScale;
        glyph.bearingY = (float32)(face->glyph->bitmap_top) * font->inverseDpiScale;
        glyph.advance  = (float32)(face->glyph->advance.x >> 6) * font->inverseDpiScale;
        Array_Push(&font->Ascii_Glyphs, &glyph);
        Glyph* stored_glyph = Array_Get(&font->Ascii_Glyphs, glyph_char - 32);

        // Store bitmap in font atlas
        FontAtlas_AddGlyph(&font->atlas, font, stored_glyph, bmp);
    }

    // Cache tripple ellipse length
    Glyph* fullStopGlyph = Array_Get(&font->Ascii_Glyphs, '.' - 32);
    font->ellipsesWidth = 3.0f * fullStopGlyph->advance + 2.0f * Font_GetKerning(font, fullStopGlyph->index, fullStopGlyph->index);

    font->face = face;
}

Glyph* Font_AddUncachedGlyph(Font* font, uint32 codepoint)
{
    // Render glyph
    FT_UInt glyph_index = FT_Get_Char_Index(font->face, codepoint);
    if (FT_Load_Glyph(font->face, glyph_index, font->loadFlags)) return Array_Get(&font->Ascii_Glyphs, 63);
    if (FT_Render_Glyph(font->face->glyph, font->renderFlags)) return Array_Get(&font->Ascii_Glyphs, 63);
    FT_Bitmap* bmp = &font->face->glyph->bitmap;

    int32 channels = 1;
    if (font->subpixelRendering) channels = 4;

    // Store glyph metrics
    Glyph glyph;
    glyph.index    = glyph_index;
    glyph.width    = (float32)(bmp->width) * font->inverseDpiScale;
    glyph.height   = (float32)(bmp->rows) * font->inverseDpiScale;
    glyph.bearingX = (float32)(font->face->glyph->bitmap_left) * font->inverseDpiScale;
    glyph.bearingY = (float32)(font->face->glyph->bitmap_top) * font->inverseDpiScale;
    glyph.advance  = (float32)(font->face->glyph->advance.x >> 6) * font->inverseDpiScale;
    Hashmap_Set(&font->UTF8_Glyphs, &codepoint, &glyph);
    Glyph* stored_glyph = Hashmap_Get(&font->UTF8_Glyphs, &codepoint);

    // Store bitmap in font atlas
    FontAtlas_AddGlyph(&font->atlas, font, stored_glyph, bmp);
    return stored_glyph;
}

int32 Font_Create(Font* font, float dpiScale, bool subpixelRendering)
{
    FT_Face face;
    FT_Error error = FT_New_Face(nu_global_freetype, StringCstr(font->filepath), 0, &face);
    if (error) return 0;
    Font_CreateFromFace(font, face, dpiScale, subpixelRendering);
    return 1;
}

int32 Font_CreateDefault(Font* font, int32 height, int32 fontWeight, float dpiScale, bool subpixelRendering)
{
    FT_Face face;
    FT_Error error = FT_New_Memory_Face(nu_global_freetype, (unsigned char*)nu_default_ttf, nu_default_ttf_len, 0, &face);
    if (error) return 0;

    font->height = height;
    font->fontWeight = fontWeight;
    font->filepath = NULL;
    Font_CreateFromFace(font, face, dpiScale, subpixelRendering);
    return 1;
}

void Font_Free(Font* font, VkDevice device, VkDescriptorPool fontPool)
{
    FT_Done_Face(font->face);
    Array_Free(&font->Ascii_Glyphs);
    Hashmap_Free(&font->UTF8_Glyphs);
    free(font->atlas.buffer);
    if (font->filepath) StringFree(font->filepath);
    FontImageGPU_Destroy(&font->atlas.fontImageGPU, device, fontPool);
}

Glyph* Font_GetGlyph(Font* font, uint32 codepoint)
{
    // Ascii hot path
    if (codepoint < 128) {
        // Fallback to '?' for ascii control characters
        if ((unsigned)(codepoint - 32) < 95) return Array_Get(&font->Ascii_Glyphs, codepoint - 32);
        return Array_Get(&font->Ascii_Glyphs, '?' - 32);
    }

    // Slower non-ascii lookup
    Glyph* glyph = (Glyph*)Hashmap_Get(&font->UTF8_Glyphs, &codepoint);
    if (glyph) return glyph;

    // Really slow non-ascii non-cached glyph
    return Font_AddUncachedGlyph(font, codepoint);
}

inline float32 Font_LogicalLineHeight(Font* font)
{
    return font->line_height;
}
