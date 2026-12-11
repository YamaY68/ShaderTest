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

		// ぼかし用のスクリーンを作る（width, height の縦横半分の大きさ）
		bool Init(int width, int height);

		// srcGraph をぼかした画像を返す（縦横半分の大きさ。読むときに拡大する）
		// spread：混ぜる点の間隔（半分の画面でのピクセル）
		// ※描き先が変わるので、呼んだ後に描き先を決め直すこと
		int Execute(int srcGraph, float spread);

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