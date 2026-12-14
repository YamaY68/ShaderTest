#include "Common/Pixel/PixelShader2DHeader.hlsli"
#include "SlotConfig.h"

cbuffer cbDebugView : register(SK_B(SK_CB_MATERIAL))
{
    float g_scale; // 掛ける値
    float g_offset; // 足す値
    float2 g_pad; // 16バイトにそろえるため
}

// 確認用：値を「値 × g_scale ＋ g_offset」で色に直して映す（負の値も見えるようにする）
float4 main(PS_INPUT PSInput) : SV_TARGET0
{
    float3 value = tex.Sample(texSampler, PSInput.uv).rgb;
    return float4(saturate(value * g_scale + g_offset), 1.0f);
}