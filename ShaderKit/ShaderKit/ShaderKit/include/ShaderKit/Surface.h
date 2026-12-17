#pragma once

namespace sk
{
	// 質感（光沢など）
	// Renderer::AddSurface で登録して、返ってきた番号を Material::SetSurfaceId で付ける
	struct Surface
	{
		float specular = 0.0f;     // 光沢の強さ（0：光沢なし）
		float shininess = 32.0f;   // 光沢の鋭さ（大きいほど小さく鋭い光になる）
		float fog = 1.0f;          // フォグを受ける割合（0：受けない 1：全部受ける）
	};
}
