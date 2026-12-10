#include <DxLib.h>
#include <ShaderKit/Renderer.h>
#include <ShaderKit/ShaderCache.h>
#include <ShaderKit/ConstantBuffer.h>
#include "RenderQueue.h"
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

		// 描き先を切り替える（SetDrawScreen でリセットされるカメラを保つ）
		void SetDrawScreenKeepCamera(int screen)
		{
			MATRIX view = GetCameraViewMatrix();
			MATRIX proj = GetCameraProjectionMatrix();

			SetDrawScreen(screen);

			SetCameraViewMatrix(view);
			SetupCamera_ProjectionMatrix(proj);
		}
	}

	Renderer::Renderer(void)
		: initialized_(false), cameraPos_{ 0.0f, 0.0f, 0.0f }, sceneScreen_(-1)
	{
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
			printfDx("[ShaderKit] シーン用スクリーンの作成に失敗\n");
			return false;
		}

		initialized_ = true;
		return true;
	}

	void Renderer::Shutdown(void)
	{
		if (!initialized_)
		{
			return;
		}

		if (sceneScreen_ != -1)
		{
			DeleteGraph(sceneScreen_);
			sceneScreen_ = -1;
		}

		// 登録を消してから、Material → 定数バッファ → シェーダーの順に解放
		queue_.reset();
		materials_.clear();
		frameCB_.reset();
		shaders_.reset();

		initialized_ = false;
	}

	Material& Renderer::CreateMaterial(const std::string& vsFile, const std::string& psFile,
		RenderPass pass)
	{
		materials_.emplace_back(std::make_unique<Material>(*shaders_, vsFile, psFile, pass));
		return *materials_.back();
	}

	LightSettings& Renderer::Light(void)
	{
		return light_;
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

	void Renderer::EndFrame(void)
	{
		// 登録されたものをシーン用スクリーンに描く
		queue_->Execute(cameraPos_);
		queue_->Clear();

		// 画面に写す（4-2 でここにポストエフェクトを挟む）
		SetDrawScreenKeepCamera(DX_SCREEN_BACK);
		DrawGraph(0, 0, sceneScreen_, FALSE);
	}
}