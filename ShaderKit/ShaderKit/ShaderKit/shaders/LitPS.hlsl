#include "SkVertexToPixel.hlsli"
#define PS_INPUT SkVertexToPixel
#define BUMPMAP 1   // 共通ヘッダーで法線マップ（t1）を宣言させる
#include "Common/Pixel/PixelShader3DHeader.hlsli"
#include "Frame.hlsli"
#include "NormalMap.hlsli"
#include "PointLights.hlsli"

cbuffer cbMaterial : register(SK_B(SK_CB_MATERIAL))
{
    float4 g_diffColor; // テクスチャに掛ける色（a：不透明度）
}

// 半透明用：その場で光を当てる（フォワード）
// ※不透明なモデルには GBufferPS を使う
float4 main(PS_INPUT PSInput) : SV_TARGET0
{
    float4 texColor = diffuseMapTexture.Sample(diffuseMapSampler, PSInput.uv);
    if (texColor.a < 0.01f)
    {
        discard;
    }

    float3 N = GetWorldNormal(PSInput);
    float3 L = normalize(-g_lightDir.xyz);
    float NdotL = saturate(dot(N, L));

    float3 albedo = texColor.rgb * g_diffColor.rgb;

    // 平行光源 ＋ 環境光 ＋ 点光源（ライティングパスと同じ計算）
    float3 light = g_lightColor.rgb * NdotL + g_ambient.rgb + GetPointLights(N, PSInput.worldPos);
    float3 color = albedo * light;

    return float4(color, texColor.a * g_diffColor.a);
}