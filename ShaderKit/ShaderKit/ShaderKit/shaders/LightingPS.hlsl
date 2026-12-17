#include "Common/Pixel/PixelShader2DHeader.hlsli"
#include "Frame.hlsli"
#include "PointLights.hlsli"
#define SK_SHADOW_MAP_SLOT SK_T_SHADOW_MAP_2D   // 全画面の処理なので 4番で受け取る
#include "Shadow.hlsli"
#include "Fog.hlsli"

// G-Buffer（Renderer がセットする。t0 は色）
Texture2D normalTex : register(SK_T(SK_T_GB_NORMAL));
Texture2D positionTex : register(SK_T(SK_T_GB_POSITION));

// ライティングパス：G-Buffer を読んで、画面全体に1回で光を当てる
float4 main(PS_INPUT PSInput) : SV_TARGET0
{
    float3 albedo = tex.Sample(texSampler, PSInput.uv).rgb;
    float4 normal = normalTex.Sample(texSampler, PSInput.uv);

    // 法線の長さ：0 なら光を当てない（背景や光るもの）、それ以外は「質感の番号 + 1」
    // ※w はモデルの混ぜ合わせ（アルファブレンド）で不透明度として使われるので、いつも 1 にしてある
    float normalLength = length(normal.xyz);
    if (normalLength < 0.5f)
    {
        return float4(albedo, 1.0f);
    }

    float3 N = normal.xyz / normalLength;
    float3 worldPos = positionTex.Sample(texSampler, PSInput.uv).xyz;
    float3 V = normalize(g_cameraPos.xyz - worldPos);
    float4 surface = GetSurface((int)(normalLength + 0.5f) - 1);

    // 平行光源（影の中では届かない）
    float3 L = normalize(-g_lightDir.xyz);
    // シャドウマップとカプセルの、暗い方を使う（同じ物の影が二重に暗くならないように）
    float shadow = min(GetShadow(worldPos, N), CapsuleVisibility(worldPos, L, 10000.0f));
    float3 diffuse = g_lightColor.rgb * saturate(dot(N, L)) * shadow;
    float3 specular = g_lightColor.rgb * Specular(N, L, V, surface) * shadow;

    // 点光源
    AddPointLights(N, worldPos, V, surface, diffuse, specular);

    // 明るさ（＋環境光）は物の色に掛け、光沢は足す
    float3 color = albedo * (diffuse + g_ambient.rgb) + specular;
    color = ApplyFog(color, worldPos, surface.z);   // 質感の z：フォグを受ける割合
    return float4(color, 1.0f);
}
