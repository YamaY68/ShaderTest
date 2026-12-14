// 影（平行光源のシャドウマップ）
// ※使う前に Frame.hlsli（SlotConfig.h）をインクルードしておく
#ifndef SK_SHADOW_HLSLI
#define SK_SHADOW_HLSLI

// 影の情報（Renderer が毎フレーム送る）
cbuffer cbShadow : register(SK_B(SK_CB_SHADOW))
{
    float4 g_lightViewProj[4];   // 光のカメラ（ビュー × 射影）。DxLib の行列の1行ずつ
    float4 g_shadowParams;       // x：影を使うか（1：使う）、y：ずらす量、z：シャドウマップの大きさ
}

// シャドウマップ（光から一番近い物までの距離）
Texture2D shadowMapTex : register(SK_T(SK_T_SHADOW_MAP));

// 平行光源がどれだけ届くか（1：届く、0：影の中）
float GetShadow(float3 worldPos)
{
    if (g_shadowParams.x < 0.5f)
    {
        return 1.0f;
    }

    // ワールド → 光のカメラの射影空間（DxLib の行列は「行ベクトル × 行列」）
    float4 p = worldPos.x * g_lightViewProj[0]
             + worldPos.y * g_lightViewProj[1]
             + worldPos.z * g_lightViewProj[2]
             + g_lightViewProj[3];
    p.xyz /= p.w;   // 平行投影なので w は 1 だが、念のため

    // 射影空間（-1～1、上が +）→ シャドウマップの UV（0～1、下が +）
    float2 uv = float2(p.x * 0.5f + 0.5f, -p.y * 0.5f + 0.5f);

    // 影を作る範囲の外は、影なし
    if (any(uv < 0.0f) || any(uv > 1.0f) || p.z > 1.0f)
    {
        return 1.0f;
    }

    // ピクセルの番号で直接読む（サンプラーがいらない）
    float size = g_shadowParams.z;
    int2 texel = min((int2)(uv * size), (int2)(size - 1.0f));
    float nearest = shadowMapTex.Load(int3(texel, 0)).r;

    // 自分のほうが光から遠ければ、手前に何かある ＝ 影の中
    return (p.z - g_shadowParams.y > nearest) ? 0.0f : 1.0f;
}

#endif
