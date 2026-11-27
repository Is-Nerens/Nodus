#version 450

layout(location = 0) in vec2 aQuad;
layout(location = 1) in vec3 iPos;
layout(location = 2) in vec2 iSize;
layout(location = 3) in vec4 iUV;
layout(location = 4) in uint iColor;
layout(location = 5) in uint iTextureIndex;   // 0..7

layout(location = 0) out vec2 vUV;
layout(location = 1) out vec4 vColor;

layout(push_constant) uniform PushConstants {
    float uScreenWidth;
    float uScreenHeight;
    float uOffsetX;
    float uOffsetY;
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
    vec2 pos = floor((iPos.xy + vec2(pc.uOffsetX, pc.uOffsetY)) * pc.dpiScale);

    vec2 worldPos = pos.xy + aQuad * size;
    float ndc_x = (worldPos.x / pc.uScreenWidth) * 2.0 - 1.0;
    float ndc_y = (worldPos.y / pc.uScreenHeight) * 2.0 - 1.0;

    gl_Position = vec4(ndc_x, ndc_y, iPos.z, 1.0);

    vUV = vec2(
        mix(iUV.x, iUV.z, aQuad.x),
        mix(iUV.y, iUV.w, aQuad.y)
    );
    vColor        = unpackRGBA(iColor);
}
