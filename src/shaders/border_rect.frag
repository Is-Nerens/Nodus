#version 450

layout(location = 0) in vec2 vLocalPos;
layout(location = 1) in vec2 vScreenPos;
layout(location = 2) flat in vec2 vSize;
layout(location = 3) flat in vec4 vBgColor;
layout(location = 4) flat in vec4 vBorderColor;
layout(location = 5) flat in vec4 vInnerRadii;
layout(location = 6) flat in vec4 vOuterRadii;
layout(location = 7) flat in vec2 vInnerOffset;
layout(location = 8) flat in vec2 vInnerHalf;

layout(location = 0) out vec4 FragColor;

// Distance contribution of one corner circle.
// s = direction toward the corner: (-1,-1)=TL, (1,-1)=TR, (-1,1)=BL, (1,1)=BR (y down)
// The circle centre may lie past the rect centre, so a radius can exceed
// half the width/height and the corner is still a true circle.
float cornerCut(vec2 p, vec2 hs, float r, vec2 s)
{
    if (r <= 0.0) return -1e9;
    vec2 c = s * (hs - r);
    vec2 d = (p - c) * s;
    if (d.x > 0.0 && d.y > 0.0) return length(p - c) - r;
    return -1e9;
}

// Radii order: x=TL, y=TR, z=BL, w=BR
float RoundRect4(vec2 p, vec2 hs, vec4 r)
{
    vec2 e = abs(p) - hs;
    float d = length(max(e, 0.0)) + min(max(e.x, e.y), 0.0);   // sharp rect
    d = max(d, cornerCut(p, hs, r.x, vec2(-1.0, -1.0)));
    d = max(d, cornerCut(p, hs, r.y, vec2( 1.0, -1.0)));
    d = max(d, cornerCut(p, hs, r.z, vec2(-1.0,  1.0)));
    d = max(d, cornerCut(p, hs, r.w, vec2( 1.0,  1.0)));
    return d;
}

void main()
{
    // Fast path -> no border radii or border
    // if (vRadius == vec4(0.0) && vBorder == vec4(0.0)) {
    //     FragColor = vBgColor;
    //     return;
    // }

    // Local space, centered at 0
    vec2 halfSize = vSize * 0.5;
    vec2 p = vLocalPos - halfSize;
    vec2 pInner = p - vInnerOffset;

    // Shapes
    float outer = RoundRect4(p, halfSize, vOuterRadii);
    float inner = RoundRect4(pInner, vInnerHalf, vInnerRadii);

    // Coverage
    float outerMask = smoothstep(0.5, -0.5, outer);
    float innerMask = (vInnerHalf.x > 0.0 && vInnerHalf.y > 0.0) ? smoothstep(0.5, -0.5, inner) : 0.0;
    innerMask = min(innerMask, outerMask); // inner must never exceed outer
    float borderMask = clamp(outerMask - innerMask, 0.0, 1.0);

    // Composite border + fill (no hard colour switch)
    float borderA = borderMask;
    float fillA   = innerMask  * vBgColor.a;
    vec3  premul  = vBorderColor.rgb * borderA + vBgColor.rgb * fillA;
    float alpha   = clamp(borderA + fillA, 0.0, 1.0);
    if (alpha <= 0.0) discard;

    // Output
    FragColor = vec4(premul / alpha, alpha);
}
