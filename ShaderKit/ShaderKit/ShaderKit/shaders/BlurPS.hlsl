#include "Common/Pixel/PixelShader2DHeader.hlsli"
#include "SlotConfig.h"

cbuffer cbBlur : register(SK_B(SK_CB_MATERIAL))
{
    float2 g_step; // 隣の点までの距離（UV）。横か縦の片方だけ値が入る
    float2 g_pad; // 16バイトにそろえるため
}

// 真ん中から 0～4 個離れた点の重み（ガウス分布。両側を足すと合計 1）
static const float WEIGHTS[5] = { 0.2270270f, 0.1945946f, 0.1216216f, 0.0540541f, 0.0162162f };

// g_step の向きに、前後4つずつの点を混ぜてぼかす
float4 main(PS_INPUT PSInput) : SV_TARGET0
{
    float3 color = tex.Sample(texSampler, PSInput.uv).rgb * WEIGHTS[0];

    for (int i = 1; i < 5; i++)
    {
        float2 offset = g_step * i;
        color += tex.Sample(texSampler, PSInput.uv + offset).rgb * WEIGHTS[i];
        color += tex.Sample(texSampler, PSInput.uv - offset).rgb * WEIGHTS[i];
    }

    return float4(color, 1.0f);
}