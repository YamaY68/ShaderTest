#include "Common/Pixel/PixelShader2DHeader.hlsli"

// モノクロ（人の目の感じ方に合わせた重みで明るさを出す）
float4 main(PS_INPUT PSInput) : SV_TARGET0
{
    float4 color = tex.Sample(texSampler, PSInput.uv);
    float y = dot(color.rgb, float3(0.299f, 0.587f, 0.114f));
    return float4(y, y, y, 1.0f);
}