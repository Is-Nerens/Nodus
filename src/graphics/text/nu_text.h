#pragma once
#include <stdint.h>
#include <string.h>
#include "nu_font.h"

typedef struct TextDimensions {
    float width;
    float height;
} TextDimensions;

uint32 NextUTF8Codepoint(const char* string, int* byteIndex)
{
    unsigned char* p = (unsigned char*)string + *byteIndex;
    uint32 cp;

    if (*p == 0) return 0; // end of string

    if ((*p & 0x80) == 0) {
        cp = *p++;
    }
    else if ((*p & 0xE0) == 0xC0 &&
            (p[1] & 0xC0) == 0x80) {
        cp = (*p & 0x1F) << 6 | (p[1] & 0x3F);
        p += 2;
    }
    else if ((*p & 0xF0) == 0xE0 &&
            (p[1] & 0xC0) == 0x80 &&
            (p[2] & 0xC0) == 0x80) {
        cp = (*p & 0x0F) << 12 | (p[1] & 0x3F) << 6 | (p[2] & 0x3F);
        p += 3;
    }
    else if ((*p & 0xF8) == 0xF0 &&
            (p[1] & 0xC0) == 0x80 &&
            (p[2] & 0xC0) == 0x80 &&
            (p[3] & 0xC0) == 0x80) {
        cp = (*p & 0x07) << 18 | (p[1] & 0x3F) << 12 | (p[2] & 0x3F) << 6 | (p[3] & 0x3F);
        p += 4;
    }
    else { // invalid byte
        cp = 0xFFFD;
        p += 1;
    }
    *byteIndex = (int)(p - (unsigned char*)string);
    return cp;
}

uint32 NextUTF8CodepointL(const char* string, int* byteIndex, size_t stringLen)
{
    unsigned char* p = (unsigned char*)string + *byteIndex;
    uint32 cp;

    if (*byteIndex == stringLen-1) return 0; // end of string

    if ((*p & 0x80) == 0) {
        cp = *p++;
    }
    else if ((*p & 0xE0) == 0xC0 &&
            (p[1] & 0xC0) == 0x80) {
        cp = (*p & 0x1F) << 6 | (p[1] & 0x3F);
        p += 2;
    }
    else if ((*p & 0xF0) == 0xE0 &&
            (p[1] & 0xC0) == 0x80 &&
            (p[2] & 0xC0) == 0x80) {
        cp = (*p & 0x0F) << 12 | (p[1] & 0x3F) << 6 | (p[2] & 0x3F);
        p += 3;
    }
    else if ((*p & 0xF8) == 0xF0 &&
            (p[1] & 0xC0) == 0x80 &&
            (p[2] & 0xC0) == 0x80 &&
            (p[3] & 0xC0) == 0x80) {
        cp = (*p & 0x07) << 18 | (p[1] & 0x3F) << 12 | (p[2] & 0x3F) << 6 | (p[3] & 0x3F);
        p += 4;
    }
    else { // invalid byte
        cp = 0xFFFD;
        p += 1;
    }
    *byteIndex = (int)(p - (unsigned char*)string);
    return cp;
}

float NU_Calculate_Text_Min_Wrap_Width(Font* font, const char* string)
{
    int byteIndex = 0;
    uint32 codepoint;
    uint32 lastCodepoint = 0;
    uint32 wordFirstCodepoint;
    uint32 wordLastCodepoint;

    int wordLen = 0;
    float result = 0.0f;
    float wordWidth = 0.0f;

    while ((codepoint = NextUTF8Codepoint(string, &byteIndex)) != 0)
    {
        if (codepoint == '\r') continue;

        int is_space = (codepoint == ' ' || codepoint == '\t');
        if (is_space)
        {
            if (wordLen > 0) {
                Glyph* last  = Font_GetGlyph(font, wordLastCodepoint);

                // Remove space before the first glyph and after the last glyph in the word
                wordWidth -= last->advance;

                // Check if the current word is the longest so far (branchless)
                result += (wordWidth > result) * (wordWidth - result);

                // Reset
                wordWidth = 0.0f;
                wordLen = 0;
            }

            continue;
        }

        Glyph* glyph = Font_GetGlyph(font, codepoint);

        if (wordLen == 0) wordFirstCodepoint = codepoint;

        // Add kerning
        else {
            Glyph* prev = Font_GetGlyph(font, lastCodepoint);
            wordWidth += Font_GetKerning(font, prev->index, glyph->index);
        }

        wordWidth += glyph->advance;
        wordLastCodepoint = codepoint;
        lastCodepoint = codepoint;
        wordLen++;
    }

    // Measure length of final word
    if (wordLen > 0)
    {
        Glyph* first = Font_GetGlyph(font, wordFirstCodepoint);
        Glyph* last  = Font_GetGlyph(font, wordLastCodepoint);

        // Remove space before the first glyph and after the last glyph in the word
        wordWidth -= last->advance;

        // Check if the current word is the longest so far (branchless)
        result += (wordWidth > result) * (wordWidth - result);
    }

    return result;
}

TextDimensions NU_CalculateWrappedTextDimensions(Font* font, const char* string, float wrapWidth)
{
    TextDimensions dims = {0};
    if (string[0] == '\0') return dims;
    if (wrapWidth <= 0.0f) wrapWidth = 1e20f;   // guard, as in the render fns

    float penX = 0.0f;
    int wraps = 0;
    int byteIndex = 0;
    uint32 codepoint;
    uint32 lastCodepoint = 0;
    float maxPenX = 0.0f;          // advance width of the widest line

    while ((codepoint = NextUTF8Codepoint(string, &byteIndex)) != 0)
    {
        if (codepoint == '\r') continue;

        int is_space = (codepoint == ' ' || codepoint == '\t');
        if (is_space)
        {
            Glyph* spaceGlyph = Font_GetGlyph(font, codepoint);
            float spaceAdvance = spaceGlyph->advance;
            if (lastCodepoint != 0) {
                Glyph* preSpaceGlyph = Font_GetGlyph(font, lastCodepoint);
                spaceAdvance += Font_GetKerning(font, preSpaceGlyph->index, spaceGlyph->index);
            }

            float nextWordWidth = 0.0f;
            int j = byteIndex;
            uint32 jCodepoint;
            uint32 jPrevCodepoint = 0;
            while ((jCodepoint = NextUTF8Codepoint(string, &j)) != 0 && jCodepoint != ' ' && jCodepoint != '\t')
            {
                Glyph* glyph = Font_GetGlyph(font, jCodepoint);
                nextWordWidth += glyph->advance;
                if (jPrevCodepoint != 0) {
                    Glyph* prevGlyph = Font_GetGlyph(font, jPrevCodepoint);
                    nextWordWidth += Font_GetKerning(font, prevGlyph->index, glyph->index);
                }
                jPrevCodepoint = jCodepoint;
            }

            if (penX + spaceAdvance + nextWordWidth > wrapWidth)
            {
                if (penX > maxPenX) maxPenX = penX;
                penX = 0.0f;
                lastCodepoint = 0;
                wraps++;
            }
            else
            {
                penX += spaceAdvance;
            }
        }
        else if (codepoint == '\n') {
            if (penX > maxPenX) maxPenX = penX;
            penX = 0.0f;
            lastCodepoint = 0;
            wraps++;
        }
        else
        {
            Glyph* glyph = Font_GetGlyph(font, codepoint);
            penX += glyph->advance;
            if (lastCodepoint != 0) {
                Glyph* prevGlyph = Font_GetGlyph(font, lastCodepoint);
                penX += Font_GetKerning(font, prevGlyph->index, glyph->index);
            }
        }

        lastCodepoint = codepoint;
    }

    if (penX > maxPenX) maxPenX = penX;

    dims.width = maxPenX;
    dims.height = (wraps + 1) * font->line_height;
    return dims;
}

float NU_Calculate_LText_Height_From_Wrap_Width(Font* font, const char* string, size_t stringLen, float width)
{
    if (string[0] == '\0') return 0.0f;


    float penX = 0.0f;
    int wraps = 0;
    int byteIndex = 0;
    uint32 codepoint;
    uint32 lastCodepoint = 0;

    while ((codepoint = NextUTF8CodepointL(string, &byteIndex, stringLen)) != 0)
    {
        if (codepoint == '\r') continue;

        int is_space = (codepoint == ' ' || codepoint == '\t');
        if (is_space)
        {
            // Calculate space advancement
            Glyph* spaceGlyph = Font_GetGlyph(font, codepoint);
            float spaceAdvance = spaceGlyph->advance;
            if (lastCodepoint != 0) {
                Glyph* preSpaceGlyph = Font_GetGlyph(font, lastCodepoint);
                spaceAdvance += Font_GetKerning(font, preSpaceGlyph->index, spaceGlyph->index);
            }

            // Calculate width of next word
            float nextWordWidth = 0.0f;
            int j = byteIndex;
            uint32 jCodepoint;
            uint32 jPrevCodepoint = 0;
            while ((jCodepoint = NextUTF8Codepoint(string, &j)) != 0 && jCodepoint != ' ' && jCodepoint != '\t')
            {
                Glyph* glyph = Font_GetGlyph(font, jCodepoint);
                nextWordWidth += glyph->advance;

                // Add kerning
                if (jPrevCodepoint != 0) {
                    Glyph* prevGlyph = Font_GetGlyph(font, jPrevCodepoint);
                    nextWordWidth += Font_GetKerning(font, prevGlyph->index, glyph->index);
                }

                jPrevCodepoint = jCodepoint;
            }

            // If next word overflows width -> wrap onto new line
            if (penX + spaceAdvance + nextWordWidth > width)
            {
                penX = 0.0f;
                lastCodepoint = 0;
                wraps++;
            }
            else
            {
                penX += spaceAdvance;
            }
        }
        else if (codepoint == '\n') {
            penX = 0.0f;
            lastCodepoint = 0;
            wraps++;
        }
        // Inside a word
        else
        {
            Glyph* glyph = Font_GetGlyph(font, codepoint);
            penX += glyph->advance;

            // Add kerning
            if (lastCodepoint != 0) {
                Glyph* prevGlyph = Font_GetGlyph(font, lastCodepoint);
                penX += Font_GetKerning(font, prevGlyph->index, glyph->index);
            }
        }

        lastCodepoint = codepoint;
    }

    return (wraps + 1) * font->line_height;
}

float NU_Calculate_Text_Unwrapped_Width(Font* font, const char* string)
{
    if (!string || string[0] == '\0') return 0.0f;

    int byteIndex = 0;
    uint32 codepoint;
    uint32 lastCodepoint = 0;

    float width = 0.0f;

    while ((codepoint = NextUTF8Codepoint(string, &byteIndex)) != 0)
    {
        if (codepoint == '\r' || codepoint == '\n') continue;

        Glyph* glyph = Font_GetGlyph(font, codepoint);

        if (lastCodepoint != 0) {
            Glyph* prev = Font_GetGlyph(font, lastCodepoint);
            width += Font_GetKerning(font, prev->index, glyph->index);
        }

        width += glyph->advance;
        lastCodepoint = codepoint;
    }

    return width;
}

float NU_Calculate_LText_Unwrapped_Width(Font* font, const char* string, size_t stringLen)
{
    if (!string || stringLen == 0) return 0.0f;

    int byteIndex = 0;
    uint32 codepoint;
    uint32 lastCodepoint = 0;

    float width = 0.0f;

    while ((codepoint = NextUTF8CodepointL(string, &byteIndex, stringLen)) != 0)
    {
        if (codepoint == '\r' || codepoint == '\n') continue;

        Glyph* glyph = Font_GetGlyph(font, codepoint);

        if (lastCodepoint != 0) {
            Glyph* prev = Font_GetGlyph(font, lastCodepoint);
            width += Font_GetKerning(font, prev->index, glyph->index);
        }

        width += glyph->advance;
        lastCodepoint = codepoint;
    }

    return width;
}

void NU_Generate_Text_Renderdata(
    Array* glyphRenderData,
    Font* font, ClipBounds* clip, const char* string,
    float x, float y, float z,
    NuColor color,
    float maxWidth)
{
    if (string[0] == '\0') return;
    if (maxWidth <= 0.0f) maxWidth = 1e20f;

    // Init penX, penY
    int tempI = 0;
    float penX = x;
    float penY = y + font->ascent;

    int byteIndex = 0;
    uint32 codepoint;
    uint32 lastCodepoint = 0;

    while ((codepoint = NextUTF8Codepoint(string, &byteIndex)) != 0)
    {
        if (codepoint == '\r') continue;

        int is_space = (codepoint == ' ' || codepoint == '\t');
        if (is_space)
        {
            // Calculate space advancement
            Glyph* spaceGlyph = Font_GetGlyph(font, codepoint);
            float spaceAdvance = spaceGlyph->advance;
            if (lastCodepoint != 0) {
                Glyph* preSpaceGlyph = Font_GetGlyph(font, lastCodepoint);
                spaceAdvance += Font_GetKerning(font, preSpaceGlyph->index, spaceGlyph->index);
            }

            // Calculate width of next word
            float nextWordWidth = 0.0f;
            int j = byteIndex;
            uint32 jCodepoint;
            uint32 jPrevCodepoint = 0;
            while ((jCodepoint = NextUTF8Codepoint(string, &j)) != 0 && jCodepoint != ' ' && jCodepoint != '\t')
            {
                Glyph* glyph = Font_GetGlyph(font, jCodepoint);
                nextWordWidth += glyph->advance;

                // Add kerning
                if (jPrevCodepoint != 0) {
                    Glyph* prevGlyph = Font_GetGlyph(font, jPrevCodepoint);
                    nextWordWidth += Font_GetKerning(font, prevGlyph->index, glyph->index);
                }

                jPrevCodepoint = jCodepoint;
            }

            // If next word overflows width -> wrap onto new line
            if (penX - x + spaceAdvance + nextWordWidth > maxWidth)
            {
                penX = x;
                penY += font->line_height;
                lastCodepoint = 0;
            }
            else
            {
                penX += spaceAdvance;
            }
        }
        else if (codepoint == '\n') {
            penX = x;
            penY += font->line_height;
            lastCodepoint = 0;
        }
        else
        {
            Glyph* glyph = Font_GetGlyph(font, codepoint);
            if (lastCodepoint != 0) {
                Glyph* prevGlyph = Font_GetGlyph(font, lastCodepoint);
                penX += Font_GetKerning(font, prevGlyph->index, glyph->index); // Kerning
            }

            // Add glyph render data
            if (clip) {
                ClippedGlyphRenderData* renderData = Array_PushEmpty(glyphRenderData);
                renderData->x = penX + glyph->bearingX;
                renderData->y = penY - glyph->bearingY;
                renderData->z = z;
                renderData->w = glyph->width;
                renderData->h = glyph->height;
                renderData->u0 = glyph->u * font->atlas.invWidth;
                renderData->v0 = glyph->v * font->atlas.invHeight;
                renderData->u1 = (glyph->u + glyph->width * font->dpiScale) * font->atlas.invWidth;
                renderData->v1 = (glyph->v + glyph->height * font->dpiScale) * font->atlas.invHeight;
                renderData->clipTop = (uint16)(clip->top);
                renderData->clipBottom = (uint16)(clip->bottom);
                renderData->clipLeft = (uint16)(clip->left);
                renderData->clipRight = (uint16)(clip->right);
                color.a = 255;
                renderData->colourRGBA = PackColorIntoUint32(color);
                renderData->textureIndex = 0;
            }
            else {
                GlyphRenderData* renderData = Array_PushEmpty(glyphRenderData);
                renderData->x = penX + glyph->bearingX;
                renderData->y = penY - glyph->bearingY;
                renderData->z = z;
                renderData->w = glyph->width;
                renderData->h = glyph->height;
                renderData->u0 = glyph->u * font->atlas.invWidth;
                renderData->v0 = glyph->v * font->atlas.invHeight;
                renderData->u1 = (glyph->u + glyph->width * font->dpiScale) * font->atlas.invWidth;
                renderData->v1 = (glyph->v + glyph->height * font->dpiScale) * font->atlas.invHeight;
                color.a = 255;
                renderData->colourRGBA = PackColorIntoUint32(color);
                renderData->textureIndex = 0;
            }

            penX += glyph->advance;
        }

        lastCodepoint = codepoint;
    }
}

void NU_Generate_Ellipses_Text_Renderdata(
    Array* glyphRenderData,
    Font* font, ClipBounds* clip, const char* string,
    float x, float y, float z,
    NuColor color,
    float maxWidth)
{
    if (string[0] == '\0') return;
    if (maxWidth <= 0.0f) maxWidth = 1e20f;

    Glyph* dotGlyph = Array_Get(&font->Ascii_Glyphs, '.' - 32);
    color.a = 255;

    bool needsEllipsis = false;

    // Measure the text width to see if ellipses truncation is needed
    float totalWidth = 0.0f;
    {
        int i = 0;
        uint32 codePoint;
        Glyph* glyphPrev = NULL;
        while ((codePoint = NextUTF8Codepoint(string, &i)) != 0 && codePoint != '\n') {
            if (codePoint == '\r') continue;
            Glyph* glyph = Font_GetGlyph(font, codePoint);
            if (glyphPrev) totalWidth += Font_GetKerning(font, glyphPrev->index, glyph->index);
            totalWidth += glyph->advance;
            if (totalWidth > maxWidth) {
                needsEllipsis = true;
                break;
            }
            glyphPrev = glyph;
        }
    }

    // Not even the dots fit -> draw nothing
    if (needsEllipsis && floorf(font->ellipsesWidth) > maxWidth) return;

    // Generate glyphs
    const uint32 firstIndex = (uint32)Array_Length(glyphRenderData);

    float penX = x;
    float penY = y + font->ascent;
    int byteIndex = 0;
    Glyph* prevGlyph = NULL;
    bool inDots = false;
    int dotsLeft = 0;

    while (true) {
        Glyph* glyph;
        float kern;
        bool isSpace = false;

        if (!inDots) {
            uint32 codepoint = NextUTF8Codepoint(string, &byteIndex);
            if (codepoint == 0 || codepoint == '\n') break;
            if (codepoint == '\r') continue;

            glyph = Font_GetGlyph(font, codepoint);
            kern = prevGlyph ? Font_GetKerning(font, prevGlyph->index, glyph->index) : 0.0f;
            isSpace = (codepoint == ' ' || codepoint == '\t');

            if (needsEllipsis) {
                float glyphEnd = penX - x + kern + glyph->advance;
                float kernToDot = Font_GetKerning(font, glyph->index, dotGlyph->index);

                if (glyphEnd + kernToDot + font->ellipsesWidth > maxWidth) {
                    // Switch to dots (kerning is from the last VISIBLE glyph)
                    inDots = true;
                    dotsLeft = 3;
                    glyph = dotGlyph;
                    kern = prevGlyph ? Font_GetKerning(font, prevGlyph->index, dotGlyph->index) : 0.0f;
                    isSpace = false;
                }
            }
        }
        else {
            glyph = dotGlyph;
            kern = Font_GetKerning(font, prevGlyph->index, dotGlyph->index);
        }

        penX += kern;

        // Add glyph render data if not a space
        if (clip && !isSpace) {
            ClippedGlyphRenderData* renderData = Array_PushEmpty(glyphRenderData);
            renderData->x = penX + glyph->bearingX;
            renderData->y = penY - glyph->bearingY;
            renderData->z = z;
            renderData->w = glyph->width;
            renderData->h = glyph->height;
            renderData->u0 = glyph->u * font->atlas.invWidth;
            renderData->v0 = glyph->v * font->atlas.invHeight;
            renderData->u1 = (glyph->u + glyph->width * font->dpiScale) * font->atlas.invWidth;
            renderData->v1 = (glyph->v + glyph->height * font->dpiScale) * font->atlas.invHeight;
            renderData->clipTop = (uint16)(clip->top);
            renderData->clipBottom = (uint16)(clip->bottom);
            renderData->clipLeft = (uint16)(clip->left);
            renderData->clipRight = (uint16)(clip->right);
            renderData->colourRGBA = PackColorIntoUint32(color);
            renderData->textureIndex = 0;
        }
        else if (!isSpace) {
            GlyphRenderData* renderData = Array_PushEmpty(glyphRenderData);
            renderData->x = penX + glyph->bearingX;
            renderData->y = penY - glyph->bearingY;
            renderData->z = z;
            renderData->w = glyph->width;
            renderData->h = glyph->height;
            renderData->u0 = glyph->u * font->atlas.invWidth;
            renderData->v0 = glyph->v * font->atlas.invHeight;
            renderData->u1 = (glyph->u + glyph->width * font->dpiScale) * font->atlas.invWidth;
            renderData->v1 = (glyph->v + glyph->height * font->dpiScale) * font->atlas.invHeight;
            renderData->colourRGBA = PackColorIntoUint32(color);
            renderData->textureIndex = 0;
        }

        penX += glyph->advance;
        prevGlyph = glyph;
        if (inDots && --dotsLeft == 0) break;
    }

    // Shift the glyphs slightly to account for truncation sliver
    float slack = maxWidth - (penX - x);
    if (needsEllipsis && slack > 0.0f) {
        float shift = floorf(slack * 0.5f * font->dpiScale) / font->dpiScale;
        uint32 end = (uint32)Array_Length(glyphRenderData);
        if (clip) {
            for (uint32 i=firstIndex; i<end; i++) {
                ((ClippedGlyphRenderData*)Array_Get(glyphRenderData, i))->x += shift;
            }
        }
        else {
            for (uint32 i=firstIndex; i<end; i++) {
                ((GlyphRenderData*)Array_Get(glyphRenderData, i))->x += shift;
            }
        }
    }
}

void NU_Generate_LText_Renderdata(
    Array* glyphRenderData,
    Font* font,
    const char* string,
    size_t stringLen,
    float x, float y, float z,
    NuColor color, float maxWidth)
{
    if (stringLen == 0) return;
    if (maxWidth <= 0.0f) maxWidth = 1e20f;

    // Init penX, penY
    int tempI = 0;
    float penX = x;
    float penY = y + font->ascent;

    int byteIndex = 0;
    uint32 codepoint;
    uint32 lastCodepoint = 0;

    while ((codepoint = NextUTF8CodepointL(string, &byteIndex, stringLen)) != 0)
    {
        if (codepoint == '\r') continue;

        int is_space = (codepoint == ' ' || codepoint == '\t');
        if (is_space)
        {
            // Calculate space advancement
            Glyph* spaceGlyph = Font_GetGlyph(font, codepoint);
            float spaceAdvance = spaceGlyph->advance;
            if (lastCodepoint != 0) {
                Glyph* preSpaceGlyph = Font_GetGlyph(font, lastCodepoint);
                spaceAdvance += Font_GetKerning(font, preSpaceGlyph->index, spaceGlyph->index);
            }

            // Calculate width of next word
            float nextWordWidth = 0.0f;
            int j = byteIndex;
            uint32 jCodepoint;
            uint32 jPrevCodepoint = 0;
            while ((jCodepoint = NextUTF8Codepoint(string, &j)) != 0 && jCodepoint != ' ' && jCodepoint != '\t')
            {
                Glyph* glyph = Font_GetGlyph(font, jCodepoint);
                nextWordWidth += glyph->advance;

                // Add kerning
                if (jPrevCodepoint != 0) {
                    Glyph* prevGlyph = Font_GetGlyph(font, jPrevCodepoint);
                    nextWordWidth += Font_GetKerning(font, prevGlyph->index, glyph->index);
                }

                jPrevCodepoint = jCodepoint;
            }

            // If next word overflows width -> wrap onto new line
            if (penX - x + spaceAdvance + nextWordWidth > maxWidth)
            {
                penX = x;
                penY += font->line_height;
                lastCodepoint = 0;
            }
            else
            {
                penX += spaceAdvance;
            }
        }
        else if (codepoint == '\n') {
            penX = x;
            penY += font->line_height;
            lastCodepoint = 0;
        }
        else
        {
            Glyph* glyph = Font_GetGlyph(font, codepoint);
            if (lastCodepoint != 0) {
                Glyph* prevGlyph = Font_GetGlyph(font, lastCodepoint);
                penX += Font_GetKerning(font, prevGlyph->index, glyph->index); // Kerning
            }

            // Add glyph render data
            GlyphRenderData* renderData = Array_PushEmpty(glyphRenderData);
            renderData->x = penX + glyph->bearingX;
            renderData->y = penY - glyph->bearingY;
            renderData->z = z;
            renderData->w = glyph->width;
            renderData->h = glyph->height;
            renderData->u0 = glyph->u * font->atlas.invWidth;
            renderData->v0 = glyph->v * font->atlas.invHeight;
            renderData->u1 = (glyph->u + glyph->width * font->dpiScale) * font->atlas.invWidth;
            renderData->v1 = (glyph->v + glyph->height * font->dpiScale) * font->atlas.invHeight;
            renderData->colourRGBA = PackColorIntoUint32(color);

            penX += glyph->advance;
        }

        lastCodepoint = codepoint;
    }
}

uint32 NU_Calculate_Unwrapped_Text_Cursorbytes(Font* font, const char* string, float cursorX)
{
    if (!string || !*string) return 0;

    uint32 cursorBytes = 0;
    float width = 0.0f;
    int byteIndex = 0;
    uint32 prevCp = 0;

    while (1)
    {
        int currentByteIndex = byteIndex;
        uint32 cp = NextUTF8Codepoint(string, &byteIndex);
        if (cp == 0) break; // end of string
        if (cp == '\r') continue;

        Glyph* g = Font_GetGlyph(font, cp);

        // Add kerning from previous glyph
        if (prevCp) {
            Glyph* prevG = Font_GetGlyph(font, prevCp);
            width += Font_GetKerning(font, prevG->index, g->index);
        }

        float glyphStart = width;
        float glyphEnd = width + g->advance;
        float glyphMid = glyphStart + g->advance * 0.5f;

        // Snap cursor to nearest glyph boundary
        if (cursorX < glyphMid)
        {
            // Cursor is closer to this glyph's left edge
            cursorBytes = currentByteIndex;
            break;
        }
        else
        {
            // Cursor is closer to this glyph's right edge
            cursorBytes = byteIndex;
        }

        width = glyphEnd;
        prevCp = cp;
    }

    return cursorBytes;
}
