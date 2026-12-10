#include <memory>
#include <DxLib.h>
#include <ShaderKit/ShaderKit.h>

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

	// モデル読み込み
	int moon = MV1LoadModel("Data/Model/Moon/Moon.mv1");

	// シェーダー読み込み
	auto shaders = std::make_unique<sk::ShaderCache>("Data/Shader/");
	int vs = shaders->LoadVS("StdModelVS.cso");
	int ps = shaders->LoadPS("LitPS.cso");
	int ps2 = shaders->LoadPS("LitPS.cso");   // 2回目はキャッシュから返るはず

	// カメラ（原点を少し離れた所から見る）
	SetCameraNearFar(1.0f, 10000.0f);
	SetCameraPositionAndTarget_UpVecY(VGet(0.0f, 0.0f, -500.0f), VGet(0.0f, 0.0f, 0.0f));

	while (ProcessMessage() == 0 && CheckHitKey(KEY_INPUT_ESCAPE) == 0)
	{
		ClearDrawScreen();

		MV1DrawModel(moon);

		// ライブラリの関数を呼べているかの確認
		DrawFormatString(10, 10, GetColor(255, 255, 255), "%s", sk::GetVersion());
		DrawFormatString(10, 30, GetColor(255, 255, 255), "VS:%d PS:%d PS2:%d", vs, ps, ps2);

		ScreenFlip();
	}

	MV1DeleteModel(moon);
	shaders.reset();   // DxLib を終了する前にシェーダーを解放する
	DxLib_End();
	return 0;
}