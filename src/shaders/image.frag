#version 450
#extension GL_EXT_nonuniform_qualifier : require

layout(location = 0) in vec2 vQuad;
layout(location = 1) in vec2 vScreenPos;
layout(location = 2) flat in vec4 vClipRect;   // left, top, right, bottom
layout(location = 3) flat in uint vTextureIndex;
layout(location = 4) flat in uint vFilterMode;
layout(location = 5) flat in uint vRepeatMode;
layout(location = 6) flat in vec4 vUVRect;
layout(location = 7) flat in vec2 vSizePx;

layout(location = 0) out vec4 FragColor;

layout(set = 0, binding = 0) uniform sampler2D uTextures[];

float insideClipping(vec2 p, vec4 rect)
{
    if (p.x < rect.x || p.x > rect.z || p.y < rect.y || p.y > rect.w) return 0.0;
    return 1.0;
}

void main()
{
    if (insideClipping(vScreenPos, vClipRect) == 0.0) {
        discard;
    }

    uint idx = vTextureIndex;
    vec2 texSize = vec2(textureSize(uTextures[nonuniformEXT(idx)], 0));
    vec2 imgPx   = (vUVRect.zw - vUVRect.xy) * texSize;   // image size in texels = device pixels

    // Default: stretch across the quad
    vec2 t = vQuad;

    // Repeat: keep the image at its pixel size, anchored on the quad center, wrap with fract
    vec2 p = vQuad * vSizePx;                     // device-pixel position inside the quad
    vec2 c = (p - 0.5 * vSizePx) / imgPx + 0.5;   // centered tile coordinate
    if ((vRepeatMode & 1u) != 0u) t.x = fract(c.x);
    if ((vRepeatMode & 2u) != 0u) t.y = fract(c.y);

    vec2 uv = mix(vUVRect.xy, vUVRect.zw, t);

    // Nearest filtering using the linear sampler (single mip level)
    if (vFilterMode != 0u) {
        uv = (floor(uv * texSize) + 0.5) / texSize;
    }

    // Keep samples inside this image's region of the atlas
    vec2 halfTexel = 0.5 / texSize;
    uv = clamp(uv, vUVRect.xy + halfTexel, vUVRect.zw - halfTexel);

    FragColor = texture(uTextures[nonuniformEXT(idx)], uv);
}
