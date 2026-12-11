#version 450

// Vertex input attributes (matching the same layout locations as the GL version)
layout(location = 0) in vec2 aQuad;
layout(location = 1) in vec3 iPos;
layout(location = 2) in vec2 iSize;
layout(location = 3) in uint iBgColor;
layout(location = 4) in uint iBorderColor;
layout(location = 5) in vec4 iRadius;
layout(location = 6) in vec4 iBorder;
layout(location = 7) in uint iClipTopBottom;   // low 16 = top,  high 16 = bottom
layout(location = 8) in uint iClipLeftRight;   // low 16 = left, high 16 = right

layout(location = 0) out vec2 vLocalPos;
layout(location = 1) out vec2 vScreenPos;
layout(location = 2) flat out vec2 vSize;
layout(location = 3) flat out vec4 vBgColor;
layout(location = 4) flat out vec4 vBorderColor;
layout(location = 5) flat out vec4 vInnerRadii;
layout(location = 6) flat out vec4 vOuterRadii;
layout(location = 7) flat out vec2 vInnerOffset;
layout(location = 8) flat out vec2 vInnerHalf;

layout(push_constant) uniform PushConstants {
    float uScreenWidth;
    float uScreenHeight;
    float dpiScale;
} pc;

vec4 unpackRGBA(uint c)
{
    return vec4(
        float((c >> 24) & 255u) / 255.0,
        float((c >> 16) & 255u) / 255.0,
        float((c >> 8)  & 255u) / 255.0,
        float((c >> 0)  & 255u) / 255.0
    );
}

vec4 FitOuterRadii(vec4 r, vec2 size)
{
    float f = 1.0;
    float top    = r.x + r.y;
    float bottom = r.z + r.w;
    float left   = r.x + r.z;
    float right  = r.y + r.w;
    if (top    > size.x) f = min(f, size.x / top);
    if (bottom > size.x) f = min(f, size.x / bottom);
    if (left   > size.y) f = min(f, size.y / left);
    if (right  > size.y) f = min(f, size.y / right);
    return r * f;
}

void main()
{
    vec2 size = floor(iSize * pc.dpiScale);
    vec2 pos = floor(iPos.xy * pc.dpiScale);

    vScreenPos = pos.xy + aQuad * size;
    float ndc_x = (vScreenPos.x / pc.uScreenWidth) * 2.0 - 1.0;
    float ndc_y = (vScreenPos.y / pc.uScreenHeight) * 2.0 - 1.0;

    gl_Position = vec4(ndc_x, ndc_y, iPos.z, 1.0);

    vLocalPos    = aQuad * size;
    vSize        = size;
    vec4 vRadius      = iRadius * pc.dpiScale;
    vec4 vBorder      = floor(iBorder * pc.dpiScale);
    vBgColor     = unpackRGBA(iBgColor);
    vBorderColor = unpackRGBA(iBorderColor);

    // Unpack clip data (little-endian)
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

    // Local position relative to the ORIGINAL (unclipped) rect
    vLocalPos = screen - pos;

    // Compute border radii
    vOuterRadii = FitOuterRadii(vRadius, vSize);
    vInnerRadii = vec4(
        max(vOuterRadii.x - max(vBorder.x, vBorder.z), 0.0),  // top-left
        max(vOuterRadii.y - max(vBorder.x, vBorder.w), 0.0),  // top-right
        max(vOuterRadii.z - max(vBorder.y, vBorder.z), 0.0),  // bottom-left
        max(vOuterRadii.w - max(vBorder.y, vBorder.w), 0.0)   // bottom-right
    );

    vInnerOffset = vec2(vBorder.z - vBorder.w, vBorder.x - vBorder.y) * 0.5;
    vInnerHalf = max((vSize * 0.5) - vec2(vBorder.z + vBorder.w, vBorder.x + vBorder.y) * 0.5, vec2(0.0));
}
