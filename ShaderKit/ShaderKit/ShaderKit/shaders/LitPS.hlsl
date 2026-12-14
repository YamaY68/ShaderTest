#include "SkVertexToPixel.hlsli"
#define PS_INPUT SkVertexToPixel
#define BUMPMAP 1   // 共通ヘッダーで法線マップ（t1）を宣言させる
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

    // 法線マップ（接線が 0 でない＝法線マップ用の形式のときだけ）
    if (g_options.x > 0.5f && dot(PSInput.tangent, PSInput.tangent) > 0.0001f)
    {
        float3 T = normalize(PSInput.tangent);
        float3 B = normalize(PSInput.binormal);

        // 色（0～1）を向き（-1～1）に直す
        float3 nm = normalMapTexture.Sample(normalMapSampler, PSInput.uv).xyz * 2.0f - 1.0f;

        // 面の向き（接線・従法線・法線）を基準にした向きを、ワールドの向きにする
        N = normalize(T * nm.x + B * nm.y + N * nm.z);
    }
    float3 L = normalize(-g_lightDir.xyz);
    float NdotL = saturate(dot(N, L));

    float3 albedo = texColor.rgb * g_diffColor.rgb;
    float3 color = albedo * (g_lightColor.rgb * NdotL + g_ambient.rgb);

    return float4(color, texColor.a * g_diffColor.a);
}