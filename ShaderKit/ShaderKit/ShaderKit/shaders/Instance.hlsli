// 描いている物1つ分の情報（描く直前に Material が送る）
// ・質感の番号（マテリアルの設定）
// ・Submit ごとの値（Renderer::Submit の最後の引数。斬撃の進み具合など、1つずつ違う値に使う）
// 頂点シェーダーとピクセルシェーダーの両方から読める
#ifndef SK_INSTANCE_HLSLI
#define SK_INSTANCE_HLSLI

#include "SlotConfig.h"

cbuffer cbInstance : register(SK_B(SK_CB_SURFACE_ID))
{
    float4 g_surfaceId;   // x：質感の番号
    float4 g_instance;    // Submit ごとの値（使い方は自由。渡さなければ 0）
}

#endif
