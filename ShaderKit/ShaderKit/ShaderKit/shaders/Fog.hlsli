// フォグ（遠いほど・低いほど、フォグの色に近づける）
// ※使う前に Frame.hlsli をインクルードしておく
#ifndef SK_FOG_HLSLI
#define SK_FOG_HLSLI

// receive：受ける割合（質感の z）
float3 ApplyFog(float3 color, float3 worldPos, float receive)
{
    if (g_fogColor.a < 0.5f || receive <= 0.0f)
    {
        return color;
    }

    // 距離
    float dist = distance(g_cameraPos.xyz, worldPos);
    float amount = smoothstep(g_fogParams.x, g_fogParams.y, dist) * g_fogParams.z;

    // 高さ（heightTop より下ほど濃い）
    if (g_fogParams2.x > 0.0f)
    {
        float h = saturate((g_fogParams.w - worldPos.y) / g_fogParams2.x) * g_fogParams2.y;
        amount = max(amount, h);
    }

    return lerp(color, g_fogColor.rgb, saturate(amount) * receive);
}

#endif
