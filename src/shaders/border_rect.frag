#version 450

layout(location = 0) in vec2 vLocalPos;
layout(location = 1) in vec2 vScreenPos;
layout(location = 2) in vec2 vSize;
layout(location = 3) in vec4 vRadius;
layout(location = 4) in vec4 vBorder;
layout(location = 5) flat in vec4 vClipRect;   // left, top, right, bottom
layout(location = 6) flat in vec4 vClipRadiusRect;  // left, top, right, bottom
layout(location = 7) flat in vec4 vClipRadiusRectBorder;
layout(location = 8) flat in vec4 vClipRadii;  // TL, TR, BL, BR
layout(location = 9) in vec4 vBgColor;
layout(location = 10) in vec4 vBorderColor;

layout(location = 0) out vec4 FragColor;

float sdRoundRect(vec2 p, vec2 b, float r)
{
    vec2 q = abs(p) - b + r;
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}

float insideClipping(vec2 p, vec4 rect, vec4 radiusRect, vec4 radiusRectBorder, vec4 r)
{
    // rect:              straight clip boundary: left, top, right, bottom
    // radiusRect:        rect the outer radii are defined on (parent border box): left, top, right, bottom
    // radiusRectBorder:  parent border thicknesses: left, top, right, bottom
    // r:                 outer border-box radii: TL, TR, BL, BR

    // Straight clip boundary first.
    if (p.x < rect.x || p.x > rect.z || p.y < rect.y || p.y > rect.w) return 0.0;

    // Inner radii at the inner border edge = outer radii reduced by the border thickness per axis.
    // Matches the border shader's inner radius reduction (per-axis, not max of adjacent).
    vec2 rTL = max(vec2(r.x) - vec2(radiusRectBorder.x, radiusRectBorder.y), vec2(0.0));
    vec2 rTR = max(vec2(r.y) - vec2(radiusRectBorder.z, radiusRectBorder.y), vec2(0.0));
    vec2 rBL = max(vec2(r.z) - vec2(radiusRectBorder.x, radiusRectBorder.w), vec2(0.0));
    vec2 rBR = max(vec2(r.w) - vec2(radiusRectBorder.z, radiusRectBorder.w), vec2(0.0));

    // Inner border edge rect = radiusRect inset by the border on each side.
    // Arc centers live on this rect, not on the clip rect, because the inner radius
    // is defined at the inner border edge; padding only translates the result inward
    // without changing the radius.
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

    // SDF (local space, centered at 0)
    vec2 p = vLocalPos - vSize * 0.5;
    vec2 halfSize = vSize * 0.5;

    // Corder outer radii
    float outerR = p.x > 0.0 ? (p.y > 0.0 ? vRadius.w : vRadius.y)
                             : (p.y > 0.0 ? vRadius.z : vRadius.x);

    // Corder inner radii (reduced by adjacent border thickness)
    float innerR = p.x > 0.0 ? (p.y > 0.0 ? max(vRadius.w - max(vBorder.y, vBorder.w), 0.0)
                                           : max(vRadius.y - max(vBorder.x, vBorder.w), 0.0))
                             : (p.y > 0.0 ? max(vRadius.z - max(vBorder.y, vBorder.z), 0.0)
                                          : max(vRadius.x - max(vBorder.x, vBorder.z), 0.0));

    // Outer shape
    float outer = sdRoundRect(p, halfSize, outerR);

    // Inner shape (border inset)
    vec2 innerOffset = vec2(vBorder.z - vBorder.w, vBorder.x - vBorder.y) * 0.5;
    vec2 innerHalf = halfSize - vec2(vBorder.z + vBorder.w, vBorder.x + vBorder.y) * 0.5;
    innerHalf = max(innerHalf, vec2(0.0));
    float inner = sdRoundRect(p - innerOffset, innerHalf, innerR);

    // Masks
    float outerMask = smoothstep(0.5, -0.5, outer);
    float innerMask = (innerHalf.x > 0.0 && innerHalf.y > 0.0) ? smoothstep(0.5, -0.5, inner) : 1.0;
    float fillMask   = innerMask * vBgColor.a;
    float borderMask = clamp(outerMask - innerMask, 0.0, 1.0);

    // Final colour
    vec3 color = (borderMask > fillMask) ? vBorderColor.rgb : vBgColor.rgb;
    float alpha = clamp(fillMask + borderMask, 0.0, 1.0);
    if (alpha <= 0.0) discard;
    FragColor = vec4(color, alpha);
}
