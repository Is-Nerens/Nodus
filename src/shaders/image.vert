#version 450

layout(location = 0) in vec2 aQuad;
layout(location = 1) in vec3 iPos;
layout(location = 2) in vec2 iSize;
layout(location = 3) in vec4 iUV;
layout(location = 4) in uint iClipTopBottom;   // low 16 = top,  high 16 = bottom
layout(location = 5) in uint iClipLeftRight;   // low 16 = left, high 16 = right
layout(location = 6) in uint iModes;           // bits 0-7=textureIndex, 8-15=filter, 16-23=repeat

layout(location = 0) out vec2 vQuad;            // 0..1 across the quad
layout(location = 1) out vec2 vScreenPos;
layout(location = 2) flat out uint vTextureIndex;
layout(location = 3) flat out uint vFilterMode;
layout(location = 4) flat out uint vRepeatMode;
layout(location = 5) flat out vec4 vUVRect;     // u0,v0,u1,v1
layout(location = 6) flat out vec2 vSizePx;     // quad size in device pixels

layout(push_constant) uniform PushConstants {
    float uScreenWidth;
    float uScreenHeight;
    float uOffsetX;
    float uOffsetY;
    float dpiScale;
} pc;

void main()
{
    vec2 size = floor(iSize * pc.dpiScale);
    vec2 pos  = floor((iPos.xy + vec2(pc.uOffsetX, pc.uOffsetY)) * pc.dpiScale);

    vec2 worldPos = pos + aQuad * size;
    float ndc_x = (worldPos.x / pc.uScreenWidth) * 2.0 - 1.0;
    float ndc_y = (worldPos.y / pc.uScreenHeight) * 2.0 - 1.0;
    gl_Position = vec4(ndc_x, ndc_y, iPos.z, 1.0);

    vScreenPos = worldPos;
    vQuad      = aQuad;
    vUVRect    = iUV;
    vSizePx    = size;   // device pixels, no dpi division

    float cTop    = float( iClipTopBottom        & 0xFFFFu);
    float cBottom = float((iClipTopBottom >> 16) & 0xFFFFu);
    float cLeft   = float( iClipLeftRight        & 0xFFFFu);
    float cRight  = float((iClipLeftRight >> 16) & 0xFFFFu);
    vec4 clip = vec4(cLeft, cTop, cRight, cBottom) * pc.dpiScale;

    // Truncate the quad according to the clipping rect -> avoid
    // running the fragment shader on clipped regions!
    vec2 screen = pos + aQuad * size;
    screen = clamp(screen, clip.xy, max(clip.xy, clip.zw));
    gl_Position = vec4(
        (screen.x / pc.uScreenWidth)  * 2.0 - 1.0,
        (screen.y / pc.uScreenHeight) * 2.0 - 1.0,
        iPos.z,
        1.0
    );

    vTextureIndex =  iModes        & 0xFFu;
    vFilterMode   = (iModes >>  8) & 0xFFu;
    vRepeatMode   = (iModes >> 16) & 0xFFu;
}
