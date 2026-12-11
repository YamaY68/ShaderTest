#include <DxLib.h>
#include <ShaderKit/ShaderKit.h>

// LitPS.hlsl の cbMaterial と同じ並び
struct LitParams
{
	FLOAT4 diffColor;    // テクスチャに掛ける色（a：不透明度）
};

// Vignette.hlsl の cbVignette と同じ並び
struct VignetteParams
{
	float strength;   // 暗くする強さ（0?1）
	float radius;     // 暗くなり始める距離（中心から角までを 1）
	float softness;   // 暗くなりきるまでの幅
	float pad;        // 16バイトにそろえるため
};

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
	desc.shaderDir = "Data/Shader/";
	if (!renderer.Init(desc))
	{
		// printfDx のエラーは ScreenFlip で画面に出るので、見えるようにしてから終わる
		ScreenFlip();
		WaitKey();
		DxLib_End();
		return -1;
	}

	// ライト
	renderer.Light().direction = { 1.0f, 0.0f, 0.0f };   // 左から右へ進む光

	// ポストエフェクト（登録順にかかる：モノクロ → ビネット）
	sk::PostEffect& monotone = renderer.PostEffects().Add("Mootone.cso");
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

	// マテリアル
	sk::Material& whiteMat = renderer.CreateMaterial("StdModelVS.cso", "LitPS.cso");
	sk::Material& redMat = renderer.CreateMaterial("StdModelVS.cso", "LitPS.cso");
	sk::Material& glassMat = renderer.CreateMaterial("StdModelVS.cso", "LitPS.cso",
		sk::RenderPass::Transparent);

	whiteMat.SetPSParams(LitParams{ { 1.0f, 1.0f, 1.0f, 1.0f } });
	redMat.SetPSParams(LitParams{ { 1.0f, 0.5f, 0.5f, 1.0f } });
	glassMat.SetPSParams(LitParams{ { 0.5f, 0.7f, 1.0f, 0.5f } });   // 青っぽく半分透ける
	glassMat.SetBlendMode(DX_BLENDMODE_ALPHA);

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

		renderer.BeginFrame({ cameraPos.x, cameraPos.y, cameraPos.z });
		// わざと半透明を先に登録（それでも最後に描かれるはず）
		renderer.Submit(moonC, glassMat);
		renderer.Submit(moonA, whiteMat);
		renderer.Submit(moonB, redMat);

		renderer.EndFrame();

		DrawFormatString(10, 10, GetColor(255, 255, 255), "%s", sk::GetVersion());
		DrawFormatString(10, 30, GetColor(255, 255, 0), "[1] モノクロ：%s  [2] ビネット：%s",
			monotone.IsEnabled() ? "ON" : "OFF",
			vignette.IsEnabled() ? "ON" : "OFF");
		ScreenFlip();
	}

	MV1DeleteModel(moonC);
	MV1DeleteModel(moonB);
	MV1DeleteModel(moonA);

	// DxLib を終了する前に ShaderKit を終了する
	renderer.Shutdown();

	DxLib_End();
	return 0;
}