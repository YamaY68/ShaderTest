#pragma once
#include <string>
#include <vector>
#include <memory>
#include "Types.h"
#include "LightSettings.h"
#include "Material.h"

namespace sk
{
	class ShaderCache;
	class ConstantBufferBase;

	// 初期化の設定
	struct RendererDesc
	{
		int screenWidth = 1280;
		int screenHeight = 720;
		std::string shaderDir = "Data/Shader/";
	};

	// 描画全体の窓口
	class Renderer
	{
	public:

		Renderer(void);
		~Renderer(void);

		// 中で色々なものを持っているのでコピー禁止
		Renderer(const Renderer&) = delete;
		Renderer& operator=(const Renderer&) = delete;

		// DxLib_Init の後に呼ぶ
		bool Init(const RendererDesc& desc);

		// DxLib_End の前に呼ぶ（持っているものを全部解放する）
		void Shutdown(void);

		// マテリアルを作る（Renderer が持ち続ける）
		Material& CreateMaterial(const std::string& vsFile, const std::string& psFile,
			RenderPass pass = RenderPass::Opaque);

		// ライトの設定（書き換えると次の BeginFrame から反映）
		LightSettings& Light(void);

		// フレームの始まり：カメラとライトを GPU に送る
		void BeginFrame(const Float3& cameraPos);

	private:

		bool initialized_;
		RendererDesc desc_;
		LightSettings light_;

		std::unique_ptr<ShaderCache> shaders_;
		std::unique_ptr<ConstantBufferBase> frameCB_;
		std::vector<std::unique_ptr<Material>> materials_;
	};
}