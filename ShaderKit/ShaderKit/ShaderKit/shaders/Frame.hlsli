// カメラとライト（1フレーム1回、Renderer::BeginFrame が送る）
#ifndef SK_FRAME_HLSLI
#define SK_FRAME_HLSLI

#include "SlotConfig.h"

cbuffer cbFrame : register(SK_B(SK_CB_FRAME))
{
    float4 g_cameraPos; // xyz：カメラ位置
    float4 g_lightDir; // xyz：光が進む方向
    float4 g_lightColor; // rgb：平行光源の色
    float4 g_ambient; // rgb：環境光の色
    float4 g_options; // x：法線マップを使うか（1：使う 0：使わない）
}

#endif
