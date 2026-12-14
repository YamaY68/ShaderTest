#include "Common/Pixel/PixelShader2DHeader.hlsli"
#include "Frame.hlsli"

// G-Buffer の法線（Renderer がセットする。t0 は色）
Texture2D normalTex : register(SK_T(SK_T_GB_NORMAL));

// ライティングパス：G-Buffer を読んで、画面全体に1回で光を当てる
float4 main(PS_INPUT PSInput) : SV_TARGET0
{
    float3 albedo = tex.Sample(texSampler, PSInput.uv).rgb;
    float4 normal = normalTex.Sample(texSampler, PSInput.uv);

    // w が 0：背景や光るものなど、光を当てないピクセル
    if (normal.w < 0.5f)
    {
        return float4(albedo, 1.0f);
    }

    float3 N = normalize(normal.xyz);
    float3 L = normalize(-g_lightDir.xyz);
    float NdotL = saturate(dot(N, L));

    float3 color = albedo * (g_lightColor.rgb * NdotL + g_ambient.rgb);
    return float4(color, 1.0f);
}