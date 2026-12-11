#pragma once
#include <string>
#include <vector>
#include <memory>
#include "ConstantBuffer.h"

namespace sk
{
	class ShaderCache;

	// ポストエフェクト1つ分（ピクセルシェーダー＋パラメータ＋オン・オフ）
	// シェーダーは前の画像を t0 で読む。パラメータは b7（SK_CB_MATERIAL）
	class PostEffect
	{
	public:

		PostEffect(ShaderCache& shaders, const std::string& psFile);
		~PostEffect(void);

		// 定数バッファを持っているのでコピー禁止
		PostEffect(const PostEffect&) = delete;
		PostEffect& operator=(const PostEffect&) = delete;

		// パラメータ（HLSL の cbuffer と同じ並びの構造体）
		template <typename T>
		void SetParams(const T& params)
		{
			static_assert(sizeof(T) % 16 == 0,
				"パラメータの構造体は16バイトの倍数にしてください");
			SetParamsRaw(&params, sizeof(T));
		}

		// オン・オフ（オフのときは飛ばされる）
		void SetEnabled(bool enabled);
		bool IsEnabled(void) const;

		// srcGraph を読んで、今の描き先に描く（PostEffectChain が呼ぶ）
		void Draw(int srcGraph, int width, int height) const;

	private:

		void SetParamsRaw(const void* data, std::size_t size);

		int ps_;
		bool enabled_;

		std::vector<unsigned char> params_;
		std::unique_ptr<ConstantBufferBase> cb_;
	};
}