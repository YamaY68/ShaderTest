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
    float4 g_fogColor; // rgb：フォグの色、a：使うか（1：使う）
    float4 g_fogParams; // x：かかり始める距離、y：一番濃くなる距離、z：距離の一番濃い割合、w：高さの上端
    float4 g_fogParams2; // x：高さの幅（0：使わない）、y：高さの一番濃い割合
}

#endif
