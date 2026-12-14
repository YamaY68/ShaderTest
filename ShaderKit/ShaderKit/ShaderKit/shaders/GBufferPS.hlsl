#include "SkVertexToPixel.hlsli"
#define PS_INPUT SkVertexToPixel
#define BUMPMAP 1   // 共通ヘッダーで法線マップ（t1）を宣言させる
#include "Common/Pixel/PixelShader3DHeader.hlsli"
#include "Frame.hlsli"
#include "NormalMap.hlsli"

cbuffer cbMaterial : register(SK_B(SK_CB_MATERIAL))
{
    float4 g_diffColor; // テクスチャに掛ける色
}

// 出力先：0番は色、1番は光る量、2番は法線、3番は位置
struct GBufferOutput
{
    float4 color : SV_TARGET0;
    float4 emissive : SV_TARGET1;
    float4 normal : SV_TARGET2;
    float4 position : SV_TARGET3;
};

// 不透明なモデル用：G-Buffer に書き出す
GBufferOutput main(PS_INPUT PSInput)
{
    float4 texColor = diffuseMapTexture.Sample(diffuseMapSampler, PSInput.uv);
    if (texColor.a < 0.01f)
    {
        discard;
    }

    float3 N = GetWorldNormal(PSInput);
    float3 albedo = texColor.rgb * g_diffColor.rgb;

    // D-1 ではまだここで光を当てる（D-2 でライティングパスに移す）
    float3 L = normalize(-g_lightDir.xyz);
    float NdotL = saturate(dot(N, L));
    float3 color = albedo * (g_lightColor.rgb * NdotL + g_ambient.rgb);

    GBufferOutput output;
    output.color = float4(color, 1.0f);
    output.emissive = float4(0.0f, 0.0f, 0.0f, 1.0f); // 光らない
    output.normal = float4(N, 1.0f); // w：1 なら光を当てる（D-2 で使う）
    output.position = float4(PSInput.worldPos, 1.0f);
    return output;
}