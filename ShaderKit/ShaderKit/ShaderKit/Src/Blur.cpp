#include <DxLib.h>
#include <ShaderKit/ShaderCache.h>
#include <ShaderKit/ConstantBuffer.h>
#include "Blur.h"
#include "ScreenUtil.h"
#include "../shaders/SlotConfig.h"

namespace sk
{
	namespace
	{
		// BlurPS.hlsl の cbBlur と同じ並び
		struct BlurParams
		{
			float stepX;    // 隣の点までの距離（UV）。横か縦の片方だけ値を入れる
			float stepY;
			float pad[2];   // 16バイトにそろえるため
		};
		static_assert(sizeof(BlurParams) % 16 == 0, "BlurParams は16バイトの倍数にしてください");
	}

	Blur::Blur(ShaderCache& shaders)
		: ps_(shaders.LoadPS("BlurPS.cso")), screens_{ -1, -1 }, width_(0), height_(0)
	{
	}

	Blur::~Blur(void)
	{
		for (int i = 0; i < NUM_SCREEN; i++)
		{
			if (screens_[i] != -1)
			{
				DeleteGraph(screens_[i]);
				screens_[i] = -1;
			}
		}
	}

	bool Blur::Init(int width, int height)
	{
		if (ps_ == -1)
		{
			return false;
		}

		// 縦横半分の大きさでぼかす（計算が約 1/4 になり、同じ間隔でも2倍遠くまでにじむ）
		width_ = (width / 2 > 0) ? width / 2 : 1;
		height_ = (height / 2 > 0) ? height / 2 : 1;
		cb_ = std::make_unique<ConstantBufferBase>(sizeof(BlurParams));

		// 1 を超える光もぼかせるように、小数のスクリーンにする
		for (int i = 0; i < NUM_SCREEN; i++)
		{
			screens_[i] = MakeFloatScreen(width_, height_);
			if (screens_[i] == -1)
			{
				printfDx("[ShaderKit] ぼかし用スクリーンの作成に失敗\n");
				return false;
			}
		}
		return true;
	}

	int Blur::Execute(int srcGraph, float spread)
	{
		float stepX = spread / static_cast<float>(width_);
		float stepY = spread / static_cast<float>(height_);

		// 縮めて読むので、なめらかに混ぜる読み方（バイリニア）にする
		int prevMode = GetDrawMode();
		SetDrawMode(DX_DRAWMODE_BILINEAR);

		// 横にぼかしながら半分に縮める → それを縦にぼかす
		Pass(srcGraph, screens_[0], stepX, 0.0f);
		Pass(screens_[0], screens_[1], 0.0f, stepY);

		SetDrawMode(prevMode);

		return screens_[1];
	}

	void Blur::Pass(int srcGraph, int dstScreen, float stepX, float stepY)
	{
		BlurParams params = { stepX, stepY, { 0.0f, 0.0f } };
		cb_->UploadRaw(&params, sizeof(BlurParams));
		cb_->Bind(ShaderStage::Pixel, SK_CB_MATERIAL);

		SetDrawScreenKeepCamera(dstScreen);
		DrawFullscreenQuad(ps_, srcGraph, width_, height_);
	}
}