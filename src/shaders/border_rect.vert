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
layout(location = 9) in uint iClipRadiusRectLeftRight;   // low 16 = left, high 16 = right
layout(location = 10) in uint iClipRadiusRectTopBottom;
layout(location = 11) in vec4 iClipRadiusRectBorder;
layout(location = 12) in uint iClipRadii;       // bits 0-7=TL, 8-15=TR, 16-23=BL, 24-31=BR

layout(location = 0) out vec2 vLocalPos;
layout(location = 1) out vec2 vScreenPos;
layout(location = 2) out vec2 vSize;
layout(location = 3) out vec4 vRadius;
layout(location = 4) out vec4 vBorder;
layout(location = 5) flat out vec4 vClipRect;   // x=left, y=top, z=right, w=bottom
layout(location = 6) flat out vec4 vClipRadiusRect;  // x=left, y=top, z=right, w=bottom
layout(location = 7) flat out vec4 vClipRadiusRectBorder;
layout(location = 8) flat out vec4 vClipRadii;  // x=TL, y=TR, z=BL, w=BR
layout(location = 9) out vec4 vBgColor;
layout(location = 10) out vec4 vBorderColor;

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
    vRadius      = iRadius * pc.dpiScale;
    vBorder      = floor(iBorder * pc.dpiScale);
    vBgColor     = unpackRGBA(iBgColor);
    vBorderColor = unpackRGBA(iBorderColor);

    // Unpack clip data (little-endian)
    float cTop    = float( iClipTopBottom        & 0xFFFFu);
    float cBottom = float((iClipTopBottom >> 16) & 0xFFFFu);
    float cLeft   = float( iClipLeftRight        & 0xFFFFu);
    float cRight  = float((iClipLeftRight >> 16) & 0xFFFFu);
    vClipRect = vec4(cLeft, cTop, cRight, cBottom) * pc.dpiScale;
    float cRadiusRectTop    = float( iClipRadiusRectTopBottom        & 0xFFFFu);
    float cRadiusRectBottom = float((iClipRadiusRectTopBottom >> 16) & 0xFFFFu);
    float cRadiusRectLeft   = float( iClipRadiusRectLeftRight        & 0xFFFFu);
    float cRadiusRectRight  = float((iClipRadiusRectLeftRight >> 16) & 0xFFFFu);
    vClipRadiusRect = vec4(cRadiusRectLeft, cRadiusRectTop, cRadiusRectRight, cRadiusRectBottom) * pc.dpiScale;
    vClipRadiusRectBorder = floor(iClipRadiusRectBorder * pc.dpiScale);
    vClipRadii = vec4(
        float( iClipRadii        & 0xFFu),
        float((iClipRadii >>  8) & 0xFFu),
        float((iClipRadii >> 16) & 0xFFu),
        float((iClipRadii >> 24) & 0xFFu)
    ) * pc.dpiScale;
}
