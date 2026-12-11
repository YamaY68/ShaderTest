#pragma once
#include <string>
#include <vector>
#include <memory>
#include "PostEffect.h"

namespace sk
{
	class ShaderCache;

	// ポストエフェクトを登録順にかける
	class PostEffectChain
	{
	public:

		explicit PostEffectChain(ShaderCache& shaders);
		~PostEffectChain(void);

		// スクリーンを持っているのでコピー禁止
		PostEffectChain(const PostEffectChain&) = delete;
		PostEffectChain& operator=(const PostEffectChain&) = delete;

		// エフェクトを登録（Chain が所有し参照を返す）。登録順にかかる
		PostEffect& Add(const std::string& psFile);

		// ピンポン用スクリーンを作る（Renderer が呼ぶ）
		bool Init(int width, int height);
		// srcScreen にエフェクトを順にかけて、結果の画像を返す（Renderer が呼ぶ）
		// emissiveScreen はエフェクトから t1（SK_T_EMISSIVE）で読める
		// かけるものがなければ srcScreen をそのまま返す
		// ※描き先が変わるので、呼んだ後に描き先を決め直すこと
		int Execute(int srcScreen, int emissiveScreen);

	private:

		static constexpr int NUM_SCREEN = 2;

		ShaderCache& shaders_;
		std::vector<std::unique_ptr<PostEffect>> effects_;

		int screens_[NUM_SCREEN];   // ピンポン用
		int width_;
		int height_;
	};
}