#include <DxLib.h>
#include <ShaderKit/PostEffectChain.h>
#include <ShaderKit/ShaderCache.h>
#include "ScreenUtil.h"
#include "../shaders/SlotConfig.h"
namespace sk
{
	PostEffectChain::PostEffectChain(ShaderCache& shaders)
		: shaders_(shaders), screens_{ -1, -1 }, width_(0), height_(0)
	{
	}

	PostEffectChain::~PostEffectChain(void)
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

	PostEffect& PostEffectChain::Add(const std::string& psFile)
	{
		effects_.emplace_back(std::make_unique<PostEffect>(shaders_, psFile));
		return *effects_.back();
	}

	bool PostEffectChain::Init(int width, int height)
	{
		width_ = width;
		height_ = height;

		for (int i = 0; i < NUM_SCREEN; i++)
		{
			screens_[i] = MakeScreen(width_, height_, FALSE);
			if (screens_[i] == -1)
			{
				printfDx("[ShaderKit] ポストエフェクト用スクリーンの作成に失敗\n");
				return false;
			}
		}
		return true;
	}

	int PostEffectChain::Execute(int srcScreen, int emissiveScreen)
	{
		// 光る量のスクリーンを t1 にセット（どのエフェクトからも読める）
		SetUseTextureToShader(SK_T_EMISSIVE, emissiveScreen);

		int src = srcScreen;
		int next = 0;   // 次に書き込むスクリーンの番号

		for (const auto& effect : effects_)
		{
			if (!effect->IsEnabled())
			{
				continue;
			}

			// src を読んで screens_[next] に書く
			int dst = screens_[next];
			SetDrawScreenKeepCamera(dst);
			effect->Draw(src, width_, height_);

			// 書いたものを次の入力にして、書き込み先を入れ替える
			src = dst;
			next = 1 - next;
		}

		// 外す（付けたままだと、次のフレームでこのスクリーンに書けない）
		SetUseTextureToShader(SK_T_EMISSIVE, -1);

		return src;
	}
}