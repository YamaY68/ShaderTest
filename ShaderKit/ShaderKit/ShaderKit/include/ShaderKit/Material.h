#pragma once
#include <string>
#include <vector>
#include <map>
#include <memory>
#include "ConstantBuffer.h"
#include "Types.h"

namespace sk
{
	class ShaderCache;

	// どの段階で描くか
	enum class RenderPass
	{
		Opaque,        // 不透明（先に描く）
		Transparent,   // 半透明（後から、奥から順に描く）
	};

	// シェーダー＋パラメータ＋テクスチャ＋描き方
	class Material
	{
	public:

		// vsName：拡張子なしの VS の名前（例 "StdModelVS"）
		//         頂点の形式ごとの .cso（StdModelVS_1F.cso 〜 StdModelVS_N8F.cso）を全部読む
		Material(ShaderCache& shaders,
			const std::string& vsName, const std::string& psFile,
			RenderPass pass = RenderPass::Opaque);
		~Material(void);

		// 定数バッファを持っているのでコピー禁止
		Material(const Material&) = delete;
		Material& operator=(const Material&) = delete;

		// ピクセルシェーダー用パラメータ（HLSL の cbMaterial と同じ並びの構造体）
		template <typename T>
		void SetPSParams(const T& params)
		{
			static_assert(sizeof(T) % 16 == 0,
				"パラメータの構造体は16バイトの倍数にしてください");
			SetParamsRaw(psParams_, psCB_, &params, sizeof(T));
		}

		// 頂点シェーダー用パラメータ
		template <typename T>
		void SetVSParams(const T& params)
		{
			static_assert(sizeof(T) % 16 == 0,
				"パラメータの構造体は16バイトの倍数にしてください");
			SetParamsRaw(vsParams_, vsCB_, &params, sizeof(T));
		}

		// 追加のテクスチャ（slot：register(tN) の N）
		void SetTexture(int slot, int graphHandle);

		// ブレンドモード（DX_BLENDMODE_ADD など。-1 なら変更しない）
		void SetBlendMode(int blendMode);

		// 質感の番号（Renderer::AddSurface が返した番号。0 は標準）
		void SetSurfaceId(int id);
		int GetSurfaceId(void) const;

		// シャドウマップに影を落とすか（最初は true。床や光る目印など、影を落とさない物は false にする）
		// ※カプセルの影（Renderer::SubmitShadowCapsule）とは関係ない
		void SetCastShadow(bool cast);
		bool GetCastShadow(void) const;

		RenderPass GetPass(void) const;

		// 頂点の形式（DxLib の DX_MV1_VERTEX_TYPE_...）に合う VS。なければ -1（RenderQueue が呼ぶ）
		int GetVertexShader(int vertexType) const;

		// 描く前の設定と、描いた後の後始末
		// instance：Submit ごとの値（質感の番号と一緒に b8 で送る）
		void Apply(const Float4& instance = { 0.0f, 0.0f, 0.0f, 0.0f }) const;
		void Unapply(void) const;

	private:

		void SetParamsRaw(std::vector<unsigned char>& bytes,
			std::unique_ptr<ConstantBufferBase>& cb,
			const void* data, std::size_t size);

		static constexpr int NUM_VERTEX_TYPE = 6;
		int vs_[NUM_VERTEX_TYPE];   // 頂点の形式ごとの VS（並びは Material.cpp の VS_SUFFIX と同じ）
		int ps_;
		RenderPass pass_;
		int blendMode_;

		std::vector<unsigned char> vsParams_;
		std::vector<unsigned char> psParams_;
		std::unique_ptr<ConstantBufferBase> vsCB_;
		std::unique_ptr<ConstantBufferBase> psCB_;
		int surfaceId_;                                   // 質感の番号
		std::unique_ptr<ConstantBufferBase> surfaceIdCB_; // 質感の番号と Submit ごとの値を送る（b8）
		bool castShadow_;                                 // シャドウマップに影を落とすか

		std::map<int, int> textures_;   // スロット → 画像ハンドル
	};
}