#include <cmath>
#include <DxLib.h>
#include <ShaderKit/Renderer.h>
#include <ShaderKit/ShaderCache.h>
#include <ShaderKit/ConstantBuffer.h>
#include <ShaderKit/PostEffectChain.h>
#include <ShaderKit/PostEffect.h>
#include "RenderQueue.h"
#include "ScreenUtil.h"
#include "../shaders/SlotConfig.h"
#include "Blur.h"

namespace sk
{
	namespace
	{
		// シェーダーの書き先の番号（G-Buffer。0番はシーン用スクリーン）
		constexpr int RT_EMISSIVE = 1;   // 光る量
		constexpr int RT_NORMAL = 2;     // 法線（長さ：0 なら光を当てない、それ以外は質感の番号 + 1。w はいつも 1）
		constexpr int RT_POSITION = 3;   // 位置

		// Frame.hlsli の cbFrame と同じ並び
		struct FrameData
		{
			Float4 cameraPos;    // xyz：カメラ位置
			Float4 lightDir;     // xyz：光が進む方向
			Float4 lightColor;   // rgb：平行光源の色
			Float4 ambient;      // rgb：環境光の色
			Float4 options;      // x：法線マップを使うか（1：使う 0：使わない）
			Float4 fogColor;     // rgb：フォグの色、a：使うか（1：使う）
			Float4 fogParams;    // x：かかり始める距離、y：一番濃くなる距離、z：距離の一番濃い割合、w：高さの上端
			Float4 fogParams2;   // x：高さの幅（0：使わない）、y：高さの一番濃い割合
		};
		static_assert(sizeof(FrameData) % 16 == 0, "FrameData は16バイトの倍数にしてください");

		// PointLights.hlsli の cbLights と同じ並び
		struct LightsData
		{
			Float4 info;                                    // x：点光源の数、y：カプセルの数
			Float4 posRange[SK_MAX_POINT_LIGHTS];           // xyz：位置、w：届く範囲
			Float4 color[SK_MAX_POINT_LIGHTS];              // rgb：色 × 強さ、w：カプセルの影を落とすか（1：落とす）
			Float4 capsuleA[SK_MAX_SHADOW_CAPSULES];        // xyz：片方の端、w：半径
			Float4 capsuleB[SK_MAX_SHADOW_CAPSULES];        // xyz：もう片方の端
		};
		static_assert(sizeof(LightsData) % 16 == 0, "LightsData は16バイトの倍数にしてください");

		// Surface.hlsli の cbSurfaces と同じ並び
		struct SurfacesData
		{
			Float4 params[SK_MAX_SURFACES];   // x：光沢の強さ、y：光沢の鋭さ、zw：予備
		};
		static_assert(sizeof(SurfacesData) % 16 == 0, "SurfacesData は16バイトの倍数にしてください");

		// Shadow.hlsli の cbShadow と同じ並び
		struct ShadowData
		{
			Float4 lightViewProj[4];   // 光のカメラ（ビュー × 射影）。DxLib の行列の1行ずつ
			Float4 params;             // x：影を使うか、y：ずらす量、z：シャドウマップの大きさ
			Float4 params2;            // x：法線の向きに浮かせる量、y：ぼかしの広さ
		};
		static_assert(sizeof(ShadowData) % 16 == 0, "ShadowData は16バイトの倍数にしてください");

		// EmissiveAdd.hlsl の cbEmissiveAdd と同じ並び
		struct EmissiveAddParams
		{
			float strength;   // 足す強さ
			float pad[3];     // 16バイトにそろえるため
		};
		static_assert(sizeof(EmissiveAddParams) % 16 == 0, "EmissiveAddParams は16バイトの倍数にしてください");

		// DebugViewPS.hlsl の cbDebugView と同じ並び
		struct DebugViewParams
		{
			float scale;       // 掛ける値
			float offset;      // 足す値
			float normalize;   // 1 なら、先に長さを 1 にする（法線用）
			float pad;         // 16バイトにそろえるため
		};
		static_assert(sizeof(DebugViewParams) % 16 == 0, "DebugViewParams は16バイトの倍数にしてください");
	}

	Renderer::Renderer(void)
		: initialized_(false), normalMapEnabled_(true), cameraPos_{ 0.0f, 0.0f, 0.0f },
		warnedTooManyLights_(false), warnedTooManyCapsules_(false),
		sceneScreen_(-1), emissiveScreen_(-1), normalScreen_(-1), positionScreen_(-1), shadowMap_(-1),
		litScreen_(-1), bloomScreen_(-1), copyPS_(-1), shadowPS_(-1), debugView_(DebugView::None)
	{
		for (Float4& row : lightViewProj_)
		{
			row = { 0.0f, 0.0f, 0.0f, 0.0f };
		}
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
		lightsCB_ = std::make_unique<ConstantBufferBase>(sizeof(LightsData));
		surfacesCB_ = std::make_unique<ConstantBufferBase>(sizeof(SurfacesData));
		shadowCB_ = std::make_unique<ConstantBufferBase>(sizeof(ShadowData));
		surfaces_.clear();
		surfaces_.push_back(Surface{});   // 0番：標準（光沢なし）
		queue_ = std::make_unique<RenderQueue>();

		// ---- G-Buffer ----

		// シーンを描くスクリーン（0番の書き先。光を当てる前の色）
		sceneScreen_ = MakeScreen(desc_.screenWidth, desc_.screenHeight, FALSE);
		if (sceneScreen_ == -1)
		{
			printfDx("[ShaderKit] シーン用スクリーンの作成に失敗\n");
			Shutdown();   // ここまでに作ったものを消す
			return false;
		}

		// 光る量を書くスクリーン（強さが 1 を超えてもよいように 16bit の小数にする）
		emissiveScreen_ = MakeFloatScreen(desc_.screenWidth, desc_.screenHeight, 16);
		if (emissiveScreen_ == -1)
		{
			printfDx("[ShaderKit] 光る量のスクリーンの作成に失敗\n");
			Shutdown();
			return false;
		}

		// 法線（16bit）と位置（32bit。座標が大きくても細かさが足りるように）のスクリーン
		normalScreen_ = MakeFloatScreen(desc_.screenWidth, desc_.screenHeight, 16);
		positionScreen_ = MakeFloatScreen(desc_.screenWidth, desc_.screenHeight, 32);
		if (normalScreen_ == -1 || positionScreen_ == -1)
		{
			printfDx("[ShaderKit] G-Buffer 用スクリーンの作成に失敗\n");
			Shutdown();
			return false;
		}

		// シャドウマップ（光から一番近い物までの距離。細かさが要るので 32bit、数は1つなので1チャンネル）
		shadowMap_ = MakeFloatScreen(desc_.shadowMapSize, desc_.shadowMapSize, 32, 1);
		if (shadowMap_ == -1)
		{
			printfDx("[ShaderKit] シャドウマップの作成に失敗\n");
			Shutdown();
			return false;
		}

		// ---- 光を当てた結果と、ブルームの結果 ----

		// 光を当てた結果を書くスクリーン
		litScreen_ = MakeScreen(desc_.screenWidth, desc_.screenHeight, FALSE);
		if (litScreen_ == -1)
		{
			printfDx("[ShaderKit] ライティング用スクリーンの作成に失敗\n");
			Shutdown();
			return false;
		}

		// 光を足した結果を書くスクリーン（最後に写す色なので、ふつうのスクリーン）
		bloomScreen_ = MakeScreen(desc_.screenWidth, desc_.screenHeight, FALSE);
		if (bloomScreen_ == -1)
		{
			printfDx("[ShaderKit] ブルーム用スクリーンの作成に失敗\n");
			Shutdown();
			return false;
		}

		// ---- シェーダーと、中で使う処理 ----

		// シーンを画面に写すときのシェーダー
		copyPS_ = shaders_->LoadPS("CopyPS.cso");
		if (copyPS_ == -1)
		{
			Shutdown();
			return false;
		}

		// シャドウマップに距離を書くシェーダー
		shadowPS_ = shaders_->LoadPS("ShadowDepthPS.cso");
		if (shadowPS_ == -1)
		{
			Shutdown();
			return false;
		}

		// ライティングパス（G-Buffer を読んで光を当てる）
		lightingEffect_ = std::make_unique<PostEffect>(*shaders_, "LightingPS.cso");

		// 光る量をぼかすもの（ブルーム用）
		blur_ = std::make_unique<Blur>(*shaders_);
		if (!blur_->Init(desc_.screenWidth, desc_.screenHeight))
		{
			Shutdown();
			return false;
		}

		// ぼかした光をシーンに足すもの
		bloomAdd_ = std::make_unique<PostEffect>(*shaders_, "EmissiveAdd.cso");

		// 確認用の表示に使うもの（値を色に直して映す）
		debugViewEffect_ = std::make_unique<PostEffect>(*shaders_, "DebugViewPS.cso");

		// ユーザーのポストエフェクト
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

		// 登録された関数を捨てる（ゲーム側の変数を参照していることがあるので、Renderer より先に消えても困らないように）
		afterTransparent_ = nullptr;

		// スクリーン
		int* screens[] = {
			&sceneScreen_, &emissiveScreen_, &normalScreen_, &positionScreen_,
			&litScreen_, &bloomScreen_, &shadowMap_,
		};
		for (int* screen : screens)
		{
			if (*screen != -1)
			{
				DeleteGraph(*screen);
				*screen = -1;
			}
		}

		// スクリーンとシェーダーを使っているものを先に消す
		postEffects_.reset();
		lightingEffect_.reset();
		blur_.reset();
		bloomAdd_.reset();
		debugViewEffect_.reset();

		// 登録を消してから、Material → 定数バッファ → シェーダーの順に解放
		queue_.reset();
		materials_.clear();
		frameCB_.reset();
		pointLights_.clear();
		capsules_.clear();
		shaders_.reset();
		lightsCB_.reset();
		surfacesCB_.reset();
		shadowCB_.reset();
		surfaces_.clear();
		copyPS_ = -1;   // 本体は shaders_ と一緒に解放済み
		shadowPS_ = -1;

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

	BloomSettings& Renderer::Bloom(void)
	{
		return bloom_;
	}

	ShadowSettings& Renderer::Shadow(void)
	{
		return shadow_;
	}

	FogSettings& Renderer::Fog(void)
	{
		return fog_;
	}

	void Renderer::SetNormalMapEnabled(bool enabled)
	{
		normalMapEnabled_ = enabled;
	}

	bool Renderer::IsNormalMapEnabled(void) const
	{
		return normalMapEnabled_;
	}

	PostEffectChain& Renderer::PostEffects(void)
	{
		return *postEffects_;
	}

	void Renderer::SetDebugView(DebugView view)
	{
		debugView_ = view;
	}

	DebugView Renderer::GetDebugView(void) const
	{
		return debugView_;
	}

	void Renderer::BeginFrame(const Float3& cameraPos)
	{
		// G-Buffer の 1～3番を 0 で塗る
		// ・光る量：黒 ＝ 光らない
		// ・法線：長さ 0 ＝ 何も描かれていない（光を当てない）
		// ※ClearDrawScreen は SetBackgroundColor の色で消すので、黒にならないことがある
		FillGraph(emissiveScreen_, 0, 0, 0, 0);
		FillGraph(normalScreen_, 0, 0, 0, 0);
		FillGraph(positionScreen_, 0, 0, 0, 0);

		// 描き先をシーン用スクリーン（0番）にして、背景色で消す
		SetDrawScreenKeepCamera(sceneScreen_);
		ClearDrawScreen();

		// 1～3番の書き先を付ける（1回の描画で4枚に同時に書ける）
		// ※SetDrawScreen の後に付ける
		SetRenderTargetToShader(RT_EMISSIVE, emissiveScreen_);
		SetRenderTargetToShader(RT_NORMAL, normalScreen_);
		SetRenderTargetToShader(RT_POSITION, positionScreen_);

		// カメラとライトを GPU に送る
		cameraPos_ = cameraPos;

		FrameData data;
		data.cameraPos = { cameraPos.x, cameraPos.y, cameraPos.z, 1.0f };
		data.lightDir = { light_.direction.x, light_.direction.y, light_.direction.z, 0.0f };
		data.lightColor = { light_.color.x, light_.color.y, light_.color.z, 1.0f };
		data.ambient = { light_.ambient.x, light_.ambient.y, light_.ambient.z, 1.0f };
		data.options = { normalMapEnabled_ ? 1.0f : 0.0f, 0.0f, 0.0f, 0.0f };
		data.fogColor = { fog_.color.x, fog_.color.y, fog_.color.z, fog_.enabled ? 1.0f : 0.0f };
		data.fogParams = { fog_.start, fog_.end, fog_.maxAmount, fog_.heightTop };
		data.fogParams2 = { fog_.heightRange, fog_.heightAmount, 0.0f, 0.0f };

		frameCB_->UploadRaw(&data, sizeof(FrameData));
		frameCB_->Bind(ShaderStage::Pixel, SK_CB_FRAME);
		frameCB_->Bind(ShaderStage::Vertex, SK_CB_FRAME);
	}

	void Renderer::Submit(int modelHandle, const Material& material, const Float4& instance)
	{
		queue_->Add(modelHandle, -1, material, {}, instance);
	}

	void Renderer::Submit(int modelHandle, int frameIndex, const Material& material, const Float4& instance)
	{
		queue_->Add(modelHandle, frameIndex, material, {}, instance);
	}

	void Renderer::SubmitExcluding(int modelHandle, const std::vector<int>& excludeFrames,
		const Material& material, const Float4& instance)
	{
		queue_->Add(modelHandle, -1, material, excludeFrames, instance);
	}

	void Renderer::SubmitPointLight(const PointLight& light)
	{
		if (static_cast<int>(pointLights_.size()) >= SK_MAX_POINT_LIGHTS)
		{
			// 多すぎる分は無視する（注意は一度だけ）
			if (!warnedTooManyLights_)
			{
				printfDx("[ShaderKit] 点光源が %d 個を超えたので、超えた分は使いません\n", SK_MAX_POINT_LIGHTS);
				warnedTooManyLights_ = true;
			}
			return;
		}
		pointLights_.push_back(light);
	}

	void Renderer::SubmitShadowCapsule(const ShadowCapsule& capsule)
	{
		if (static_cast<int>(capsules_.size()) >= SK_MAX_SHADOW_CAPSULES)
		{
			// 多すぎる分は無視する（注意は一度だけ）
			if (!warnedTooManyCapsules_)
			{
				printfDx("[ShaderKit] 影のカプセルが %d 個を超えたので、超えた分は使いません\n", SK_MAX_SHADOW_CAPSULES);
				warnedTooManyCapsules_ = true;
			}
			return;
		}
		capsules_.push_back(capsule);
	}

	void Renderer::SetAfterTransparent(std::function<void(void)> draw)
	{
		afterTransparent_ = std::move(draw);
	}

	int Renderer::AddSurface(const Surface& surface)
	{
		if (static_cast<int>(surfaces_.size()) >= SK_MAX_SURFACES)
		{
			printfDx("[ShaderKit] 質感が %d 個を超えたので、標準（0番）を使います\n", SK_MAX_SURFACES);
			return 0;
		}
		surfaces_.push_back(surface);
		return static_cast<int>(surfaces_.size()) - 1;
	}

	void Renderer::RenderShadowMap(void)
	{
		// ゲーム側のカメラを覚えておく（後で戻す）
		MATRIX view = GetCameraViewMatrix();
		MATRIX proj = GetCameraProjectionMatrix();

		// G-Buffer の 1～3番を外す（付けたままだと、影用の描画が G-Buffer にも書かれる）
		SetRenderTargetToShader(RT_EMISSIVE, -1);
		SetRenderTargetToShader(RT_NORMAL, -1);
		SetRenderTargetToShader(RT_POSITION, -1);

		// 描き先をシャドウマップにして、深度を消し、「一番遠い（1）」で塗る
		SetDrawScreen(shadowMap_);
		ClearDrawScreen();
		FillGraph(shadowMap_, 255, 255, 255, 255);

		// 光のカメラ：影の範囲の中心を、光の来る方から平行投影で見る
		// （平行光源には位置がないので、中心から光と逆向きに size だけ下がった所に置く）
		VECTOR dir = VNorm(VGet(light_.direction.x, light_.direction.y, light_.direction.z));
		VECTOR center = VGet(shadow_.center.x, shadow_.center.y, shadow_.center.z);
		VECTOR eye = VSub(center, VScale(dir, shadow_.size));
		VECTOR up = (std::fabs(dir.y) > 0.99f) ? VGet(0.0f, 0.0f, 1.0f) : VGet(0.0f, 1.0f, 0.0f);   // 真上・真下から光るときは上の向きを変える

		SetupCamera_Ortho(shadow_.size);
		SetCameraNearFar(1.0f, shadow_.size * 2.0f);
		SetCameraPositionAndTargetAndUpVec(eye, center, up);

		// この光のカメラを覚えておく（ライティングパスで、位置を「シャドウマップのどこか」に直すのに使う）
		MATRIX lightVP = MMult(GetCameraViewMatrix(), GetCameraProjectionMatrix());
		for (int i = 0; i < 4; i++)
		{
			lightViewProj_[i] = { lightVP.m[i][0], lightVP.m[i][1], lightVP.m[i][2], lightVP.m[i][3] };
		}

		// 不透明な物を、影用の PS で描く
		queue_->ExecuteShadow(shadowPS_);

		// 描き先とカメラを戻し、G-Buffer の書き先を付け直す（消さないので、BeginFrame の後に描いた物は残る）
		SetDrawScreen(sceneScreen_);
		SetCameraViewMatrix(view);
		SetupCamera_ProjectionMatrix(proj);
		SetRenderTargetToShader(RT_EMISSIVE, emissiveScreen_);
		SetRenderTargetToShader(RT_NORMAL, normalScreen_);
		SetRenderTargetToShader(RT_POSITION, positionScreen_);
	}

	void Renderer::EndFrame(void)
	{
		// 影：光から見た距離をシャドウマップに書く（G-Buffer に描く前に。確認用に表示するときも書く）
		if (shadow_.enabled || debugView_ == DebugView::ShadowMap)
		{
			RenderShadowMap();
		}

		// 不透明を G-Buffer に描く
		queue_->ExecuteOpaque();

		// 1～3番の書き先を外す（付けたままだと、テクスチャとして読めない）
		SetRenderTargetToShader(RT_EMISSIVE, -1);
		SetRenderTargetToShader(RT_NORMAL, -1);
		SetRenderTargetToShader(RT_POSITION, -1);

		// 点光源の一覧を GPU に送る
		LightsData lights = {};
		int count = static_cast<int>(pointLights_.size());
		int capsuleCount = static_cast<int>(capsules_.size());
		lights.info = { static_cast<float>(count), static_cast<float>(capsuleCount), 0.0f, 0.0f };
		for (int i = 0; i < count; i++)
		{
			const PointLight& p = pointLights_[i];
			lights.posRange[i] = { p.position.x, p.position.y, p.position.z, p.range };
			lights.color[i] = { p.color.x * p.intensity, p.color.y * p.intensity, p.color.z * p.intensity,
				p.castShadow ? 1.0f : 0.0f };
		}

		// 影を落とすカプセル（点光源と同じ定数バッファで送る。新しい番号を増やさないため）
		for (int i = 0; i < capsuleCount; i++)
		{
			const ShadowCapsule& c = capsules_[i];
			lights.capsuleA[i] = { c.a.x, c.a.y, c.a.z, c.radius };
			lights.capsuleB[i] = { c.b.x, c.b.y, c.b.z, 0.0f };
		}
		lightsCB_->UploadRaw(&lights, sizeof(LightsData));
		lightsCB_->Bind(ShaderStage::Pixel, SK_CB_LIGHTS);

		// 質感の表を GPU に送る（ライティングパスと半透明で使う）
		SurfacesData surfaces = {};
		for (int i = 0; i < static_cast<int>(surfaces_.size()); i++)
		{
			surfaces.params[i] = { surfaces_[i].specular, surfaces_[i].shininess, surfaces_[i].fog, 0.0f };
		}
		surfacesCB_->UploadRaw(&surfaces, sizeof(SurfacesData));
		surfacesCB_->Bind(ShaderStage::Pixel, SK_CB_SURFACES);

		// 影の情報を GPU に送る
		ShadowData shadowData = {};
		for (int i = 0; i < 4; i++)
		{
			shadowData.lightViewProj[i] = lightViewProj_[i];
		}
		shadowData.params = { shadow_.enabled ? 1.0f : 0.0f, shadow_.bias,
			static_cast<float>(desc_.shadowMapSize), 0.0f };

		// 縞模様の対策：調べる位置を、法線の向きにシャドウマップ 1.5 ピクセル分浮かせる
		// （1ピクセルが何メートルかは、影の範囲の広さ ÷ シャドウマップの大きさ）
		float texelWorld = shadow_.size / static_cast<float>(desc_.shadowMapSize);
		shadowData.params2 = { texelWorld * 1.5f, static_cast<float>(shadow_.softness), 0.0f, 0.0f };
		shadowCB_->UploadRaw(&shadowData, sizeof(ShadowData));
		shadowCB_->Bind(ShaderStage::Pixel, SK_CB_SHADOW);

		// ライティングパス：G-Buffer を読んで、光を当てた絵を litScreen_ に書く
		SetUseTextureToShader(SK_T_GB_NORMAL, normalScreen_);
		SetUseTextureToShader(SK_T_GB_POSITION, positionScreen_);
		SetUseTextureToShader(SK_T_SHADOW_MAP_2D, shadowMap_);   // 全画面の処理なので 4番（8番以降だと Release で落ちる）
		SetDrawScreenKeepCamera(litScreen_);
		lightingEffect_->Draw(sceneScreen_, desc_.screenWidth, desc_.screenHeight);
		SetUseTextureToShader(SK_T_GB_NORMAL, -1);
		SetUseTextureToShader(SK_T_GB_POSITION, -1);
		SetUseTextureToShader(SK_T_SHADOW_MAP_2D, -1);

		// 半透明：光を当てた絵の上に、その場で光を当てて描く（フォワード）
		// 深度は G-Buffer を描いたシーン用スクリーンのものを借りる（奥の不透明な物と前後を合わせる）
		// ※描き先は litScreen_ のまま
		SetDrawZBuffer(sceneScreen_);

		// 光る量も書き先の 1番に付ける（半透明の物も光る量に書けて、ブルームがかかるように）
		// ※描き先を決めた後に付ける。半透明のシェーダーは 0番（色）と 1番（光る量）の両方を出す決まり
		SetUseTextureToShader(SK_T_SHADOW_MAP, shadowMap_);   // 半透明（モデルの描画）は 8番で受け取る
		SetRenderTargetToShader(RT_EMISSIVE, emissiveScreen_);
		queue_->ExecuteTransparent(cameraPos_);
		SetRenderTargetToShader(RT_EMISSIVE, -1);
		SetUseTextureToShader(SK_T_SHADOW_MAP, -1);   // シャドウマップは半透明でも使うので、ここで外す

		// ゲーム側の描画（Effekseer、デバッグ用の線など）
		// ・描き先は litScreen_ のまま、深度も sceneScreen_ のものを借りたまま（物の後ろでは隠れる）
		// ・光る量の書き先とシャドウマップは外してから呼ぶ（DxLib や Effekseer のシェーダーが何を書くか分からないため）
		if (afterTransparent_)
		{
			afterTransparent_();
		}

		SetDrawZBuffer(DX_SCREEN_BACK);   // 借りるのをやめる（描き先の深度を使う状態に戻す）

		queue_->Clear();
		pointLights_.clear();
		capsules_.clear();

		// 光る量をぼかす（ブルームがオフでも、確認用に表示するときはぼかす）
		int glow = -1;
		if (bloom_.enabled || debugView_ == DebugView::Glow)
		{
			glow = blur_->Execute(emissiveScreen_, bloom_.spread);
		}

		// ブルーム：光を当てた絵に、ぼかした光を足して bloomScreen_ に書く
		int scene = litScreen_;
		if (bloom_.enabled)
		{
			bloomAdd_->SetParams(EmissiveAddParams{ bloom_.strength, { 0.0f, 0.0f, 0.0f } });

			// ぼかした光は半分の大きさなので、なめらかに拡大して読む（バイリニア）
			int prevMode = GetDrawMode();
			SetDrawMode(DX_DRAWMODE_BILINEAR);

			SetUseTextureToShader(SK_T_EMISSIVE, glow);
			SetDrawScreenKeepCamera(bloomScreen_);
			bloomAdd_->Draw(litScreen_, desc_.screenWidth, desc_.screenHeight);
			SetUseTextureToShader(SK_T_EMISSIVE, -1);

			SetDrawMode(prevMode);

			scene = bloomScreen_;
		}

		// ユーザーのポストエフェクトをかける（t1 にはぼかした光を渡す。なければ scene のまま）
		int result = postEffects_->Execute(scene, glow);

		// 確認用の表示なら、写すものを差しかえる
		// 法線と位置は負の値があるので「値 × scale ＋ offset」で色に直して映す
		bool useDebugEffect = false;
		float scale = 1.0f;
		float offset = 0.0f;
		bool normalize = false;

		switch (debugView_)
		{
		case DebugView::Emissive:
			result = emissiveScreen_;
			break;

		case DebugView::Glow:
			result = glow;
			break;

		case DebugView::Normal:
			result = normalScreen_;
			useDebugEffect = true;
			scale = 0.5f;             // -1～1 → 0～1
			offset = 0.5f;
			normalize = true;         // 法線の長さには質感の番号が入っているので、長さ 1 に戻して映す
			break;

		case DebugView::Position:
			result = positionScreen_;
			useDebugEffect = true;
			scale = 1.0f / 1000.0f;   // -500～500 → 0～1
			offset = 0.5f;
			break;

		case DebugView::Albedo:
			result = sceneScreen_;
			break;

		case DebugView::ShadowMap:
			result = shadowMap_;
			useDebugEffect = true;   // 1チャンネルなので赤の濃淡で映る（近いほど暗い）
			break;

		default:
			break;
		}

		// 画面に写す
		SetDrawScreenKeepCamera(DX_SCREEN_BACK);
		if (useDebugEffect)
		{
			debugViewEffect_->SetParams(DebugViewParams{ scale, offset, normalize ? 1.0f : 0.0f, 0.0f });
			debugViewEffect_->Draw(result, desc_.screenWidth, desc_.screenHeight);
		}
		else
		{
			DrawFullscreenQuad(copyPS_, result, desc_.screenWidth, desc_.screenHeight);
		}
	}
}
