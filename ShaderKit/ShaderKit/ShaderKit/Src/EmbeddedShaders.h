#pragma once
#include <string>

namespace sk
{
	// ライブラリに埋め込んだシェーダー（.cso の中身）
	struct EmbeddedShader
	{
		const void* data;   // 見つからなければ nullptr
		int size;
	};

	// 名前（例 "LightingPS.cso"）で探す
	EmbeddedShader FindEmbeddedShader(const std::string& fileName);
}
