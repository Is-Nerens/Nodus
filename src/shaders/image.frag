#version 450

layout(location = 0) in vec2 vUV;
layout(location = 1) in vec2 vScreenPos;
layout(location = 2) flat in vec4 vClipRect;   // left, top, right, bottom
layout(location = 3) flat in vec4 vClipRadiusRect;  // left, top, right, bottom
layout(location = 4) flat in vec4 vClipRadiusRectBorder;
layout(location = 5) flat in vec4 vClipRadii;  // TL, TR, BL, BR
layout(location = 6) flat in uint vTextureIndex;
layout(location = 7) flat in uint vFilterMode;  // reserved — see note
layout(location = 8) flat in uint vRepeatMode;  // reserved — see note

layout(location = 0) out vec4 FragColor;

layout(set = 0, binding = 0) uniform sampler2D uTextures[8];

float insideClipping(vec2 p, vec4 rect, vec4 radiusRect, vec4 radiusRectBorder, vec4 r)
{
    // rect:              straight clip boundary: left, top, right, bottom
    // radiusRect:        rect the outer radii are defined on (parent border box): left, top, right, bottom
    // radiusRectBorder:  parent border thicknesses: left, top, right, bottom
    // r:                 outer border-box radii: TL, TR, BL, BR

    // Straight clip boundary first.
    if (p.x < rect.x || p.x > rect.z || p.y < rect.y || p.y > rect.w) return 0.0;

    // Inner radii at the inner border edge = outer radii reduced by the border thickness per axis.
    vec2 rTL = max(vec2(r.x) - vec2(radiusRectBorder.x, radiusRectBorder.y), vec2(0.0));
    vec2 rTR = max(vec2(r.y) - vec2(radiusRectBorder.z, radiusRectBorder.y), vec2(0.0));
    vec2 rBL = max(vec2(r.z) - vec2(radiusRectBorder.x, radiusRectBorder.w), vec2(0.0));
    vec2 rBR = max(vec2(r.w) - vec2(radiusRectBorder.z, radiusRectBorder.w), vec2(0.0));

    // Inner border edge rect = radiusRect inset by the border on each side.
    float innerBorderL = radiusRect.x + radiusRectBorder.x;
    float innerBorderT = radiusRect.y + radiusRectBorder.y;
    float innerBorderR = radiusRect.z - radiusRectBorder.z;
    float innerBorderB = radiusRect.w - radiusRectBorder.w;

    vec2 dxdy;
    vec2 rad;

    // Corner regions anchored at the inner border edge corners, using the inner radii.
    if (p.x < innerBorderL + rTL.x && p.y < innerBorderT + rTL.y) {        // top-left
        dxdy = p - vec2(innerBorderL + rTL.x, innerBorderT + rTL.y);
        rad  = rTL;
    } else if (p.x > innerBorderR - rTR.x && p.y < innerBorderT + rTR.y) { // top-right
        dxdy = p - vec2(innerBorderR - rTR.x, innerBorderT + rTR.y);
        rad  = rTR;
    } else if (p.x < innerBorderL + rBL.x && p.y > innerBorderB - rBL.y) { // bottom-left
        dxdy = p - vec2(innerBorderL + rBL.x, innerBorderB - rBL.y);
        rad  = rBL;
    } else if (p.x > innerBorderR - rBR.x && p.y > innerBorderB - rBR.y) { // bottom-right
        dxdy = p - vec2(innerBorderR - rBR.x, innerBorderB - rBR.y);
        rad  = rBR;
    } else {
        return 1.0;
    }

    if (rad.x <= 0.0 || rad.y <= 0.0) return 1.0;

    vec2 q = dxdy / rad;
    return (dot(q, q) <= 1.0) ? 1.0 : 0.0;
}

void main()
{
    if (insideClipping(vScreenPos, vClipRect, vClipRadiusRect, vClipRadiusRectBorder, vClipRadii) == 0.0) {
        discard;
    }

    vec4 tex = texture(uTextures[vTextureIndex], vUV);
    FragColor = tex;
}
