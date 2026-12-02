#version 450

layout(location = 0) in vec2 vUV;
layout(location = 1) in vec2 vScreenPos;
layout(location = 2) in vec4 vColor;
layout(location = 3) flat in vec4 vClipRect;   // left, top, right, bottom

layout(location = 0) out vec4 FragColor;

layout(set = 0, binding = 0) uniform sampler2D uFontTexture;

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

    float alpha = texture(uFontTexture, vUV).r;
    FragColor = vec4(vColor.rgb, vColor.a * alpha);
}
