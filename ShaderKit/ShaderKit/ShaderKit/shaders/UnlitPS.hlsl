#include "SkVertexToPixel.hlsli"
#define PS_INPUT SkVertexToPixel
#include "Common/Pixel/PixelShader3DHeader.hlsli"
#include "SlotConfig.h"

// 光を当てず、光りもしないモデル用（スカイドームなど）：テクスチャの色をそのまま出す
// ※影は受けない（光を当てないので）。影を落とさないなら、マテリアルで SetCastShadow(false) にする

cbuffer cbMaterial : register(SK_B(SK_CB_MATERIAL))
{
    float4 g_diffColor; // テクスチャに掛ける色（GBufferPS と同じ並びなので、同じ構造体で渡せる）
}

// 出力先：0番は色、1番は光る量、2番は法線、3番は位置
struct UnlitOutput
{
    float4 color : SV_TARGET0;
    float4 emissive : SV_TARGET1;
    float4 normal : SV_TARGET2;
    float4 position : SV_TARGET3;
};

UnlitOutput main(PS_INPUT PSInput)
{
    float4 texColor = diffuseMapTexture.Sample(diffuseMapSampler, PSInput.uv);
    if (texColor.a < 0.01f)
    {
        discard;
    }

    UnlitOutput output;
    output.color = float4(texColor.rgb * g_diffColor.rgb, 1.0f); // 色をそのまま書く（ライティングパスでもそのまま出る）
    output.emissive = float4(0.0f, 0.0f, 0.0f, 1.0f);            // 光らない（ブルームがかからない）
    output.normal = float4(0.0f, 0.0f, 0.0f, 1.0f);              // 長さ 0 ＝ 光を当てない（w は混ぜ合わせで使われるので 1）
    output.position = float4(PSInput.worldPos, 1.0f);
    return output;
}
