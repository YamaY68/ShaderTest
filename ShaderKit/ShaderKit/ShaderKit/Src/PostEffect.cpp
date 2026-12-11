#include <cstring>
#include <DxLib.h>
#include <ShaderKit/PostEffect.h>
#include <ShaderKit/ShaderCache.h>
#include "ScreenUtil.h"
#include "../shaders/SlotConfig.h"

namespace sk
{
	PostEffect::PostEffect(ShaderCache& shaders, const std::string& psFile)
		: ps_(shaders.LoadPS(psFile)), enabled_(true)
	{
	}

	PostEffect::~PostEffect(void)
	{
	}

	void PostEffect::SetEnabled(bool enabled)
	{
		enabled_ = enabled;
	}

	bool PostEffect::IsEnabled(void) const
	{
		return enabled_;
	}

	void PostEffect::Draw(int srcGraph, int width, int height) const
	{
		// パラメータを送る
		if (cb_)
		{
			cb_->UploadRaw(params_.data(), params_.size());
			cb_->Bind(ShaderStage::Pixel, SK_CB_MATERIAL);
		}

		DrawFullscreenQuad(ps_, srcGraph, width, height);
	}

	void PostEffect::SetParamsRaw(const void* data, std::size_t size)
	{
		// 初めて、またはサイズが変わったときだけ定数バッファを作り直す
		if (!cb_ || params_.size() != size)
		{
			params_.resize(size);
			cb_ = std::make_unique<ConstantBufferBase>(size);
		}
		std::memcpy(params_.data(), data, size);
	}
}