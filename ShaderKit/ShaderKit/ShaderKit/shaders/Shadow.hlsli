// 影（平行光源のシャドウマップ）
// ※使う前に Frame.hlsli（SlotConfig.h）をインクルードしておく
#ifndef SK_SHADOW_HLSLI
#define SK_SHADOW_HLSLI

// 影の情報（Renderer が毎フレーム送る）
cbuffer cbShadow : register(SK_B(SK_CB_SHADOW))
{
    float4 g_lightViewProj[4];   // 光のカメラ（ビュー × 射影）。DxLib の行列の1行ずつ
    float4 g_shadowParams;       // x：影を使うか（1：使う）、y：ずらす量、z：シャドウマップの大きさ
    float4 g_shadowParams2;      // x：法線の向きに浮かせる量、y：ぼかしの広さ（0～2）
}

// シャドウマップ（光から一番近い物までの距離）
// 番号は、インクルードする前に SK_SHADOW_MAP_SLOT を決めておくと変えられる（全画面の処理は SK_T_SHADOW_MAP_2D）
#ifndef SK_SHADOW_MAP_SLOT
#define SK_SHADOW_MAP_SLOT SK_T_SHADOW_MAP
#endif
Texture2D shadowMapTex : register(SK_T(SK_SHADOW_MAP_SLOT));

// 平行光源がどれだけ届くか（1：届く、0：影の中、間：境目）
// worldPos：位置、N：法線（どちらもワールド）
float GetShadow(float3 worldPos, float3 N)
{
    if (g_shadowParams.x < 0.5f)
    {
        return 1.0f;
    }

    // 縞模様の対策：法線の向きに少し浮かせた所で調べる（自分自身の影に入らないように）
    float3 pos = worldPos + N * g_shadowParams2.x;

    // ワールド → 光のカメラの射影空間（DxLib の行列は「行ベクトル × 行列」）
    float4 p = pos.x * g_lightViewProj[0]
             + pos.y * g_lightViewProj[1]
             + pos.z * g_lightViewProj[2]
             + g_lightViewProj[3];
    p.xyz /= p.w;   // 平行投影なので w は 1 だが、念のため

    // 射影空間（-1～1、上が +）→ シャドウマップの UV（0～1、下が +）
    float2 uv = float2(p.x * 0.5f + 0.5f, -p.y * 0.5f + 0.5f);

    // 影を作る範囲の外は、影なし
    if (any(uv < 0.0f) || any(uv > 1.0f) || p.z > 1.0f)
    {
        return 1.0f;
    }

    // まわりのピクセルも調べて、光が届いた割合を返す（PCF：境目がなめらかになる）
    int size = (int)g_shadowParams.z;
    int2 center = min((int2)(uv * size), int2(size - 1, size - 1));
    int radius = clamp((int)g_shadowParams2.y, 0, 2);
    float depth = p.z - g_shadowParams.y;

    float lit = 0.0f;
    int count = 0;
    [loop]
    for (int y = -radius; y <= radius; y++)
    {
        [loop]
        for (int x = -radius; x <= radius; x++)
        {
            int2 texel = clamp(center + int2(x, y), int2(0, 0), int2(size - 1, size - 1));
            float nearest = shadowMapTex.Load(int3(texel, 0)).r;

            // 自分のほうが光から遠くなければ、光が届く
            lit += (depth > nearest) ? 0.0f : 1.0f;
            count++;
        }
    }
    return lit / count;
}

#endif
