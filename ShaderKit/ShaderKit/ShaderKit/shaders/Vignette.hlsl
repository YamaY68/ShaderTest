#include "Common/Pixel/PixelShader2DHeader.hlsli"
#include "SlotConfig.h"

cbuffer cbVignette : register(SK_B(SK_CB_MATERIAL))
{
    float g_strength; // 暗くする強さ（0：変えない 1：まっ黒）
    float g_radius; // 暗くなり始める距離（中心から角までを 1 とする）
    float g_softness; // 暗くなりきるまでの幅
    float g_pad; // 16バイトにそろえるため
}

float4 main(PS_INPUT PSInput) : SV_TARGET0
{
    float4 color = tex.Sample(texSampler, PSInput.uv);

    // 中心からの距離（角で 1 になるように、中心から角までの長さ 0.7071 で割る）
    float2 d = PSInput.uv - 0.5f;
    float dist = length(d) / 0.7071f;

    // radius から radius + softness にかけて 0 → 1
    float v = smoothstep(g_radius, g_radius + g_softness, dist);

    color.rgb *= 1.0f - v * g_strength;
    return float4(color.rgb, 1.0f);
}