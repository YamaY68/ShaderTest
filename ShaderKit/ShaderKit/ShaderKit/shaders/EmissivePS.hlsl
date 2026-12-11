#include "Common/VertexToPixelHeader.hlsli"
#define PS_INPUT VertexToPixelLit
#include "Common/Pixel/PixelShader3DHeader.hlsli"
#include "SlotConfig.h"

cbuffer cbMaterial : register(SK_B(SK_CB_MATERIAL))
{
    float4 g_emissive; // rgb：光る色、a：強さ
}

// 出力先：0番は色、1番は光る量
struct EmissiveOutput
{
    float4 color : SV_TARGET0;
    float4 emissive : SV_TARGET1;
};

// 自分で光る（ライトの計算をしない）
EmissiveOutput main(PS_INPUT PSInput)
{
    float4 texColor = diffuseMapTexture.Sample(diffuseMapSampler, PSInput.uv);
    if (texColor.a < 0.01f)
    {
        discard;
    }

    float3 color = texColor.rgb * g_emissive.rgb * g_emissive.a;

    EmissiveOutput output;
    output.color = float4(color, 1.0f); // ふつうの絵にも光る色で描く
    output.emissive = float4(color, 1.0f); // ブルーム用に光る量を残す
    return output;
}