#include <cstring>
#include <DxLib.h>
#include <ShaderKit/Material.h>
#include <ShaderKit/ShaderCache.h>
#include "../shaders/SlotConfig.h"

namespace sk
{
	Material::Material(ShaderCache& shaders,
		const std::string& vsFile, const std::string& psFile,
		RenderPass pass)
		: vs_(shaders.LoadVS(vsFile)),
		ps_(shaders.LoadPS(psFile)),
		pass_(pass),
		blendMode_(-1)
	{
	}

	Material::~Material(void)
	{
	}

	void Material::SetTexture(int slot, int graphHandle)
	{
		textures_[slot] = graphHandle;
	}

	void Material::SetBlendMode(int blendMode)
	{
		blendMode_ = blendMode;
	}

	RenderPass Material::GetPass(void) const
	{
		return pass_;
	}

	void Material::Apply(void) const
	{
		// 自作シェーダーを使う
		MV1SetUseOrigShader(TRUE);
		SetUseVertexShader(vs_);
		SetUsePixelShader(ps_);

		// パラメータを送る
		if (vsCB_)
		{
			vsCB_->UploadRaw(vsParams_.data(), vsParams_.size());
			vsCB_->Bind(ShaderStage::Vertex, SK_CB_MATERIAL);
		}
		if (psCB_)
		{
			psCB_->UploadRaw(psParams_.data(), psParams_.size());
			psCB_->Bind(ShaderStage::Pixel, SK_CB_MATERIAL);
		}

		// 追加のテクスチャ
		for (const auto& pair : textures_)
		{
			SetUseTextureToShader(pair.first, pair.second);
		}

		// ブレンドモード
		if (blendMode_ != -1)
		{
			SetDrawBlendMode(blendMode_, 255);
		}
	}

	void Material::Unapply(void) const
	{
		if (blendMode_ != -1)
		{
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 255);
		}

		for (const auto& pair : textures_)
		{
			SetUseTextureToShader(pair.first, -1);
		}

		SetUseVertexShader(-1);
		SetUsePixelShader(-1);
		MV1SetUseOrigShader(FALSE);
	}

	void Material::SetParamsRaw(std::vector<unsigned char>& bytes,
		std::unique_ptr<ConstantBufferBase>& cb,
		const void* data, std::size_t size)
	{
		// 初めて、またはサイズが変わったときだけ定数バッファを作り直す
		if (!cb || bytes.size() != size)
		{
			bytes.resize(size);
			cb = std::make_unique<ConstantBufferBase>(size);
		}
		std::memcpy(bytes.data(), data, size);
	}
}