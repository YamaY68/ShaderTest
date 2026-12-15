// 点光源の一覧と、点光源の光を足す関数、カプセルの影（LightingPS と LitPS で使う）
// ※使う前に Frame.hlsli（SlotConfig.h）をインクルードしておく
#ifndef SK_POINT_LIGHTS_HLSLI
#define SK_POINT_LIGHTS_HLSLI

#include "Surface.hlsli"

// 点光源の一覧と、影を落とすカプセル（Renderer が毎フレーム送る）
cbuffer cbLights : register(SK_B(SK_CB_LIGHTS))
{
    float4 g_lightInfo;                                 // x：点光源の数、y：カプセルの数
    float4 g_pointPosRange[SK_MAX_POINT_LIGHTS];        // xyz：位置、w：届く範囲
    float4 g_pointColor[SK_MAX_POINT_LIGHTS];           // rgb：色 × 強さ、w：カプセルの影を落とすか
    float4 g_capsuleA[SK_MAX_SHADOW_CAPSULES];          // xyz：片方の端、w：半径
    float4 g_capsuleB[SK_MAX_SHADOW_CAPSULES];          // xyz：もう片方の端
}

// 点光源の明るさの減り方（距離 0 で 1、届く範囲の端でちょうど 0）
float Attenuation(float dist, float range)
{
    float t = saturate(1.0f - dist / range);
    return t * t;
}

// 点 p と、線分 a-b の一番近い距離
float PointSegmentDistance(float3 p, float3 a, float3 b)
{
    float3 ab = b - a;
    float t = saturate(dot(p - a, ab) / max(dot(ab, ab), 0.0001f));
    return length(p - (a + ab * t));
}

// 線分 p-q と、線分 a-b の一番近い距離
// s：一番近い所が p-q のどこか（0：p ～ 1：q）
float SegmentSegmentDistance(float3 p, float3 q, float3 a, float3 b, out float s)
{
    float3 d1 = q - p;   // 影を受ける点 → 光
    float3 d2 = b - a;   // カプセルの芯
    float3 r = p - a;
    float len1 = dot(d1, d1);
    float len2 = max(dot(d2, d2), 0.0001f);   // 両端が同じ（球）でも割れるように
    float c = dot(d1, r);
    float f = dot(d2, r);
    float k = dot(d1, d2);

    // まず、2本の直線の一番近い所を求めて、線分の中に収める
    float denom = len1 * len2 - k * k;
    s = (denom > 0.0001f) ? saturate((k * f - c * len2) / denom) : 0.0f;
    float t = (k * s + f) / len2;

    // カプセルの芯の外に出たら、端に合わせて s を求め直す
    if (t < 0.0f)
    {
        t = 0.0f;
        s = saturate(-c / len1);
    }
    else if (t > 1.0f)
    {
        t = 1.0f;
        s = saturate((k - c) / len1);
    }

    return length((p + d1 * s) - (a + d2 * t));
}

// カプセルの影：worldPos から光の方へ maxDist 進む間に、カプセルにさえぎられない割合（1：さえぎられない、0：影）
// L：光の来る向き（長さ 1）、maxDist：光までの距離（平行光源なら十分大きな値）
float CapsuleVisibility(float3 worldPos, float3 L, float maxDist)
{
    float vis = 1.0f;
    float3 q = worldPos + L * maxDist;
    int count = (int)g_lightInfo.y;

    [loop]
    for (int i = 0; i < count; i++)
    {
        float3 a = g_capsuleA[i].xyz;
        float3 b = g_capsuleB[i].xyz;
        float radius = g_capsuleA[i].w;

        // 体の表面（そのカプセルのすぐ近く）は、そのカプセルでは影にしない
        if (PointSegmentDistance(worldPos, a, b) < radius * 1.2f)
        {
            continue;
        }

        float s;
        float d = SegmentSegmentDistance(worldPos, q, a, b, s);

        // カプセルから離れるほど、ふちを広くぼかす（根元はくっきり、遠くはぼやける）
        float along = s * maxDist;
        float width = max(radius * 0.5f, along * 0.1f);

        // 重なったときは一番暗いものを使う（二重に暗くならないように）
        vis = min(vis, smoothstep(radius - width * 0.5f, radius + width * 0.5f, d));
    }
    return vis;
}

// 点光源の光を全部足す
// N：法線、worldPos：位置、V：目の向き（ワールド）、surface：質感（光沢に使う）
// diffuse：明るさ（物の色に掛ける分）、specular：光沢（物の色に関係なく足す分）
void AddPointLights(float3 N, float3 worldPos, float3 V, float4 surface,
                    inout float3 diffuse, inout float3 specular)
{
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
            float3 c = g_pointColor[i].rgb * Attenuation(dist, range);

            // カプセルの影（この光が影を落とす設定のときだけ）
            if (g_pointColor[i].w > 0.5f)
            {
                c *= CapsuleVisibility(worldPos, L, dist);
            }

            diffuse += c * saturate(dot(N, L));
            specular += c * Specular(N, L, V, surface);
        }
    }
}

#endif
