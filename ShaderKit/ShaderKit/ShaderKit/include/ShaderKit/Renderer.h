#pragma once
#include <string>
#include <vector>
#include <memory>
#include <functional>
#include "Types.h"
#include "LightSettings.h"
#include "BloomSettings.h"
#include "ShadowSettings.h"
#include "FogSettings.h"
#include "Material.h"
#include "PointLight.h"
#include "ShadowCapsule.h"
#include "Surface.h"
namespace sk
{
	class ShaderCache;
	class ConstantBufferBase;
	class RenderQueue;
	class PostEffectChain;
	class Blur;
	class PostEffect;

	// 初期化の設定
	struct RendererDesc
	{
		int screenWidth = 1280;
		int screenHeight = 720;
		std::string shaderDir = "Data/Shader/";
		int shadowMapSize = 2048;   // シャドウマップの大きさ（一辺のピクセル数）
	};

	// 最後に画面に写すもの（確認用）
	enum class DebugView
	{
		None,       // ふつうの絵（ポストエフェクト後）
		Emissive,   // 光る量の画面
		Glow,       // 光る量をぼかしたもの
		Normal,     // 法線（ワールド）
		Position,   // 位置（ワールド）
		Albedo,     // 色（光を当てる前）
		ShadowMap,  // シャドウマップ（光から一番近い物までの距離）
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

		// vsName は拡張子なし（例 "StdModelVS"）。頂点の形式ごとの VS は自動で選ばれる
		Material& CreateMaterial(const std::string& vsName, const std::string& psFile,
			RenderPass pass = RenderPass::Opaque);

		// ライトの設定（書き換えると次の BeginFrame から反映）
		LightSettings& Light(void);

		// 法線マップを使うか（見比べ用。法線マップを持つモデルだけに効く）
		void SetNormalMapEnabled(bool enabled);
		bool IsNormalMapEnabled(void) const;

		// ブルームの設定（書き換えると次の EndFrame から反映）
		BloomSettings& Bloom(void);

		// 影の設定（書き換えると次の EndFrame から反映）
		ShadowSettings& Shadow(void);

		// フォグの設定（書き換えると次の BeginFrame から反映）
		FogSettings& Fog(void);

		// ポストエフェクトの登録先（登録順にかかる）
		PostEffectChain& PostEffects(void);

		// 確認用：最後に画面に写すものを選ぶ
		void SetDebugView(DebugView view);
		DebugView GetDebugView(void) const;

		// フレームの始まり：G-Buffer を消して描き先にし、カメラとライトを GPU に送る
		// ※カメラの設定は BeginFrame より前にしておくこと
		void BeginFrame(const Float3& cameraPos);

		// 描画の登録（モデル全体）
		// instance：Submit ごとの値（シェーダーで g_instance として読める。Instance.hlsli）
		//           同じマテリアルで、1つずつ違う値の物を描くときに使う（斬撃の進み具合など）
		void Submit(int modelHandle, const Material& material,
			const Float4& instance = { 0.0f, 0.0f, 0.0f, 0.0f });

		// 描画の登録（モデルの一部のフレームだけ）
		void Submit(int modelHandle, int frameIndex, const Material& material,
			const Float4& instance = { 0.0f, 0.0f, 0.0f, 0.0f });

		// 点光源の登録（BeginFrame と EndFrame の間で、毎フレーム登録する）
		// 最大 16 個。それより多い分は無視される
		void SubmitPointLight(const PointLight& light);

		// 影を落とすカプセルの登録（BeginFrame と EndFrame の間で、毎フレーム登録する）
		// 平行光源と、castShadow が true の点光源の影になる。最大 16 個
		void SubmitShadowCapsule(const ShadowCapsule& capsule);

		// 質感の登録（Init の後に呼ぶ）。返った番号を Material::SetSurfaceId で付ける
		// 0番は「標準（光沢なし）」として最初からある。最大 16 個（いっぱいなら 0 を返す）
		int AddSurface(const Surface& surface);

		// 描画の登録（モデル全体から、指定したフレームを除く）
		// 例：体は剣のフレームを除いて描き、剣は別のマテリアルで Submit する
		void SubmitExcluding(int modelHandle, const std::vector<int>& excludeFrames,
			const Material& material, const Float4& instance = { 0.0f, 0.0f, 0.0f, 0.0f });

		// 半透明の直後に呼ぶ関数の登録（Effekseer やデバッグ用の線など、ShaderKit を通さずに描く 3D の物用）
		// ・描き先は光を当てた後の絵。深度はシーンのものを借りているので、物の後ろでは隠れる
		// ・この後にブルームとポストエフェクトがかかる（光る量には書けないので、ブルームの元にはならない）
		// ・一度登録すれば、毎フレーム EndFrame の中で呼ばれる。やめるときは nullptr を渡す
		void SetAfterTransparent(std::function<void(void)> draw);

		// フレームの終わり：登録されたものを描き、光を当て、ブルームとポストエフェクトをかけて画面に写す
		void EndFrame(void);

	private:

		// 光から見たシーンの距離をシャドウマップに書く（EndFrame の最初に呼ぶ）
		void RenderShadowMap(void);

		bool initialized_;
		RendererDesc desc_;
		LightSettings light_;
		BloomSettings bloom_;
		ShadowSettings shadow_;
		FogSettings fog_;
		bool normalMapEnabled_;
		Float3 cameraPos_;

		std::unique_ptr<ShaderCache> shaders_;
		std::unique_ptr<ConstantBufferBase> frameCB_;
		std::unique_ptr<ConstantBufferBase> lightsCB_;   // 点光源の一覧
		std::vector<PointLight> pointLights_;           // このフレームに登録された点光源
		bool warnedTooManyLights_;                      // 「多すぎる」の注意を出したか
		std::vector<ShadowCapsule> capsules_;           // このフレームに登録されたカプセル
		bool warnedTooManyCapsules_;                    // 「多すぎる」の注意を出したか
		std::unique_ptr<ConstantBufferBase> surfacesCB_;   // 質感の表
		std::unique_ptr<ConstantBufferBase> shadowCB_;     // 影（光のカメラの行列など）
		Float4 lightViewProj_[4];                          // シャドウマップを描いたときの光のカメラ（ビュー × 射影）
		std::vector<Surface> surfaces_;                    // 登録された質感（0番は標準）
		std::unique_ptr<RenderQueue> queue_;
		std::vector<std::unique_ptr<Material>> materials_;

		std::unique_ptr<PostEffect> lightingEffect_;    // ライティングパス
		std::unique_ptr<Blur> blur_;                    // 光る量をぼかす（ブルーム用）
		std::unique_ptr<PostEffect> bloomAdd_;          // ぼかした光をシーンに足す
		std::unique_ptr<PostEffect> debugViewEffect_;   // 確認用：値を色に直して映す
		std::unique_ptr<PostEffectChain> postEffects_;  // ユーザーのポストエフェクト

		// G-Buffer（0～3番の書き先）
		int sceneScreen_;      // 0番：光を当てる前の色
		int emissiveScreen_;   // 1番：光る量（16bit 小数）
		int normalScreen_;     // 2番：法線（16bit 小数。長さ：0 なら光を当てない、それ以外は質感の番号 + 1）
		int positionScreen_;   // 3番：位置（32bit 小数）
		int shadowMap_;        // シャドウマップ（光から一番近い物までの距離。32bit 小数・1チャンネル）

		int litScreen_;        // 光を当てた結果
		int bloomScreen_;      // 光を当てた結果に、ぼかした光を足したもの
		int copyPS_;           // 最後に画面に写すときのシェーダー
		int shadowPS_;         // シャドウマップに距離を書くシェーダー
		DebugView debugView_;  // 最後に画面に写すもの
		std::function<void(void)> afterTransparent_;   // 半透明の直後に呼ぶ関数（ゲーム側の描画）
	};
}