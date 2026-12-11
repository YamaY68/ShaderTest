#include "Common/VertexToPixelHeader.hlsli"
#define PS_INPUT VertexToPixelLit
#include "Common/Pixel/PixelShader3DHeader.hlsli"
#include "SlotConfig.h"

cbuffer cbMaterial : register(SK_B(SK_CB_MATERIAL))
{
    float4 g_emissive; // rgb：光る色、a：強さ
}

// 自分で光る（ライトの計算をしない）
float4 main(PS_INPUT PSInput) : SV_TARGET0
{
    float4 texColor = diffuseMapTexture.Sample(diffuseMapSampler, PSInput.uv);
    if (texColor.a < 0.01f)
    {
        discard;
    }

    float3 color = texColor.rgb * g_emissive.rgb * g_emissive.a;
    return float4(color, 1.0f);
}