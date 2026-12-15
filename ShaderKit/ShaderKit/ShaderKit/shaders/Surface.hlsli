// 質感の表と、描いているマテリアルの質感の番号、光沢の計算
// ※使う前に Frame.hlsli（SlotConfig.h）をインクルードしておく
#ifndef SK_SURFACE_HLSLI
#define SK_SURFACE_HLSLI

// 質感の表（Renderer が毎フレーム送る）
cbuffer cbSurfaces : register(SK_B(SK_CB_SURFACES))
{
    float4 g_surfaces[SK_MAX_SURFACES];   // x：光沢の強さ、y：光沢の鋭さ、zw：予備
}

// 描いているマテリアルの質感の番号（Material が送る）
cbuffer cbSurfaceId : register(SK_B(SK_CB_SURFACE_ID))
{
    float4 g_surfaceId;   // x：質感の番号
}

// 番号から質感を引く（範囲の外なら標準）
float4 GetSurface(int id)
{
    if (id < 0 || id >= SK_MAX_SURFACES)
    {
        id = 0;
    }
    return g_surfaces[id];
}

// 光沢（Blinn-Phong）
// N：法線、L：光の来る向き、V：目の向き（すべてワールド・長さ 1）
float Specular(float3 N, float3 L, float3 V, float4 surface)
{
    // 光の当たり具合（正面：1、かすめる：0 に近い、裏：0 以下）
    float NdotL = dot(N, L);

    // 光沢なし、または光が裏から当たっているときは 0
    if (surface.x <= 0.0f || NdotL <= 0.0f)
    {
        return 0.0f;
    }

    // 光の向きと目の向きの真ん中（ハーフベクトル）が法線に近いほど強く光る
    // 光の当たり具合を掛けて、かすめる所ではなめらかに弱くする（表と裏の境目で急に消えて、まだらにならないように）
    float3 H = normalize(L + V);
    return surface.x * pow(saturate(dot(N, H)), surface.y) * NdotL;
}

#endif
