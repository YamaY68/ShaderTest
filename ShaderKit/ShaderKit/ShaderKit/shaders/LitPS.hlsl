#include "SkVertexToPixel.hlsli"
#define PS_INPUT SkVertexToPixel
#define BUMPMAP 1   // 共通ヘッダーで法線マップ（t1）を宣言させる
#include "Common/Pixel/PixelShader3DHeader.hlsli"
#include "Frame.hlsli"
#include "NormalMap.hlsli"
#include "PointLights.hlsli"
#include "Shadow.hlsli"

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
    float3 V = normalize(g_cameraPos.xyz - PSInput.worldPos);
    float4 surface = GetSurface((int)g_surfaceId.x);

    // 平行光源（影の中では届かない。ライティングパスと同じ計算）
    float3 L = normalize(-g_lightDir.xyz);
    float shadow = min(GetShadow(PSInput.worldPos, N), CapsuleVisibility(PSInput.worldPos, L, 10000.0f));
    float3 diffuse = g_lightColor.rgb * saturate(dot(N, L)) * shadow;
    float3 specular = g_lightColor.rgb * Specular(N, L, V, surface) * shadow;

    // 点光源（ライティングパスと同じ計算）
    AddPointLights(N, PSInput.worldPos, V, surface, diffuse, specular);

    // 明るさ（＋環境光）は物の色に掛け、光沢は足す
    float3 albedo = texColor.rgb * g_diffColor.rgb;
    float3 color = albedo * (diffuse + g_ambient.rgb) + specular;

    return float4(color, texColor.a * g_diffColor.a);
}
