#include "SkVertexToPixel.hlsli"
#define PS_INPUT SkVertexToPixel
#include "Common/Pixel/PixelShader3DHeader.hlsli"
#include "SlotConfig.h"

cbuffer cbMaterial : register(SK_B(SK_CB_MATERIAL))
{
    float4 g_emissive; // rgb：光る色、a：強さ
}

// 出力先：0番は色、1番は光る量、2番は法線、3番は位置
struct EmissiveOutput
{
    float4 color : SV_TARGET0;
    float4 emissive : SV_TARGET1;
    float4 normal : SV_TARGET2;
    float4 position : SV_TARGET3;
};

// 自分で光る（光を当てない。G-Buffer に書く）
EmissiveOutput main(PS_INPUT PSInput)
{
    float4 texColor = diffuseMapTexture.Sample(diffuseMapSampler, PSInput.uv);
    if (texColor.a < 0.01f)
    {
        discard;
    }

    float3 color = texColor.rgb * g_emissive.rgb * g_emissive.a;

    EmissiveOutput output;
    output.color = float4(color, 1.0f); // 光る色をそのまま色として書く
    output.emissive = float4(color, 1.0f); // ブルーム用に光る量を残す
    output.normal = float4(0.0f, 0.0f, 0.0f, 1.0f); // 長さ 0 ＝ 光を当てない（w は混ぜ合わせで使われるので 1）
    output.position = float4(PSInput.worldPos, 1.0f);
    return output;
}