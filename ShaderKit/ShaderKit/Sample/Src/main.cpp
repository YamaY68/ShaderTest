#include <DxLib.h>
#include <ShaderKit/ShaderKit.h>
#include <cmath>
#include <cstring>

namespace
{
	// ---- シェーダーに送るパラメータ（HLSL の cbuffer と同じ並び） ----

	// GBufferPS.hlsl・LitPS.hlsl の cbMaterial と同じ並び
	struct LitParams
	{
		FLOAT4 diffColor;    // テクスチャに掛ける色（a：不透明度）
	};

	// Vignette.hlsl の cbVignette と同じ並び
	struct VignetteParams
	{
		float strength;   // 暗くする強さ（0〜1）
		float radius;     // 暗くなり始める距離（中心から角までを 1）
		float softness;   // 暗くなりきるまでの幅
		float pad;        // 16バイトにそろえるため
	};

	// EmissivePS.hlsl の cbMaterial と同じ並び
	struct EmissiveParams
	{
		FLOAT4 emissive;   // rgb：光る色、a：強さ
	};

	// AuraPS.hlsl の cbMaterial と同じ並び
	struct AuraParams
	{
		float time;       // 経過時間（秒）
		float pad[3];     // 16バイトにそろえるため
	};

	// ---- キー入力 ----

	// キーを「押した瞬間」だけ知るためのもの（押しっぱなしでは1回だけ反応する）
	// 毎フレーム最初に Update を1回呼び、そのあと Pressed で調べる
	class KeyInput
	{
	public:

		void Update(void)
		{
			std::memcpy(prev_, now_, sizeof(now_));
			GetHitKeyStateAll(now_);
		}

		// このフレームで押されたか（前のフレームは離していた）
		bool Pressed(int key) const
		{
			return now_[key] != 0 && prev_[key] == 0;
		}

	private:

		char now_[256] = {};
		char prev_[256] = {};
	};

	// ---- 騎士のモデル ----

	// このモデルは、フレームの名前と中身がずれているので、中身から決めた番号を使う（F キーで番号の場所が見られる）
	constexpr int SWORD_FRAME = 72;
	constexpr int SHIELD_FRAME = 71;

	// 騎士の体を表すカプセル（フレームの番号から番号まで、と半径）
	// ※番号は F キーの表示で調べたもの。半径は体より少し細めにする（自分の影で体が黒くならないように）
	struct BoneCapsule
	{
		int frameA;
		int frameB;
		float radius;
	};
	const BoneCapsule BODY_CAPSULES[] = {
		{ 0, 3, 18.0f },    // 胴（腰 → 背骨の上）
		{ 4, 6, 10.0f },    // 首 → 頭
		{ 10, 11, 7.0f },   // 画面右の上腕（肩 → 肘）
		{ 11, 12, 6.0f },   // 画面右の前腕（肘 → 手首）
		{ 35, 36, 7.0f },   // 画面左の上腕
		{ 36, 37, 6.0f },   // 画面左の前腕
		{ 59, 60, 9.0f },   // 画面右の太もも（股 → 膝）
		{ 60, 61, 7.0f },   // 画面右のすね（膝 → 足首）
		{ 64, 65, 9.0f },   // 画面左の太もも
		{ 65, 66, 7.0f },   // 画面左のすね
	};

	// アニメーション（3キーで切り替え）
	constexpr int NUM_ANIM = 3;
	const char* const ANIM_NAMES[NUM_ANIM] = { "Idle", "Run", "Victory" };
	const char* const ANIM_PATHS[NUM_ANIM] = {
		"Data/Model/Player/Idle.mv1",
		"Data/Model/Player/Run.mv1",
		"Data/Model/Player/Victory.mv1",
	};

	// アニメーションのファイルの中で使う番号（2つ以上入っていたら 1 番。0 番は止まったポーズのため）
	int AnimIndexInFile(int animModel)
	{
		return (MV1GetAnimNum(animModel) > 1) ? 1 : 0;
	}

	// 骨に沿ったカプセルで、騎士の体の影を登録する（骨の位置はアニメーションで動くので、毎フレーム作り直す）
	void SubmitBodyCapsules(sk::Renderer& renderer, int player)
	{
		for (const BoneCapsule& bone : BODY_CAPSULES)
		{
			VECTOR a = MV1GetFramePosition(player, bone.frameA);
			VECTOR b = MV1GetFramePosition(player, bone.frameB);

			sk::ShadowCapsule capsule;
			capsule.a = { a.x, a.y, a.z };
			capsule.b = { b.x, b.y, b.z };
			capsule.radius = bone.radius;
			renderer.SubmitShadowCapsule(capsule);
		}
	}

	// ---- 点光源 ----

	// 騎士の周りを回る3つ
	constexpr int NUM_POINT_LIGHT = 3;
	const sk::Float3 POINT_COLORS[NUM_POINT_LIGHT] = {
		{ 1.0f, 0.5f, 0.1f },   // オレンジ
		{ 0.1f, 0.8f, 1.0f },   // 水色
		{ 1.0f, 0.2f, 0.8f },   // ピンク
	};

	// ---- 確認用の表示 ----

	// 確認用の表示の次のもの（ふつう → 光る量 → ぼかした光 → 法線 → 位置 → 色 → シャドウマップ → ふつう …）
	sk::DebugView NextDebugView(sk::DebugView view)
	{
		switch (view)
		{
		case sk::DebugView::None:     return sk::DebugView::Emissive;
		case sk::DebugView::Emissive: return sk::DebugView::Glow;
		case sk::DebugView::Glow:     return sk::DebugView::Normal;
		case sk::DebugView::Normal:   return sk::DebugView::Position;
		case sk::DebugView::Position: return sk::DebugView::Albedo;
		case sk::DebugView::Albedo:   return sk::DebugView::ShadowMap;
		default:                      return sk::DebugView::None;
		}
	}

	// 確認用の表示の名前
	const char* DebugViewName(sk::DebugView view)
	{
		switch (view)
		{
		case sk::DebugView::Emissive:  return "光る量";
		case sk::DebugView::Glow:      return "ぼかした光";
		case sk::DebugView::Normal:    return "法線";
		case sk::DebugView::Position:  return "位置";
		case sk::DebugView::Albedo:    return "色（光なし）";
		case sk::DebugView::ShadowMap: return "シャドウマップ";
		default:                       return "ふつう";
		}
	}

	// フレームの番号を、その場所に表示する（カプセルを作るときに、どの番号がどこかを調べる用）
	void DrawFrameNumbers(int model)
	{
		int frameNum = MV1GetFrameNum(model);
		for (int i = 0; i < frameNum; i++)
		{
			// フレームのワールドの位置 → 画面の位置（z が 0～1 の間なら、カメラの前にある）
			VECTOR screen = ConvWorldPosToScreenPos(MV1GetFramePosition(model, i));
			if (screen.z > 0.0f && screen.z < 1.0f)
			{
				DrawCircle(static_cast<int>(screen.x), static_cast<int>(screen.y), 2, GetColor(255, 0, 0), TRUE);
				DrawFormatString(static_cast<int>(screen.x) + 4, static_cast<int>(screen.y) - 8,
					GetColor(255, 255, 255), "%d", i);
			}
		}
	}

	// 騎士のカプセルを線で表示する（Z バッファを使わないので、体の上に重ねて見える）
	void DrawBodyCapsules(int player)
	{
		for (const BoneCapsule& bone : BODY_CAPSULES)
		{
			DrawCapsule3D(MV1GetFramePosition(player, bone.frameA), MV1GetFramePosition(player, bone.frameB),
				bone.radius, 8, GetColor(0, 255, 0), GetColor(0, 0, 0), FALSE);
		}
	}

	// 床の格子を線で描く（半透明の直後に呼ぶ関数から描くので、物の後ろでは隠れる）
	void DrawFloorGrid(float y)
	{
		constexpr float HALF = 600.0f;       // 格子の広さの半分
		constexpr float STEP = 100.0f;       // 線の間隔
		constexpr float CENTER_Z = -300.0f;  // 床の中心
		const unsigned int color = GetColor(0, 255, 255);

		for (float d = -HALF; d <= HALF; d += STEP)
		{
			DrawLine3D(VGet(d, y, CENTER_Z - HALF), VGet(d, y, CENTER_Z + HALF), color);   // 奥行きの向きの線
			DrawLine3D(VGet(-HALF, y, CENTER_Z + d), VGet(HALF, y, CENTER_Z + d), color);  // 横の向きの線
		}
	}

	// キーで切り替える状態（ShaderKit の設定に入っていないもの）
	struct Toggles
	{
		int animIndex = 0;              // 3キー：アニメーション
		bool useShaderKit = true;       // 4キー：ShaderKit で描くか、DxLib の標準で描くか（形の見比べ用）
		bool showShield = true;         // 5キー：盾を表示するか（DxLib の非表示が効くかの確認）
		bool showPointLights = true;    // L キー：点光源（と目印）
		bool playerShiny = true;        // K キー：騎士の光沢
		bool capsuleShadow = false;     // C キー：騎士の影を「カプセル」にするか（false ならシャドウマップ）
		bool showFrames = false;        // F キー：騎士のフレームの番号
		bool showCapsules = false;      // V キー：騎士のカプセルの線
		bool special = false;           // Q キー：特殊攻撃（剣を赤く光らせ、オーラを出す）
		bool showGrid = false;          // G キー：床の格子（半透明の直後に呼ぶ関数で描く）
		bool unlitMoon = false;         // U キー：白い月を「光を当てず光りもしない」で描く
		int fogMode = 0;                // H キー：フォグ（0：なし 1：距離 2：距離＋高さ）
		bool playerFog = true;          // J キー：騎士がフォグを受けるか
	};

	const char* const FOG_MODE_NAMES[3] = { "なし", "距離", "距離＋高さ" };

	const char* OnOff(bool on)
	{
		return on ? "ON" : "OFF";
	}

	// 左上の説明（キーと、今の状態）
	void DrawHelp(sk::Renderer& renderer, const Toggles& t,
		const sk::PostEffect& monotone, const sk::PostEffect& vignette)
	{
		const unsigned int YELLOW = GetColor(255, 255, 0);

		DrawFormatString(10, 10, GetColor(255, 255, 255), "%s", sk::GetVersion());
		DrawFormatString(10, 30, YELLOW, "[1] モノクロ：%s  [2] ビネット：%s",
			OnOff(monotone.IsEnabled()), OnOff(vignette.IsEnabled()));
		DrawFormatString(10, 50, YELLOW, "[3] アニメ：%s  [4] 描き方：%s",
			ANIM_NAMES[t.animIndex], t.useShaderKit ? "ShaderKit" : "DxLib標準");
		DrawFormatString(10, 70, YELLOW, "[5] 盾：%s  [6] 表示：%s",
			t.showShield ? "表示" : "非表示", DebugViewName(renderer.GetDebugView()));
		DrawFormatString(10, 90, YELLOW, "[7] ブルーム：%s  [8][9] 広がり：%.1f",
			OnOff(renderer.Bloom().enabled), renderer.Bloom().spread);
		DrawFormatString(10, 110, YELLOW, "[0] 法線マップ：%s  [L] 点光源：%s",
			OnOff(renderer.IsNormalMapEnabled()), OnOff(t.showPointLights));
		DrawFormatString(10, 130, YELLOW, "[K] 騎士の光沢：%s  [S] 影：%s",
			OnOff(t.playerShiny), OnOff(renderer.Shadow().enabled));
		DrawFormatString(10, 150, YELLOW, "[P] 影のぼかし：%d  [C] 騎士の影：%s",
			renderer.Shadow().softness, t.capsuleShadow ? "カプセル" : "シャドウマップ");
		DrawFormatString(10, 170, YELLOW, "[F] フレームの番号：%s  [V] カプセルの線：%s",
			OnOff(t.showFrames), OnOff(t.showCapsules));
		DrawFormatString(10, 190, YELLOW, "[Q] 特殊攻撃：%s  [G] 床の格子：%s", OnOff(t.special), OnOff(t.showGrid));
		DrawFormatString(10, 210, YELLOW, "[U] 白い月：%s", t.unlitMoon ? "光を当てない" : "ふつう");
		DrawFormatString(10, 230, YELLOW, "[H] フォグ：%s  [J] 騎士のフォグ：%s",
			FOG_MODE_NAMES[t.fogMode], t.playerFog ? "受ける" : "受けない");
	}
}

int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int)
{
	// ウィンドウ設定
	ChangeWindowMode(TRUE);
	SetGraphMode(1280, 720, 32);
	SetBackgroundColor(64, 96, 128);

	if (DxLib_Init() == -1)
	{
		return -1;
	}

	SetDrawScreen(DX_SCREEN_BACK);

	// 3D の設定
	SetUseZBuffer3D(TRUE);
	SetWriteZBuffer3D(TRUE);

	// ShaderKit の初期化
	sk::Renderer renderer;
	sk::RendererDesc desc;
	desc.screenWidth = 1280;
	desc.screenHeight = 720;
	desc.shaderDir = "Data/Shader/";   // 自分で書いたシェーダー（.cso）を置く場所（ライブラリのシェーダーは .lib に埋め込み済み）
	if (!renderer.Init(desc))
	{
		// printfDx のエラーは ScreenFlip で画面に出るので、見えるようにしてから終わる
		ScreenFlip();
		WaitKey();
		DxLib_End();
		return -1;
	}

	// ライト
	renderer.Light().direction = { 1.0f, -1.0f, 0.0f };   // 左上から右下へ進む光（影がカメラから見える右側に伸びるように）

	// 影の範囲の広さ：騎士と月が入るくらい（中心は、ループの中で毎フレーム騎士の足元に合わせる）
	renderer.Shadow().size = 1000.0f;

	// ポストエフェクト（登録順にかかる：モノクロ → ビネット。ブルームはその前に自動でかかる）
	sk::PostEffect& monotone = renderer.PostEffects().Add("Monotone.cso");
	sk::PostEffect& vignette = renderer.PostEffects().Add("Vignette.cso");
	vignette.SetParams(VignetteParams{ 0.8f, 0.4f, 0.6f, 0.0f });

	// 最初は両方オフ
	monotone.SetEnabled(false);
	vignette.SetEnabled(false);

	// ---- モデル ----

	// 月（3つ）
	int moonA = MV1LoadModel("Data/Model/Moon/Moon.mv1");
	int moonB = MV1DuplicateModel(moonA);
	int moonC = MV1DuplicateModel(moonA);
	MV1SetPosition(moonA, VGet(-150.0f, 0.0f, 0.0f));
	MV1SetPosition(moonB, VGet(150.0f, 0.0f, 0.0f));
	MV1SetPosition(moonC, VGet(0.0f, 0.0f, -150.0f));   // 2つの間の手前

	// 騎士（手前に置く）
	int player = MV1LoadModel("Data/Model/Player/Player.mv1");
	MV1SetPosition(player, VGet(0.0f, -100.0f, -300.0f));

	// 床：月をとても大きくして、てっぺんが騎士の足元（y = -100）に来るように沈める
	// ※縦横で違う拡大をすると法線がおかしくなるので、同じ倍率で大きくする
	int floorModel = MV1DuplicateModel(moonA);
	constexpr float FLOOR_SCALE = 10.0f;
	MV1SetScale(floorModel, VGet(FLOOR_SCALE, FLOOR_SCALE, FLOOR_SCALE));
	MV1SetPosition(floorModel, VGet(0.0f, 0.0f, -300.0f));

	// 高さ 0 に置いたときの、ワールドでのてっぺんの高さを測る（モデルの中のフレームの拡大なども全部かかった値）
	MV1SetupReferenceMesh(floorModel, -1, TRUE);
	float floorTop = MV1GetReferenceMesh(floorModel, -1, TRUE).MaxPosition.y;
	MV1TerminateReferenceMesh(floorModel, -1, TRUE);

	MV1SetPosition(floorModel, VGet(0.0f, -100.0f - floorTop, -300.0f));

	// アニメーション
	Toggles toggles;
	int animModels[NUM_ANIM];
	for (int i = 0; i < NUM_ANIM; i++)
	{
		animModels[i] = MV1LoadModel(ANIM_PATHS[i]);
	}
	int attachNo = MV1AttachAnim(player, AnimIndexInFile(animModels[toggles.animIndex]), animModels[toggles.animIndex]);
	float animTime = 0.0f;

	// ---- マテリアルと質感 ----

	// 月（不透明は GBufferPS、半透明は LitPS）
	sk::Material& whiteMat = renderer.CreateMaterial("StdModelVS", "GBufferPS.cso");
	sk::Material& redMat = renderer.CreateMaterial("StdModelVS", "GBufferPS.cso");
	sk::Material& glassMat = renderer.CreateMaterial("StdModelVS", "LitPS.cso",
		sk::RenderPass::Transparent);

	whiteMat.SetPSParams(LitParams{ { 1.0f, 1.0f, 1.0f, 1.0f } });
	redMat.SetPSParams(LitParams{ { 1.0f, 0.5f, 0.5f, 1.0f } });
	glassMat.SetPSParams(LitParams{ { 0.5f, 0.7f, 1.0f, 0.5f } });   // 青っぽく半分透ける
	glassMat.SetBlendMode(DX_BLENDMODE_ALPHA);

	// 光を当てず光りもしない（スカイドームなど用）。U キーで白い月をこれに切り替えて見比べる
	sk::Material& unlitMat = renderer.CreateMaterial("StdModelVS", "UnlitPS.cso");
	unlitMat.SetPSParams(LitParams{ { 1.0f, 1.0f, 1.0f, 1.0f } });
	unlitMat.SetCastShadow(false);   // スカイドームと同じく、影も落とさない

	// 騎士
	sk::Material& playerMat = renderer.CreateMaterial("StdModelVS", "GBufferPS.cso");
	playerMat.SetPSParams(LitParams{ { 1.0f, 1.0f, 1.0f, 1.0f } });

	// 床用：少し暗い灰色
	sk::Material& floorMat = renderer.CreateMaterial("StdModelVS", "GBufferPS.cso");
	floorMat.SetPSParams(LitParams{ { 0.6f, 0.6f, 0.6f, 1.0f } });
	floorMat.SetCastShadow(false);   // 床は影を受けるだけ（落とす相手がいない）

	// 剣用：水色に光る
	sk::Material& glowMat = renderer.CreateMaterial("StdModelVS", "EmissivePS.cso");
	glowMat.SetPSParams(EmissiveParams{ { 0.5f, 0.9f, 1.0f, 1.0f } });

	// 特殊攻撃中の剣：赤く強く光る（剣のマテリアルを差しかえる）
	sk::Material& specialSwordMat = renderer.CreateMaterial("StdModelVS", "EmissivePS.cso");
	specialSwordMat.SetPSParams(EmissiveParams{ { 1.0f, 0.25f, 0.1f, 3.0f } });

	// 特殊攻撃中のオーラ：剣を一回り太らせて、加算で重ねる（半透明なので影は落とさない）
	// 色と太さは Submit ごとの値で渡す（同じマテリアルで、内側と外側の2枚を重ねるため）
	sk::Material& auraMat = renderer.CreateMaterial("AuraVS", "AuraPS.cso", sk::RenderPass::Transparent);
	auraMat.SetBlendMode(DX_BLENDMODE_ADD);
	float auraTime = 0.0f;

	// 質感：騎士は金属（光沢あり）、ガラスはつやつや（白・赤の月は標準＝光沢なしのまま）
	sk::Surface metal;
	metal.specular = 0.8f;
	metal.shininess = 32.0f;
	int metalId = renderer.AddSurface(metal);

	sk::Surface glossy;
	glossy.specular = 1.0f;
	glossy.shininess = 96.0f;
	int glossyId = renderer.AddSurface(glossy);

	// フォグを受けない質感（J キーで騎士に付ける。光沢あり・なしの2つ）
	sk::Surface metalNoFog = metal;
	metalNoFog.fog = 0.0f;
	int metalNoFogId = renderer.AddSurface(metalNoFog);

	sk::Surface standardNoFog;
	standardNoFog.fog = 0.0f;
	int standardNoFogId = renderer.AddSurface(standardNoFog);

	playerMat.SetSurfaceId(metalId);
	glassMat.SetSurfaceId(glossyId);

	// 騎士の質感を、光沢（K キー）とフォグを受けるか（J キー）から決める
	auto applyPlayerSurface = [&]()
	{
		if (toggles.playerFog) playerMat.SetSurfaceId(toggles.playerShiny ? metalId : 0);
		else                   playerMat.SetSurfaceId(toggles.playerShiny ? metalNoFogId : standardNoFogId);
	};

	// フォグ（H キーで切り替える。最初はなし）
	// 色は暗い赤、距離は奥の床がかすむくらい、高さは床（上面 -100）の近くにたまるくらい
	renderer.Fog().color = { 0.15f, 0.02f, 0.02f };
	renderer.Fog().start = 400.0f;
	renderer.Fog().end = 2000.0f;
	renderer.Fog().maxAmount = 0.9f;
	renderer.Fog().heightTop = -40.0f;
	renderer.Fog().heightRange = 60.0f;
	renderer.Fog().heightAmount = 0.7f;
	const float fogHeightRange = renderer.Fog().heightRange;

	// ---- 点光源 ----

	float lightAngle = 0.0f;

	// 点光源の目印：月をとても小さくして、光源の色で光らせる（ブルームもかかる）
	int lightMarkers[NUM_POINT_LIGHT];
	sk::Material* markerMats[NUM_POINT_LIGHT];
	for (int i = 0; i < NUM_POINT_LIGHT; i++)
	{
		lightMarkers[i] = MV1DuplicateModel(moonA);
		MV1SetScale(lightMarkers[i], VGet(0.05f, 0.05f, 0.05f));

		const sk::Float3& c = POINT_COLORS[i];
		markerMats[i] = &renderer.CreateMaterial("StdModelVS", "EmissivePS.cso");
		markerMats[i]->SetPSParams(EmissiveParams{ { c.x, c.y, c.z, 2.0f } });
		markerMats[i]->SetCastShadow(false);   // 光っている玉なので影を落とさない
	}

	// カメラ
	VECTOR cameraPos = VGet(0.0f, 0.0f, -500.0f);
	SetCameraNearFar(1.0f, 10000.0f);
	SetCameraPositionAndTarget_UpVecY(cameraPos, VGet(0.0f, 0.0f, 0.0f));

	// 半透明の直後に描く物（ShaderKit を通さない 3D の描画。ゲームでは Effekseer もここで描く）
	renderer.SetAfterTransparent([&]()
	{
		if (toggles.showGrid)
		{
			DrawFloorGrid(-99.0f);   // 床の上面（-100）より少し上（床と同じ高さだと、ちらつくため）
		}
	});

	KeyInput keys;

	while (ProcessMessage() == 0 && CheckHitKey(KEY_INPUT_ESCAPE) == 0)
	{
		ClearDrawScreen();

		// ---- キーで切り替える（押した瞬間だけ） ----
		keys.Update();

		// 1キー：モノクロ、2キー：ビネット
		if (keys.Pressed(KEY_INPUT_1))
		{
			monotone.SetEnabled(!monotone.IsEnabled());
		}
		if (keys.Pressed(KEY_INPUT_2))
		{
			vignette.SetEnabled(!vignette.IsEnabled());
		}

		// 3キー：アニメーションを切り替える
		if (keys.Pressed(KEY_INPUT_3))
		{
			MV1DetachAnim(player, attachNo);
			toggles.animIndex = (toggles.animIndex + 1) % NUM_ANIM;
			attachNo = MV1AttachAnim(player, AnimIndexInFile(animModels[toggles.animIndex]), animModels[toggles.animIndex]);
			animTime = 0.0f;
		}

		// 4キー：描き方を切り替える
		if (keys.Pressed(KEY_INPUT_4))
		{
			toggles.useShaderKit = !toggles.useShaderKit;
		}

		// 5キー：盾を隠す（DxLib の非表示が効くかの確認）
		if (keys.Pressed(KEY_INPUT_5))
		{
			toggles.showShield = !toggles.showShield;
			MV1SetFrameVisible(player, SHIELD_FRAME, toggles.showShield ? TRUE : FALSE);
		}

		// 6キー：確認用の表示を切り替える
		if (keys.Pressed(KEY_INPUT_6))
		{
			renderer.SetDebugView(NextDebugView(renderer.GetDebugView()));
		}

		// 7キー：ブルームを切り替える、8キー：広がりを小さく、9キー：大きく（0.5 ずつ。0.5～8.0）
		if (keys.Pressed(KEY_INPUT_7))
		{
			renderer.Bloom().enabled = !renderer.Bloom().enabled;
		}
		float& spread = renderer.Bloom().spread;
		if (keys.Pressed(KEY_INPUT_8) && spread > 0.5f)
		{
			spread -= 0.5f;
		}
		if (keys.Pressed(KEY_INPUT_9) && spread < 8.0f)
		{
			spread += 0.5f;
		}

		// 0キー：法線マップを切り替える
		if (keys.Pressed(KEY_INPUT_0))
		{
			renderer.SetNormalMapEnabled(!renderer.IsNormalMapEnabled());
		}

		// L キー：点光源を切り替える
		if (keys.Pressed(KEY_INPUT_L))
		{
			toggles.showPointLights = !toggles.showPointLights;
		}

		// K キー：騎士の光沢を切り替える（標準＝0番 と 金属 を入れ替える）
		if (keys.Pressed(KEY_INPUT_K))
		{
			toggles.playerShiny = !toggles.playerShiny;
			applyPlayerSurface();
		}

		// H キー：フォグ（なし → 距離 → 距離＋高さ → なし …）
		if (keys.Pressed(KEY_INPUT_H))
		{
			toggles.fogMode = (toggles.fogMode + 1) % 3;
			renderer.Fog().enabled = (toggles.fogMode != 0);
			renderer.Fog().heightRange = (toggles.fogMode == 2) ? fogHeightRange : 0.0f;   // 0 なら高さのフォグは使わない
		}

		// J キー：騎士がフォグを受けるか（受けないと、奥にいても騎士だけくっきり見える）
		if (keys.Pressed(KEY_INPUT_J))
		{
			toggles.playerFog = !toggles.playerFog;
			applyPlayerSurface();
		}

		// S キー：影のオン・オフ、P キー：影のぼかしの広さ（0 → 1 → 2 → 0 …）
		if (keys.Pressed(KEY_INPUT_S))
		{
			renderer.Shadow().enabled = !renderer.Shadow().enabled;
		}
		if (keys.Pressed(KEY_INPUT_P))
		{
			renderer.Shadow().softness = (renderer.Shadow().softness + 1) % 3;
		}

		// C キー：騎士の影の付け方を切り替える
		// カプセルのときは、騎士（体と剣）をシャドウマップに写さない（二重の影にしないため）
		if (keys.Pressed(KEY_INPUT_C))
		{
			toggles.capsuleShadow = !toggles.capsuleShadow;
			playerMat.SetCastShadow(!toggles.capsuleShadow);
			glowMat.SetCastShadow(!toggles.capsuleShadow);
			specialSwordMat.SetCastShadow(!toggles.capsuleShadow);
		}

		// F キー：フレームの番号、V キー：カプセルの線
		if (keys.Pressed(KEY_INPUT_F))
		{
			toggles.showFrames = !toggles.showFrames;
		}
		if (keys.Pressed(KEY_INPUT_V))
		{
			toggles.showCapsules = !toggles.showCapsules;
		}

		// Q キー：特殊攻撃
		if (keys.Pressed(KEY_INPUT_Q))
		{
			toggles.special = !toggles.special;
		}

		// G キー：床の格子
		if (keys.Pressed(KEY_INPUT_G))
		{
			toggles.showGrid = !toggles.showGrid;
		}

		// U キー：白い月を「光を当てず光りもしない」に切り替える
		if (keys.Pressed(KEY_INPUT_U))
		{
			toggles.unlitMoon = !toggles.unlitMoon;
		}

		// ---- 動かす ----

		// アニメーションを進める（最後まで行ったら最初に戻る）
		float totalTime = MV1GetAttachAnimTotalTime(player, attachNo);
		animTime += 0.5f;
		if (totalTime > 0.0f && animTime >= totalTime)
		{
			animTime -= totalTime;
		}
		MV1SetAttachAnimTime(player, attachNo, animTime);

		// 点光源を回す
		lightAngle += 0.02f;

		// オーラの時間を進める（1フレーム 1/60 秒）
		auraTime += 1.0f / 60.0f;

		// 影の範囲の中心を、騎士の足元に合わせる（騎士が歩いて範囲の外に出ても、影が消えないように）
		// ※ゲームでは、プレイヤーやカメラの位置に合わせるのがふつう
		VECTOR feet = MV1GetPosition(player);
		renderer.Shadow().center = { feet.x, feet.y, feet.z };

		// ---- 描く ----

		renderer.BeginFrame({ cameraPos.x, cameraPos.y, cameraPos.z });

		// 点光源：騎士の胸の高さで、周りを等間隔に回す（毎フレーム登録する。オフなら登録しない）
		if (toggles.showPointLights)
		{
			VECTOR center = MV1GetPosition(player);
			for (int i = 0; i < NUM_POINT_LIGHT; i++)
			{
				float a = lightAngle + DX_TWO_PI_F * i / NUM_POINT_LIGHT;
				VECTOR pos = VGet(center.x + cosf(a) * 120.0f, center.y + 100.0f, center.z + sinf(a) * 120.0f);

				sk::PointLight light;
				light.position = { pos.x, pos.y, pos.z };
				light.color = POINT_COLORS[i];
				light.intensity = 1.5f;
				light.range = 250.0f;
				light.castShadow = true;   // カプセルの影を落とす（カプセルが登録されたときだけ効く）
				renderer.SubmitPointLight(light);

				// 目印を光源の場所に置いて描く
				MV1SetPosition(lightMarkers[i], pos);
				renderer.Submit(lightMarkers[i], *markerMats[i]);
			}
		}

		// わざと半透明を先に登録（それでも最後に描かれるはず）
		renderer.Submit(moonC, glassMat);
		renderer.Submit(moonA, toggles.unlitMoon ? unlitMat : whiteMat);
		renderer.Submit(moonB, redMat);
		renderer.Submit(floorModel, floorMat);

		if (toggles.useShaderKit)
		{
			// 体は剣を除いて描き、剣は光るマテリアルで描く
			renderer.SubmitExcluding(player, { SWORD_FRAME }, playerMat);
			renderer.Submit(player, SWORD_FRAME, toggles.special ? specialSwordMat : glowMat);

			if (toggles.special)
			{
				// 脈打つように強さを変える
				float pulse = 0.75f + 0.25f * sinf(auraTime * 4.0f);
				auraMat.SetPSParams(AuraParams{ auraTime, { 0.0f, 0.0f, 0.0f } });

				// 同じマテリアルで2枚重ねる（Submit ごとの値 ＝ rgb：色 × 強さ、w：太らせる量）
				// 剣のフレームだけ描き、オーラを剣のまわりにだけ出す
				renderer.Submit(player, SWORD_FRAME, auraMat, { 1.0f * pulse, 0.5f * pulse, 0.1f * pulse, 1.5f });   // 内側：細く明るいオレンジ
				renderer.Submit(player, SWORD_FRAME, auraMat, { 0.6f * pulse, 0.05f * pulse, 0.05f * pulse, 4.0f }); // 外側：太く暗い赤
			}

			if (toggles.capsuleShadow)
			{
				SubmitBodyCapsules(renderer, player);
			}
		}
		else
		{
			MV1DrawModel(player);   // 見比べ用：DxLib の標準の描き方
		}

		renderer.EndFrame();

		// ---- 絵の上に重ねる（EndFrame の後なので、絵の上に描かれる） ----

		if (toggles.showFrames)
		{
			DrawFrameNumbers(player);
		}
		if (toggles.showCapsules)
		{
			DrawBodyCapsules(player);
		}
		DrawHelp(renderer, toggles, monotone, vignette);

		ScreenFlip();
	}

	for (int i = 0; i < NUM_ANIM; i++)
	{
		MV1DeleteModel(animModels[i]);
	}
	for (int i = 0; i < NUM_POINT_LIGHT; i++)
	{
		MV1DeleteModel(lightMarkers[i]);
	}
	MV1DeleteModel(player);
	MV1DeleteModel(floorModel);
	MV1DeleteModel(moonC);
	MV1DeleteModel(moonB);
	MV1DeleteModel(moonA);

	// DxLib を終了する前に ShaderKit を終了する
	renderer.Shutdown();

	DxLib_End();
	return 0;
}
