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

	// カメラ（原点を少し離れた所から見る）
	SetCameraNearFar(1.0f, 10000.0f);
	SetCameraPositionAndTarget_UpVecY(VGet(0.0f, 0.0f, -500.0f), VGet(0.0f, 0.0f, 0.0f));

	while (ProcessMessage() == 0 && CheckHitKey(KEY_INPUT_ESCAPE) == 0)
	{
		ClearDrawScreen();

		MV1DrawModel(moon);

		// ライブラリの関数を呼べているかの確認
		DrawFormatString(10, 10, GetColor(255, 255, 255), "%s", sk::GetVersion());

		ScreenFlip();
	}

	MV1DeleteModel(moon);
	DxLib_End();
	return 0;
}