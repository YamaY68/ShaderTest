#include "SkVertexToPixel.hlsli"
#define PS_INPUT SkVertexToPixel
#define BUMPMAP 1   // 共通ヘッダーで法線マップ（t1）を宣言させる
#include "Common/Pixel/PixelShader3DHeader.hlsli"
#include "Frame.hlsli"
#include "NormalMap.hlsli"
#include "Surface.hlsli"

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
// ※自分で G-Buffer に書くシェーダーを作るときは、README.md の「G-Buffer に書くときの決まり」を守る（w はいつも 1 など）
GBufferOutput main(PS_INPUT PSInput)
{
    float4 texColor = diffuseMapTexture.Sample(diffuseMapSampler, PSInput.uv);
    if (texColor.a < 0.01f)
    {
        discard;
    }

    float3 N = GetWorldNormal(PSInput);
    float3 albedo = texColor.rgb * g_diffColor.rgb;

    GBufferOutput output;
    output.color = float4(albedo, 1.0f);                 // 光を当てる前の色（光はライティングパスで当てる）
    output.emissive = float4(0.0f, 0.0f, 0.0f, 1.0f);    // 光らない
    // 法線の長さ：質感の番号 + 1（w は混ぜ合わせで使われるので、いつも 1 にする）
    output.normal = float4(N * (g_surfaceId.x + 1.0f), 1.0f);
    output.position = float4(PSInput.worldPos, 1.0f);
    return output;
}