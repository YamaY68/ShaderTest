#include "Common/Pixel/PixelShader2DHeader.hlsli"
#include "SlotConfig.h"

// 光る量のスクリーン（Renderer がセットする）
Texture2D emissiveTex : register(SK_T(SK_T_EMISSIVE));

cbuffer cbEmissiveAdd : register(SK_B(SK_CB_MATERIAL))
{
    float g_strength; // 足す強さ（0：足さない）
    float3 g_pad; // 16バイトにそろえるため
}

// 元の絵に、光る量を足す
float4 main(PS_INPUT PSInput) : SV_TARGET0
{
    float4 color = tex.Sample(texSampler, PSInput.uv);
    float3 emissive = emissiveTex.Sample(texSampler, PSInput.uv).rgb;

    color.rgb += emissive * g_strength;
    return float4(color.rgb, 1.0f);
}