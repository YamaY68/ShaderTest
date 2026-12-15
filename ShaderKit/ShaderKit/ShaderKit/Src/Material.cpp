#include <cstring>
#include <DxLib.h>
#include <ShaderKit/Material.h>
#include <ShaderKit/ShaderCache.h>
#include <ShaderKit/Types.h>
#include "../shaders/SlotConfig.h"

namespace sk
{
	namespace
	{
		// 形式ごとの .cso の名前の後ろに付ける文字
		const char* const VS_SUFFIX[] = { "_1F", "_4F", "_8F", "_N1F", "_N4F", "_N8F" };

		// DxLib の頂点の形式 → VS_SUFFIX の何番目か（対応しない形式は -1）
		int VertexTypeToIndex(int vertexType)
		{
			switch (vertexType)
			{
			case DX_MV1_VERTEX_TYPE_1FRAME:      return 0;
			case DX_MV1_VERTEX_TYPE_4FRAME:      return 1;
			case DX_MV1_VERTEX_TYPE_8FRAME:      return 2;
			case DX_MV1_VERTEX_TYPE_NMAP_1FRAME: return 3;
			case DX_MV1_VERTEX_TYPE_NMAP_4FRAME: return 4;
			case DX_MV1_VERTEX_TYPE_NMAP_8FRAME: return 5;
			default:                             return -1;
			}
		}
	}

	Material::Material(ShaderCache& shaders,
		const std::string& vsName, const std::string& psFile,
		RenderPass pass)
		: ps_(shaders.LoadPS(psFile)),
		pass_(pass),
		blendMode_(-1),
		surfaceId_(0),
		surfaceIdCB_(std::make_unique<ConstantBufferBase>(sizeof(Float4) * 2)),
		castShadow_(true)
	{
		static_assert(sizeof(VS_SUFFIX) / sizeof(VS_SUFFIX[0]) == NUM_VERTEX_TYPE,
			"VS_SUFFIX の数と NUM_VERTEX_TYPE をそろえてください");

		// 形式ごとの VS を全部読む（例 StdModelVS_1F.cso）
		for (int i = 0; i < NUM_VERTEX_TYPE; i++)
		{
			vs_[i] = shaders.LoadVS(vsName + VS_SUFFIX[i] + ".cso");
		}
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

	void Material::SetSurfaceId(int id)
	{
		surfaceId_ = id;
	}

	int Material::GetSurfaceId(void) const
	{
		return surfaceId_;
	}

	void Material::SetCastShadow(bool cast)
	{
		castShadow_ = cast;
	}

	bool Material::GetCastShadow(void) const
	{
		return castShadow_;
	}

	RenderPass Material::GetPass(void) const
	{
		return pass_;
	}

	int Material::GetVertexShader(int vertexType) const
	{
		int index = VertexTypeToIndex(vertexType);
		if (index < 0)
		{
			return -1;
		}
		return vs_[index];
	}

	void Material::Apply(const Float4& instance) const
	{
		// 自作シェーダーを使う（VS は形式ごとに RenderQueue がセットする）
		MV1SetUseOrigShader(TRUE);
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

		// 質感の番号と、Submit ごとの値を送る（Instance.hlsli の cbInstance と同じ並び）
		// ・質感の番号：GBufferPS は G-Buffer に書き、LitPS は表を引くのに使う
		// ・頂点シェーダーでも使えるように、両方に付ける
		Float4 data[2] = {
			{ static_cast<float>(surfaceId_), 0.0f, 0.0f, 0.0f },
			instance,
		};
		surfaceIdCB_->UploadRaw(data, sizeof(data));
		surfaceIdCB_->Bind(ShaderStage::Pixel, SK_CB_SURFACE_ID);
		surfaceIdCB_->Bind(ShaderStage::Vertex, SK_CB_SURFACE_ID);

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