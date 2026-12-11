#pragma once

namespace sk
{
	// 描き先を切り替える（SetDrawScreen でリセットされるカメラを保つ）
	// ShaderKit の中で描き先を切り替えるときは、必ずこれを使う
	void SetDrawScreenKeepCamera(int screen);
}