#include "Common/VertexToPixelHeader.hlsli"
#define PS_INPUT VertexToPixelLit
#include "Common/Pixel/PixelShader3DHeader.hlsli"
#include "Frame.hlsli"

cbuffer cbMaterial : register(SK_B(SK_CB_MATERIAL))
{
    float4 g_diffColor; // テクスチャに掛ける色（a：不透明度）
}

float4 main(PS_INPUT PSInput) : SV_TARGET0
{
    float4 texColor = diffuseMapTexture.Sample(diffuseMapSampler, PSInput.uv);
    if (texColor.a < 0.01f)
    {
        discard;
    }

    float3 N = normalize(PSInput.normal);
    float3 L = normalize(-g_lightDir.xyz);
    float NdotL = saturate(dot(N, L));

    float3 albedo = texColor.rgb * g_diffColor.rgb;
    float3 color = albedo * (g_lightColor.rgb * NdotL + g_ambient.rgb);

    return float4(color, texColor.a * g_diffColor.a);
}