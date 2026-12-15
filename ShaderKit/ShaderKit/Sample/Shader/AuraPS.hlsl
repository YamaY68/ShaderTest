#include "SkVertexToPixel.hlsli"
#define PS_INPUT SkVertexToPixel
#include "Common/Pixel/PixelShader3DHeader.hlsli"
#include "Frame.hlsli"
#include "Instance.hlsli"

cbuffer cbMaterial : register(SK_B(SK_CB_MATERIAL))
{
    float g_time;    // 経過時間（秒）。全部のオーラで同じなので、マテリアルのパラメータで送る
    float3 g_pad;    // 16バイトにそろえるため
}

// 出力先：0番は色、1番は光る量（半透明は2枚とも出す決まり）
struct AuraOutput
{
    float4 color : SV_TARGET0;
    float4 emissive : SV_TARGET1;
};

// オーラ：輪郭ほど明るく、下から上へ波が流れる。加算（DX_BLENDMODE_ADD）で重ねる
// g_instance：rgb＝色 × 強さ、w＝太らせる量（頂点シェーダーで使う）
AuraOutput main(PS_INPUT PSInput)
{
    float3 N = normalize(PSInput.normal);
    float3 V = normalize(g_cameraPos.xyz - PSInput.worldPos);

    // 輪郭ほど明るい（目の向きと面の向きが直角に近いほど 1。リムライト）
    float rim = 1.0f - saturate(dot(N, V));
    rim = rim * rim;

    // 下から上へ流れる波（高さと時間で明るさをゆらす）
    float wave = 0.6f + 0.4f * sin(PSInput.worldPos.y * 0.1f - g_time * 6.0f);

    float a = saturate(rim * wave);

    AuraOutput output;
    output.color = float4(g_instance.rgb, a);
    output.emissive = float4(g_instance.rgb, a);   // 光る量にも足す（ブルームでにじむ）
    return output;
}
