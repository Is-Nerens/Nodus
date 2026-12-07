#version 450

layout(location = 0) in vec2 vLocalPos;
layout(location = 1) in vec2 vScreenPos;
layout(location = 2) flat in vec2 vHalfSize;
layout(location = 3) flat in vec4 vRadius;
layout(location = 4) flat in float vSigma;
layout(location = 5) flat in vec4 vClipRect;   // left, top, right, bottom
layout(location = 6) flat in vec4 vColor;

layout(location = 0) out vec4 FragColor;

float sdRoundRect(vec2 p, vec2 b, float r)
{
    vec2 q = abs(p) - b + r;
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}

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

    vec2 p = vLocalPos;

    // Corner radius for this quadrant (same order as the border shader)
    float r = p.x > 0.0 ? (p.y > 0.0 ? vRadius.w : vRadius.y) : (p.y > 0.0 ? vRadius.z : vRadius.x);
    r = min(r, min(vHalfSize.x, vHalfSize.y));

    // Signed distance to the shadow shape: negative inside, positive outside
    float d = sdRoundRect(p, vHalfSize, r);

    float a;
    if (vSigma < 0.01) {
        // blur = 0: hard-edged shadow with 1px antialiasing
        a = smoothstep(0.5, -0.5, d);
    } else {
        // Gaussian edge profile: 1 - normalCDF(d / sigma), via a logistic approximation
        float t = clamp(d / vSigma, -6.0, 6.0);
        a = 1.0 / (1.0 + exp(1.5976 * t * (1.0 + 0.04417 * t * t)));
    }

    float alpha = a * vColor.a;
    if (alpha <= 0.0) discard;
    FragColor = vec4(vColor.rgb, alpha);
}
