#version 450

layout(location = 0) in vec2 aQuad;
layout(location = 1) in vec3 iPos;             // x, y, z
layout(location = 2) in vec2 iSize;            // w, h
layout(location = 3) in vec4 iRadius;          // tl, tr, bl, br
layout(location = 4) in vec4 iShadow;          // offsetX, offsetY, blur, spread
layout(location = 5) in uint iColor;
layout(location = 6) in uint iClipTopBottom;   // low 16 = top,  high 16 = bottom
layout(location = 7) in uint iClipLeftRight;   // low 16 = left, high 16 = right

layout(location = 0) out vec2 vLocalPos;               // relative to shadow center
layout(location = 1) out vec2 vScreenPos;
layout(location = 2) flat out vec2 vHalfSize;          // shadow shape half size (after spread)
layout(location = 3) flat out vec4 vRadius;            // after spread adjustment
layout(location = 4) flat out float vSigma;            // blur / 2, in device px
layout(location = 5) flat out vec4 vClipRect;          // left, top, right, bottom
layout(location = 6) flat out vec4 vColor;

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

// CSS: radius grows/shrinks with spread, but square corners stay square
float spreadRadius(float r, float spread)
{
    return r > 0.0 ? max(r + spread, 0.0) : 0.0;
}

void main()
{
    vec2 size = floor(iSize * pc.dpiScale);
    vec2 pos  = floor(iPos.xy * pc.dpiScale);

    vec2  offset = iShadow.xy * pc.dpiScale;
    float blur   = iShadow.z * pc.dpiScale;
    float spread = iShadow.w * pc.dpiScale;
    float sigma  = blur * 0.5;

    // Shadow shape: node rect grown by spread, shifted by offset
    vec2 halfShadow = max(size * 0.5 + spread, vec2(0.0));
    vec2 center     = pos + size * 0.5 + offset;

    // Quad covers the shape plus the soft edge (3 sigma) and 1px safety
    vec2 halfQuad = halfShadow + 3.0 * sigma + 1.0;
    vec2 local    = (aQuad * 2.0 - 1.0) * halfQuad;

    vScreenPos = center + local;
    float ndc_x = (vScreenPos.x / pc.uScreenWidth)  * 2.0 - 1.0;
    float ndc_y = (vScreenPos.y / pc.uScreenHeight) * 2.0 - 1.0;
    gl_Position = vec4(ndc_x, ndc_y, iPos.z, 1.0);

    vLocalPos = local;
    vHalfSize = halfShadow;
    vSigma = sigma;

    vec4 r = iRadius * pc.dpiScale;
    vRadius = vec4(spreadRadius(r.x, spread), spreadRadius(r.y, spread),
                   spreadRadius(r.z, spread), spreadRadius(r.w, spread));

    vColor = unpackRGBA(iColor);

    float cTop = float( iClipTopBottom        & 0xFFFFu);
    float cBottom = float((iClipTopBottom >> 16) & 0xFFFFu);
    float cLeft = float( iClipLeftRight        & 0xFFFFu);
    float cRight  = float((iClipLeftRight >> 16) & 0xFFFFu);
    vClipRect = vec4(cLeft, cTop, cRight, cBottom) * pc.dpiScale;
}
