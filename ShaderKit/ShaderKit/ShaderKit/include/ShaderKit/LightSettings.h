#pragma once
#include "Types.h"

namespace sk
{
	// シーン全体の明るさ
	struct LightSettings
	{
		Float3 direction = { 0.5f, -1.0f, 0.5f };   // 平行光源が進む方向
		Float3 color = { 1.0f, 1.0f, 1.0f };        // 平行光源の色
		Float3 ambient = { 0.2f, 0.2f, 0.2f };      // 環境光の色
	};
}