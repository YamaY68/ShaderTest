#pragma once
#include "Types.h"

namespace sk
{
	// フォグ（遠いほど・低いほど、物の色をフォグの色に近づける）
	// ・不透明で光を当てる物だけにかかる（光を当てない物と半透明にはかからない）
	// ・質感（Surface）の fog で、物ごとに受ける割合を変えられる（キャラは 0 にするなど）
	struct FogSettings
	{
		bool enabled = false;                    // 使うか
		Float3 color = { 0.0f, 0.0f, 0.0f };     // フォグの色
		float start = 500.0f;                    // 距離：かかり始める距離
		float end = 3000.0f;                     // 距離：一番濃くなる距離
		float maxAmount = 1.0f;                  // 距離：一番濃い時の割合（0～1）
		float heightTop = 0.0f;                  // 高さ：これより下でかかる（ワールドの y）
		float heightRange = 0.0f;                // 高さ：heightTop から下へ、一番濃くなるまでの幅（0：高さのフォグは使わない）
		float heightAmount = 0.0f;               // 高さ：一番濃い時の割合（0～1）
	};
}
