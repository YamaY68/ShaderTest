#include <DxLib.h>
#include <ShaderKit/ShaderKit.h>

// LitPS.hlsl の cbMaterial と同じ並び
struct LitParams
{
	FLOAT4 diffColor;    // テクスチャに掛ける色（a：不透明度）
};

int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int)
{
	// ウィンドウ設定
	ChangeWindowMode(TRUE);
	SetGraphMode(1280, 720, 32);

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
	renderer.Init(desc);

	// ライト
	renderer.Light().direction = { 1.0f, 0.0f, 0.0f };   // 左から右へ進む光

	// ポストエフェクト（4-2c の確認用：何もしないエフェクトを2つ）
	sk::PostEffect& testA = renderer.PostEffects().Add("CopyPS.cso");
	sk::PostEffect& testB = renderer.PostEffects().Add("CopyPS.cso");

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
		// 確認用：スペースを押している間は testB をオフ
		testB.SetEnabled(CheckHitKey(KEY_INPUT_SPACE) == 0);
		renderer.BeginFrame({ cameraPos.x, cameraPos.y, cameraPos.z });

		// わざと半透明を先に登録（それでも最後に描かれるはず）
		renderer.Submit(moonC, glassMat);
		renderer.Submit(moonA, whiteMat);
		renderer.Submit(moonB, redMat);

		renderer.EndFrame();

		DrawFormatString(10, 10, GetColor(255, 255, 255), "%s", sk::GetVersion());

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