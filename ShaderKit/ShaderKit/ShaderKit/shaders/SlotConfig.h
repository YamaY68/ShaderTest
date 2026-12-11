#ifdef __cplusplus
#pragma once
#endif
#ifndef SK_SLOT_CONFIG_H
#define SK_SLOT_CONFIG_H

// 定数バッファのスロット番号（DxLib が b0～b3 を使うので b4 から）
#define SK_CB_FRAME     4   // カメラ・ライト（1フレーム1回）
#define SK_CB_MATERIAL  7   // マテリアル個別

// HLSL 用：数字から register(b4) の "b4" を作る
#ifndef __cplusplus
#define SK_B_IMPL(n) b##n
#define SK_B(n) SK_B_IMPL(n)
#endif

#endif