#include "Common/Pixel/PixelShader2DHeader.hlsli"

// 受け取った画像をそのまま出す（画面に写すとき用）
float4 main(PS_INPUT PSInput) : SV_TARGET0
{
    float4 color = tex.Sample(texSampler, PSInput.uv);
    return float4(color.rgb, 1.0f);
}