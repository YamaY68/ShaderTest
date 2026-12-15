#include <DxLib.h>
#include <ShaderKit/ShaderKit.h>
#include <cmath>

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

// アニメーションのファイルの中で使う番号（2つ以上入っていたら 1 番。0 番は止まったポーズのため）
int AnimIndexInFile(int animModel)
{
	return (MV1GetAnimNum(animModel) > 1) ? 1 : 0;
}

// 確認用の表示の次のもの（ふつう → 光る量 → ぼかした光 → 法線 → 位置 → 色 → ふつう …）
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
	case sk::DebugView::Emissive: return "光る量";
	case sk::DebugView::Glow:     return "ぼかした光";
	case sk::DebugView::Normal:   return "法線";
	case sk::DebugView::Position: return "位置";
	case sk::DebugView::Albedo:   return "色（光なし）";
	case sk::DebugView::ShadowMap: return "シャドウマップ";
	default:                      return "ふつう";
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

	// 影の範囲：騎士と月が入るくらい（中心は騎士と月の間の床）
	renderer.Shadow().center = { 0.0f, -100.0f, -150.0f };
	renderer.Shadow().size = 1000.0f;

	// ポストエフェクト（登録順にかかる：モノクロ → ビネット。ブルームはその前に自動でかかる）
	sk::PostEffect& monotone = renderer.PostEffects().Add("Monotone.cso");
	sk::PostEffect& vignette = renderer.PostEffects().Add("Vignette.cso");
	vignette.SetParams(VignetteParams{ 0.8f, 0.4f, 0.6f, 0.0f });

	// 最初は両方オフ
	monotone.SetEnabled(false);
	vignette.SetEnabled(false);

	// キーを押した瞬間だけ切り替えるため、前のフレームの状態を持っておく
	bool prevKey1 = false;
	bool prevKey2 = false;

	// モデル読み込み（3つ）
	int moonA = MV1LoadModel("Data/Model/Moon/Moon.mv1");
	int moonB = MV1DuplicateModel(moonA);
	int moonC = MV1DuplicateModel(moonA);
	MV1SetPosition(moonA, VGet(-150.0f, 0.0f, 0.0f));
	MV1SetPosition(moonB, VGet(150.0f, 0.0f, 0.0f));
	MV1SetPosition(moonC, VGet(0.0f, 0.0f, -150.0f));   // 2つの間の手前

	// Player（手前に置く）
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

	// アニメーション（3キーで切り替え）
	const char* ANIM_NAMES[] = { "Idle", "Run", "Victory" };
	const char* ANIM_PATHS[] = {
		"Data/Model/Player/Idle.mv1",
		"Data/Model/Player/Run.mv1",
		"Data/Model/Player/Victory.mv1",
	};
	constexpr int NUM_ANIM = 3;
	int animModels[NUM_ANIM];
	for (int i = 0; i < NUM_ANIM; i++)
	{
		animModels[i] = MV1LoadModel(ANIM_PATHS[i]);
	}
	int animIndex = 0;
	int attachNo = MV1AttachAnim(player, AnimIndexInFile(animModels[animIndex]), animModels[animIndex]);
	float animTime = 0.0f;

	// 4キー：ShaderKit で描くか、DxLib の標準で描くか（形の見比べ用）
	bool useShaderKit = true;
	bool prevKey3 = false;
	bool prevKey4 = false;

	// 剣と盾のフレーム
	// このモデルは、フレームの名前と中身がずれているので、中身から決めた番号を使う（F キーで番号の場所が見られる）
	int swordFrame = 72;
	int shieldFrame = 71;
	// 5キー：盾を隠す（DxLib の非表示が効くかの確認）
	bool showShield = true;
	bool prevKey5 = false;

	// 6キー：確認用の表示を切り替える
	bool prevKey6 = false;

	// 7キー：ブルームのオン・オフ、8・9キー：ブルームの広がり
	bool prevKey7 = false;
	bool prevKey8 = false;
	bool prevKey9 = false;

	// 0キー：法線マップを使うか（見比べ用）
	bool prevKey0 = false;

	// マテリアル（不透明は GBufferPS、半透明は LitPS）
	sk::Material& whiteMat = renderer.CreateMaterial("StdModelVS", "GBufferPS.cso");
	sk::Material& redMat = renderer.CreateMaterial("StdModelVS", "GBufferPS.cso");
	sk::Material& glassMat = renderer.CreateMaterial("StdModelVS", "LitPS.cso",
		sk::RenderPass::Transparent);

	whiteMat.SetPSParams(LitParams{ { 1.0f, 1.0f, 1.0f, 1.0f } });
	redMat.SetPSParams(LitParams{ { 1.0f, 0.5f, 0.5f, 1.0f } });
	glassMat.SetPSParams(LitParams{ { 0.5f, 0.7f, 1.0f, 0.5f } });   // 青っぽく半分透ける
	glassMat.SetBlendMode(DX_BLENDMODE_ALPHA);

	sk::Material& playerMat = renderer.CreateMaterial("StdModelVS", "GBufferPS.cso");
	playerMat.SetPSParams(LitParams{ { 1.0f, 1.0f, 1.0f, 1.0f } });

	// 床用：少し暗い灰色
	sk::Material& floorMat = renderer.CreateMaterial("StdModelVS", "GBufferPS.cso");
	floorMat.SetPSParams(LitParams{ { 0.6f, 0.6f, 0.6f, 1.0f } });
	floorMat.SetCastShadow(false);   // 床は影を受けるだけ（落とす相手がいない）

	// 剣用：水色に光る
	sk::Material& glowMat = renderer.CreateMaterial("StdModelVS", "EmissivePS.cso");
	glowMat.SetPSParams(EmissiveParams{ { 0.5f, 0.9f, 1.0f, 1.0f } });

	// 質感：騎士は金属（光沢あり）、ガラスはつやつや（白・赤の月は標準＝光沢なしのまま）
	sk::Surface metal;
	metal.specular = 0.8f;
	metal.shininess = 32.0f;
	int metalId = renderer.AddSurface(metal);

	sk::Surface glossy;
	glossy.specular = 1.0f;
	glossy.shininess = 96.0f;
	int glossyId = renderer.AddSurface(glossy);

	playerMat.SetSurfaceId(metalId);
	glassMat.SetSurfaceId(glossyId);

	// K キー：騎士の光沢を切り替える（見比べ用）
	bool playerShiny = true;
	bool prevKeyK = false;

	// S キー：影のオン・オフ
	bool prevKeyS = false;

	// P キー：影のぼかしの広さ（0 → 1 → 2 → 0 …）
	bool prevKeyP = false;

	// C キー：騎士の影を「シャドウマップ」と「カプセル」で切り替える（見比べ用）
	bool capsuleShadow = false;
	bool prevKeyC = false;

	// F キー：騎士のフレームの番号を、その場所に表示する（カプセルを作るときに、どの番号がどこかを調べる用）
	bool showFrames = false;
	bool prevKeyF = false;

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

	// V キー：カプセルを線で表示する（番号と半径が体に合っているかを見る用）
	bool showCapsules = false;
	bool prevKeyV = false;

	// 点光源（騎士の周りを回る3つ）
	constexpr int NUM_POINT_LIGHT = 3;
	const sk::Float3 POINT_COLORS[NUM_POINT_LIGHT] = {
		{ 1.0f, 0.5f, 0.1f },   // オレンジ
		{ 0.1f, 0.8f, 1.0f },   // 水色
		{ 1.0f, 0.2f, 0.8f },   // ピンク
	};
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

	// L キー：点光源（と目印）のオン・オフ
	bool showPointLights = true;
	bool prevKeyL = false;

	// カメラ
	VECTOR cameraPos = VGet(0.0f, 0.0f, -500.0f);
	SetCameraNearFar(1.0f, 10000.0f);
	SetCameraPositionAndTarget_UpVecY(cameraPos, VGet(0.0f, 0.0f, 0.0f));

	while (ProcessMessage() == 0 && CheckHitKey(KEY_INPUT_ESCAPE) == 0)
	{
		ClearDrawScreen();

		// 1キー：モノクロ、2キー：ビネット（押した瞬間に切り替え）
		bool key1 = CheckHitKey(KEY_INPUT_1) != 0;
		bool key2 = CheckHitKey(KEY_INPUT_2) != 0;
		if (key1 && !prevKey1)
		{
			monotone.SetEnabled(!monotone.IsEnabled());
		}
		if (key2 && !prevKey2)
		{
			vignette.SetEnabled(!vignette.IsEnabled());
		}
		prevKey1 = key1;
		prevKey2 = key2;

		// 3キー：アニメーションを切り替える
		bool key3 = CheckHitKey(KEY_INPUT_3) != 0;
		if (key3 && !prevKey3)
		{
			MV1DetachAnim(player, attachNo);
			animIndex = (animIndex + 1) % NUM_ANIM;
			attachNo = MV1AttachAnim(player, AnimIndexInFile(animModels[animIndex]), animModels[animIndex]);
			animTime = 0.0f;
		}
		prevKey3 = key3;

		// 4キー：描き方を切り替える
		bool key4 = CheckHitKey(KEY_INPUT_4) != 0;
		if (key4 && !prevKey4)
		{
			useShaderKit = !useShaderKit;
		}
		prevKey4 = key4;

		// 5キー：盾を隠す（DxLib の非表示が効くかの確認）
		bool key5 = CheckHitKey(KEY_INPUT_5) != 0;
		if (key5 && !prevKey5)
		{
			showShield = !showShield;
			MV1SetFrameVisible(player, shieldFrame, showShield ? TRUE : FALSE);
		}
		prevKey5 = key5;

		// 6キー：確認用の表示を切り替える
		bool key6 = CheckHitKey(KEY_INPUT_6) != 0;
		if (key6 && !prevKey6)
		{
			renderer.SetDebugView(NextDebugView(renderer.GetDebugView()));
		}
		prevKey6 = key6;

		// 7キー：ブルームを切り替える
		bool key7 = CheckHitKey(KEY_INPUT_7) != 0;
		if (key7 && !prevKey7)
		{
			renderer.Bloom().enabled = !renderer.Bloom().enabled;
		}
		prevKey7 = key7;

		// 8キー：広がりを小さく、9キー：大きく（0.5 ずつ。0.5～8.0）
		bool key8 = CheckHitKey(KEY_INPUT_8) != 0;
		bool key9 = CheckHitKey(KEY_INPUT_9) != 0;
		float& spread = renderer.Bloom().spread;
		if (key8 && !prevKey8 && spread > 0.5f)
		{
			spread -= 0.5f;
		}
		if (key9 && !prevKey9 && spread < 8.0f)
		{
			spread += 0.5f;
		}
		prevKey8 = key8;
		prevKey9 = key9;

		// 0キー：法線マップを切り替える
		bool key0 = CheckHitKey(KEY_INPUT_0) != 0;
		if (key0 && !prevKey0)
		{
			renderer.SetNormalMapEnabled(!renderer.IsNormalMapEnabled());
		}
		prevKey0 = key0;

		// L キー：点光源を切り替える
		bool keyL = CheckHitKey(KEY_INPUT_L) != 0;
		if (keyL && !prevKeyL)
		{
			showPointLights = !showPointLights;
		}
		prevKeyL = keyL;

		// K キー：騎士の光沢を切り替える（標準＝0番 と 金属 を入れ替える）
		bool keyK = CheckHitKey(KEY_INPUT_K) != 0;
		if (keyK && !prevKeyK)
		{
			playerShiny = !playerShiny;
			playerMat.SetSurfaceId(playerShiny ? metalId : 0);
		}
		prevKeyK = keyK;

		// S キー：影のオン・オフ
		bool keyS = CheckHitKey(KEY_INPUT_S) != 0;
		if (keyS && !prevKeyS)
		{
			renderer.Shadow().enabled = !renderer.Shadow().enabled;
		}
		prevKeyS = keyS;

		// P キー：影のぼかしの広さを切り替える
		bool keyP = CheckHitKey(KEY_INPUT_P) != 0;
		if (keyP && !prevKeyP)
		{
			renderer.Shadow().softness = (renderer.Shadow().softness + 1) % 3;
		}
		prevKeyP = keyP;

		// C キー：騎士の影の付け方を切り替える
		// カプセルのときは、騎士（体と剣）をシャドウマップに写さない（二重の影にしないため）
		bool keyC = CheckHitKey(KEY_INPUT_C) != 0;
		if (keyC && !prevKeyC)
		{
			capsuleShadow = !capsuleShadow;
			playerMat.SetCastShadow(!capsuleShadow);
			glowMat.SetCastShadow(!capsuleShadow);
		}
		prevKeyC = keyC;

		// F キー：フレームの番号の表示を切り替える
		bool keyF = CheckHitKey(KEY_INPUT_F) != 0;
		if (keyF && !prevKeyF)
		{
			showFrames = !showFrames;
		}
		prevKeyF = keyF;

		// V キー：カプセルの線の表示を切り替える
		bool keyV = CheckHitKey(KEY_INPUT_V) != 0;
		if (keyV && !prevKeyV)
		{
			showCapsules = !showCapsules;
		}
		prevKeyV = keyV;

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

		renderer.BeginFrame({ cameraPos.x, cameraPos.y, cameraPos.z });

		// 点光源：騎士の胸の高さで、周りを等間隔に回す（毎フレーム登録する。オフなら登録しない）
		if (showPointLights)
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
		renderer.Submit(moonA, whiteMat);
		renderer.Submit(moonB, redMat);
		renderer.Submit(floorModel, floorMat);

		if (useShaderKit)
		{
			// 体は剣を除いて描き、剣は光るマテリアルで描く
			renderer.SubmitExcluding(player, { swordFrame }, playerMat);
			renderer.Submit(player, swordFrame, glowMat);

			if (capsuleShadow)
			{
				// 骨に沿ったカプセルで体を表す（骨の位置はアニメーションで動くので、毎フレーム作り直す）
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
		}
		else
		{
			MV1DrawModel(player);   // 見比べ用：DxLib の標準の描き方
		}

		renderer.EndFrame();

		// フレームの番号を、その場所に表示する（EndFrame の後なので、絵の上に重ねて描かれる）
		if (showFrames)
		{
			int frameNum = MV1GetFrameNum(player);
			for (int i = 0; i < frameNum; i++)
			{
				// フレームのワールドの位置 → 画面の位置（z が 0～1 の間なら、カメラの前にある）
				VECTOR screen = ConvWorldPosToScreenPos(MV1GetFramePosition(player, i));
				if (screen.z > 0.0f && screen.z < 1.0f)
				{
					DrawCircle(static_cast<int>(screen.x), static_cast<int>(screen.y), 2, GetColor(255, 0, 0), TRUE);
					DrawFormatString(static_cast<int>(screen.x) + 4, static_cast<int>(screen.y) - 8,
						GetColor(255, 255, 255), "%d", i);
				}
			}
		}

		// カプセルを線で表示する（Z バッファを使わないので、体の上に重ねて見える）
		if (showCapsules)
		{
			for (const BoneCapsule& bone : BODY_CAPSULES)
			{
				DrawCapsule3D(MV1GetFramePosition(player, bone.frameA), MV1GetFramePosition(player, bone.frameB),
					bone.radius, 8, GetColor(0, 255, 0), GetColor(0, 0, 0), FALSE);
			}
		}

		DrawFormatString(10, 10, GetColor(255, 255, 255), "%s", sk::GetVersion());
		DrawFormatString(10, 30, GetColor(255, 255, 0), "[1] モノクロ：%s  [2] ビネット：%s",
			monotone.IsEnabled() ? "ON" : "OFF",
			vignette.IsEnabled() ? "ON" : "OFF");
		DrawFormatString(10, 50, GetColor(255, 255, 0), "[3] アニメ：%s  [4] 描き方：%s",
			ANIM_NAMES[animIndex],
			useShaderKit ? "ShaderKit" : "DxLib標準");
		DrawFormatString(10, 70, GetColor(255, 255, 0), "[5] 盾：%s  [6] 表示：%s",
			showShield ? "表示" : "非表示", DebugViewName(renderer.GetDebugView()));
		DrawFormatString(10, 90, GetColor(255, 255, 0), "[7] ブルーム：%s  [8][9] 広がり：%.1f",
			renderer.Bloom().enabled ? "ON" : "OFF", renderer.Bloom().spread);
		DrawFormatString(10, 110, GetColor(255, 255, 0), "[0] 法線マップ：%s  [L] 点光源：%s",
			renderer.IsNormalMapEnabled() ? "ON" : "OFF",
			showPointLights ? "ON" : "OFF");
		DrawFormatString(10, 130, GetColor(255, 255, 0), "[K] 騎士の光沢：%s  [S] 影：%s",
			playerShiny ? "ON" : "OFF",
			renderer.Shadow().enabled ? "ON" : "OFF");
		DrawFormatString(10, 150, GetColor(255, 255, 0), "[P] 影のぼかし：%d  [C] 騎士の影：%s",
			renderer.Shadow().softness,
			capsuleShadow ? "カプセル" : "シャドウマップ");
		DrawFormatString(10, 170, GetColor(255, 255, 0), "[F] フレームの番号：%s  [V] カプセルの線：%s",
			showFrames ? "ON" : "OFF",
			showCapsules ? "ON" : "OFF");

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