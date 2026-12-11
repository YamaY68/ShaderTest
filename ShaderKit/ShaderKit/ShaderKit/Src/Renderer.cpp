#include <DxLib.h>
#include <ShaderKit/Renderer.h>
#include <ShaderKit/ShaderCache.h>
#include <ShaderKit/ConstantBuffer.h>
#include <ShaderKit/PostEffectChain.h>
#include "RenderQueue.h"
#include "ScreenUtil.h"
#include "../shaders/SlotConfig.h"

namespace sk
{
	namespace
	{
		// Frame.hlsli の cbFrame と同じ並び
		struct FrameData
		{
			Float4 cameraPos;    // xyz：カメラ位置
			Float4 lightDir;     // xyz：光が進む方向
			Float4 lightColor;   // rgb：平行光源の色
			Float4 ambient;      // rgb：環境光の色
		};
		static_assert(sizeof(FrameData) % 16 == 0, "FrameData は16バイトの倍数にしてください");
	}

	Renderer::Renderer(void)
		: initialized_(false), cameraPos_{ 0.0f, 0.0f, 0.0f }, sceneScreen_(-1), copyPS_(-1) {
	}

	Renderer::~Renderer(void)
	{
		Shutdown();
	}

	bool Renderer::Init(const RendererDesc& desc)
	{
		if (initialized_)
		{
			return true;
		}

		desc_ = desc;
		shaders_ = std::make_unique<ShaderCache>(desc_.shaderDir);
		frameCB_ = std::make_unique<ConstantBufferBase>(sizeof(FrameData));
		queue_ = std::make_unique<RenderQueue>();

		// シーンを描くスクリーン
		sceneScreen_ = MakeScreen(desc_.screenWidth, desc_.screenHeight, FALSE);
		if (sceneScreen_ == -1)
		{
			printfDx("[ShaderKit] シーン用スクリーンの作成に失敗?n");
			Shutdown();   // ここまでに作ったものを消す
			return false;
		}

		// シーンを画面に写すときのシェーダー
		copyPS_ = shaders_->LoadPS("CopyPS.cso");
		if (copyPS_ == -1)
		{
			Shutdown();
			return false;
		}

		// ポストエフェクト
		postEffects_ = std::make_unique<PostEffectChain>(*shaders_);
		if (!postEffects_->Init(desc_.screenWidth, desc_.screenHeight))
		{
			Shutdown();
			return false;
		}

		initialized_ = true;
		return true;
	}
	void Renderer::Shutdown(void)
	{
		// 作ったものだけ消す（何回呼んでも安全。Init の途中で失敗したときにも呼ぶ）

		if (sceneScreen_ != -1)
		{
			DeleteGraph(sceneScreen_);
			sceneScreen_ = -1;
		}

		// 登録を消してから、Material → 定数バッファ → シェーダーの順に解放
		postEffects_.reset();   // スクリーンとシェーダーを使っているので先に消す
		queue_.reset();
		materials_.clear();
		frameCB_.reset();
		shaders_.reset();
		copyPS_ = -1;   // 本体は shaders_ と一緒に解放済み

		initialized_ = false;
	}

	Material& Renderer::CreateMaterial(const std::string& vsName, const std::string& psFile,
		RenderPass pass)
	{
		materials_.emplace_back(std::make_unique<Material>(*shaders_, vsName, psFile, pass));
		return *materials_.back();
	}

	LightSettings& Renderer::Light(void)
	{
		return light_;
	}

	PostEffectChain& Renderer::PostEffects(void)
	{
		return *postEffects_;
	}

	void Renderer::BeginFrame(const Float3& cameraPos)
	{
		// 描き先をシーン用スクリーンにして消す
		SetDrawScreenKeepCamera(sceneScreen_);
		ClearDrawScreen();

		// カメラとライトを GPU に送る
		cameraPos_ = cameraPos;

		FrameData data;
		data.cameraPos = { cameraPos.x, cameraPos.y, cameraPos.z, 1.0f };
		data.lightDir = { light_.direction.x, light_.direction.y, light_.direction.z, 0.0f };
		data.lightColor = { light_.color.x, light_.color.y, light_.color.z, 1.0f };
		data.ambient = { light_.ambient.x, light_.ambient.y, light_.ambient.z, 1.0f };

		frameCB_->UploadRaw(&data, sizeof(FrameData));
		frameCB_->Bind(ShaderStage::Pixel, SK_CB_FRAME);
		frameCB_->Bind(ShaderStage::Vertex, SK_CB_FRAME);
	}

	void Renderer::Submit(int modelHandle, const Material& material)
	{
		queue_->Add(modelHandle, -1, material);
	}

	void Renderer::Submit(int modelHandle, int frameIndex, const Material& material)
	{
		queue_->Add(modelHandle, frameIndex, material);
	}


	void Renderer::SubmitExcluding(int modelHandle, const std::vector<int>& excludeFrames,
		const Material& material)
	{
		queue_->Add(modelHandle, -1, material, excludeFrames);
	}

	void Renderer::EndFrame(void)
	{
		// 登録されたものをシーン用スクリーンに描く
		queue_->Execute(cameraPos_);
		queue_->Clear();

		// ポストエフェクトをかける（なければ sceneScreen_ のまま）
		int result = postEffects_->Execute(sceneScreen_);

		// 画面に写す
		SetDrawScreenKeepCamera(DX_SCREEN_BACK);
		DrawFullscreenQuad(copyPS_, result, desc_.screenWidth, desc_.screenHeight);
	}
}