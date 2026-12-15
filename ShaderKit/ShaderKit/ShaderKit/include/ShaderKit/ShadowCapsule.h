#pragma once
#include "Types.h"

namespace sk
{
	// 影を落とすカプセル（両端の点と半径）。キャラクターの体を大ざっぱに表して、軽い影を落とす
	// Renderer::SubmitShadowCapsule で毎フレーム登録する
	// ※半径は、体より少し細めにする（体の表面が、自分のカプセルの影で黒くならないように）
	struct ShadowCapsule
	{
		Float3 a = { 0.0f, 0.0f, 0.0f };   // 片方の端（ワールド）
		Float3 b = { 0.0f, 0.0f, 0.0f };   // もう片方の端（ワールド）
		float radius = 10.0f;              // 半径
	};
}