#include "SkVertexToPixel.hlsli"
#define PS_INPUT SkVertexToPixel
#include "Common/Pixel/PixelShader3DHeader.hlsli"

// シャドウマップ用：光から見た深度（0：近い ～ 1：遠い）を書く
// ※Renderer が光のカメラ（平行投影）にしてから描くので、svPos.z がそのまま光からの距離になる
float4 main(PS_INPUT PSInput) : SV_TARGET0
{
    // 透明な部分（抜き）は影を落とさない
    float4 texColor = diffuseMapTexture.Sample(diffuseMapSampler, PSInput.uv);
    if (texColor.a < 0.01f)
    {
        discard;
    }

    return float4(PSInput.svPos.z, 0.0f, 0.0f, 1.0f);
}
