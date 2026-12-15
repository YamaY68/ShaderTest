#pragma once
#include "Types.h"

namespace sk
{
	// 点光源（ある場所から周りに広がる光。届く範囲の端で 0 になる）
	struct PointLight
	{
		Float3 position = { 0.0f, 0.0f, 0.0f };   // 位置（ワールド）
		Float3 color = { 1.0f, 1.0f, 1.0f };      // 色
		float intensity = 1.0f;                   // 強さ
		float range = 100.0f;                     // 届く範囲（これより遠くには届かない）
		bool castShadow = false;                  // カプセルの影を落とすか（重くなるので、必要な光だけ true）
	};
}