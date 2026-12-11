#pragma once
#include <memory>

namespace sk
{
	class ShaderCache;
	class ConstantBufferBase;

	// 画像を横→縦の順にぼかす（ブルーム用。ShaderKit の中だけで使う）
	class Blur
	{
	public:

		explicit Blur(ShaderCache& shaders);
		~Blur(void);

		// スクリーンを持っているのでコピー禁止
		Blur(const Blur&) = delete;
		Blur& operator=(const Blur&) = delete;

		// ぼかし用のスクリーンを作る
		bool Init(int width, int height);

		// srcGraph をぼかした画像を返す
		// ※描き先が変わるので、呼んだ後に描き先を決め直すこと
		int Execute(int srcGraph);

	private:

		// srcGraph を (stepX, stepY) の向きにぼかして dstScreen に描く
		void Pass(int srcGraph, int dstScreen, float stepX, float stepY);

		static constexpr int NUM_SCREEN = 2;

		int ps_;
		std::unique_ptr<ConstantBufferBase> cb_;

		int screens_[NUM_SCREEN];   // 0：横にぼかした後、1：縦にもぼかした後
		int width_;
		int height_;
	};
}