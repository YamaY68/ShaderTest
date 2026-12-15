#pragma once
#include "Types.h"

namespace sk
{
	// 影（平行光源のシャドウマップ）の設定
	struct ShadowSettings
	{
		bool enabled = true;                    // オン・オフ
		Float3 center = { 0.0f, 0.0f, 0.0f };   // 影を作る範囲の中心（ワールド）
		float size = 1000.0f;                   // 影を作る範囲の広さ（一辺。小さいほど影がきれいになる）
		float bias = 0.002f;                    // 比べるときに手前にずらす量（縞模様を防ぐ。大きすぎると影が浮く）
		int softness = 1;                       // 境目のぼかし（0：なし、1：3×3、2：5×5。大きいほどやわらかいが重い）
	};
}
