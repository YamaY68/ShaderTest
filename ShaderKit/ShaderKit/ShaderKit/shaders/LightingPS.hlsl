#include "Common/Pixel/PixelShader2DHeader.hlsli"
#include "Frame.hlsli"
#include "PointLights.hlsli"

// G-Buffer（Renderer がセットする。t0 は色）
Texture2D normalTex : register(SK_T(SK_T_GB_NORMAL));
Texture2D positionTex : register(SK_T(SK_T_GB_POSITION));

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
    float3 worldPos = positionTex.Sample(texSampler, PSInput.uv).xyz;

    // 平行光源 ＋ 環境光
    float3 L = normalize(-g_lightDir.xyz);
    float3 light = g_lightColor.rgb * saturate(dot(N, L)) + g_ambient.rgb;

    // 点光源を足す
    light += GetPointLights(N, worldPos);

    return float4(albedo * light, 1.0f);
}