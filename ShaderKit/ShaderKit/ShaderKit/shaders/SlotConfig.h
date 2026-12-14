#ifdef __cplusplus
#pragma once
#endif
#ifndef SK_SLOT_CONFIG_H
#define SK_SLOT_CONFIG_H

// 定数バッファのスロット番号（DxLib が b0～b3 を使うので b4 から）
#define SK_CB_FRAME     4   // カメラ・ライト（1フレーム1回）
#define SK_CB_MATERIAL  7   // マテリアル個別

// テクスチャのスロット番号（全画面の処理用。t0 は前の画像）
#define SK_T_EMISSIVE   1   // ぼかした光（ブルーム・ポストエフェクト用）
#define SK_T_GB_NORMAL  2   // G-Buffer の法線（ライティングパス用）
// HLSL 用：数字から register(b4) の "b4" を作る
#ifndef __cplusplus
#define SK_B_IMPL(n) b##n
#define SK_B(n) SK_B_IMPL(n)
#define SK_T_IMPL(n) t##n
#define SK_T(n) SK_T_IMPL(n)
#endif

#endif