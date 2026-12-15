#ifdef __cplusplus
#pragma once
#endif
#ifndef SK_SLOT_CONFIG_H
#define SK_SLOT_CONFIG_H

// ※自分でシェーダーを書くときの決まり（どの番号が空いているかなど）は、ShaderKit の README.md を見る

// 定数バッファのスロット番号（DxLib が b0～b3 を使うので b4 から）
#define SK_CB_FRAME     4   // カメラ・ライト（1フレーム1回）
#define SK_CB_MATERIAL  7   // マテリアル個別
#define SK_CB_LIGHTS    5   // 点光源の一覧（ライティングパス用）
#define SK_CB_SURFACES  6   // 質感の表（ライティングパス・LitPS 用）
#define SK_CB_SURFACE_ID 8  // 描いている物1つ分（質感の番号と、Submit ごとの値。Material が描く直前に送る）
#define SK_CB_SHADOW    9   // 影（光のカメラの行列など。ライティングパス用）
// テクスチャのスロット番号（全画面の処理用。t0 は前の画像）
#define SK_T_EMISSIVE   1   // ぼかした光（ブルーム・ポストエフェクト用）
#define SK_T_GB_NORMAL  2   // G-Buffer の法線（ライティングパス用）
#define SK_T_GB_POSITION 3  // G-Buffer の位置（ライティングパス用）
#define SK_T_SHADOW_MAP 8   // シャドウマップ（DxLib 自身の影用の番号。ShaderKit は DxLib の影の機能を使わないので空いている）
#define SK_T_SHADOW_MAP_2D 4 // シャドウマップ（ライティングパス用。全画面の処理では 8番以降を付けると Release で落ちるため）
// ※DxLib が扱えるテクスチャの番号は t0～t10 まで（t11 にしたら描画で落ちた）。追加のテクスチャもこの中で空いている番号を使う

// 点光源の最大数（定数バッファの大きさが決まるので、C++ と HLSL で同じ値を使う）
#define SK_MAX_POINT_LIGHTS 16

// 質感の最大数（0番は「標準（光沢なし）」として最初からある）
#define SK_MAX_SURFACES 16

// 影を落とすカプセルの最大数（点光源と同じ定数バッファに入れる）
#define SK_MAX_SHADOW_CAPSULES 16
// HLSL 用：数字から register(b4) の "b4" を作る
#ifndef __cplusplus
#define SK_B_IMPL(n) b##n
#define SK_B(n) SK_B_IMPL(n)
#define SK_T_IMPL(n) t##n
#define SK_T(n) SK_T_IMPL(n)
#endif

#endif