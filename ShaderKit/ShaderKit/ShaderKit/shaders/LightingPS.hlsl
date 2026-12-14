#include "Common/Pixel/PixelShader2DHeader.hlsli"
#include "Frame.hlsli"

// G-Buffer（Renderer がセットする。t0 は色）
Texture2D normalTex : register(SK_T(SK_T_GB_NORMAL));
Texture2D positionTex : register(SK_T(SK_T_GB_POSITION));

// 点光源の一覧
cbuffer cbLights : register(SK_B(SK_CB_LIGHTS))
{
    float4 g_lightInfo; // x：点光源の数
    float4 g_pointPosRange[SK_MAX_POINT_LIGHTS]; // xyz：位置、w：届く範囲
    float4 g_pointColor[SK_MAX_POINT_LIGHTS]; // rgb：色 × 強さ
}

// 点光源の明るさの減り方（距離 0 で 1、届く範囲の端でちょうど 0）
float Attenuation(float dist, float range)
{
    float t = saturate(1.0f - dist / range);
    return t * t;
}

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

    // 点光源を1つずつ足す
    int count = (int) g_lightInfo.x;
    [loop]
    for (int i = 0; i < count; i++)
    {
        float3 toLight = g_pointPosRange[i].xyz - worldPos;
        float dist = length(toLight);
        float range = g_pointPosRange[i].w;
        if (dist < range)
        {
            float3 Lp = toLight / max(dist, 0.0001f);
            light += g_pointColor[i].rgb * saturate(dot(N, Lp)) * Attenuation(dist, range);
        }
    }

    return float4(albedo * light, 1.0f);
}