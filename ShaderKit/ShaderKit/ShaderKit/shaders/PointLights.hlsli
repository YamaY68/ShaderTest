// 点光源の一覧と、点光源の光を求める関数（LightingPS と LitPS で使う）
// ※使う前に Frame.hlsli（SlotConfig.h）をインクルードしておく
#ifndef SK_POINT_LIGHTS_HLSLI
#define SK_POINT_LIGHTS_HLSLI

// 点光源の一覧（Renderer が毎フレーム送る）
cbuffer cbLights : register(SK_B(SK_CB_LIGHTS))
{
    float4 g_lightInfo;                             // x：点光源の数
    float4 g_pointPosRange[SK_MAX_POINT_LIGHTS];    // xyz：位置、w：届く範囲
    float4 g_pointColor[SK_MAX_POINT_LIGHTS];       // rgb：色 × 強さ
}

// 点光源の明るさの減り方（距離 0 で 1、届く範囲の端でちょうど 0）
float Attenuation(float dist, float range)
{
    float t = saturate(1.0f - dist / range);
    return t * t;
}

// 点光源の光を全部足したもの
// N：法線（ワールド）、worldPos：位置（ワールド）
float3 GetPointLights(float3 N, float3 worldPos)
{
    float3 light = float3(0.0f, 0.0f, 0.0f);

    int count = (int)g_lightInfo.x;
    [loop]
    for (int i = 0; i < count; i++)
    {
        float3 toLight = g_pointPosRange[i].xyz - worldPos;
        float dist = length(toLight);
        float range = g_pointPosRange[i].w;
        if (dist < range)
        {
            float3 L = toLight / max(dist, 0.0001f);
            light += g_pointColor[i].rgb * saturate(dot(N, L)) * Attenuation(dist, range);
        }
    }

    return light;
}

#endif
