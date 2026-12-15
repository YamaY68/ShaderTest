#include "Common/Pixel/PixelShader2DHeader.hlsli"
#include "SlotConfig.h"

cbuffer cbDebugView : register(SK_B(SK_CB_MATERIAL))
{
    float g_scale; // 掛ける値
    float g_offset; // 足す値
    float g_normalize; // 1 なら、先に長さを 1 にする（法線用。法線の長さには質感の番号が入っているため）
    float g_pad; // 16バイトにそろえるため
}

// 確認用：値を「値 × g_scale ＋ g_offset」で色に直して映す（負の値も見えるようにする）
float4 main(PS_INPUT PSInput) : SV_TARGET0
{
    float3 value = tex.Sample(texSampler, PSInput.uv).rgb;
    if (g_normalize > 0.5f && dot(value, value) > 0.0001f)
    {
        value = normalize(value);
    }
    return float4(saturate(value * g_scale + g_offset), 1.0f);
}