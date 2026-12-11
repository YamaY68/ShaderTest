#pragma once

namespace sk
{
	// ブルーム（光るマテリアルの周りに光をにじませる）の設定
	struct BloomSettings
	{
		bool enabled = true;     // オン・オフ
		float strength = 2.0f;   // にじんだ光を足す強さ
	};
}
