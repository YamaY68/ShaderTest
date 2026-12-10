#include <memory>
#include <DxLib.h>
#include <ShaderKit/ShaderKit.h>

// Frame.hlsli の cbFrame と同じ並び
struct FrameData
{
	FLOAT4 cameraPos;    // xyz：カメラ位置
	FLOAT4 lightDir;     // xyz：光が進む方向
	FLOAT4 lightColor;   // rgb：平行光源の色
	FLOAT4 ambient;      // rgb：環境光の色
};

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

	// モデル読み込み（2つ並べる）
	int moonA = MV1LoadModel("Data/Model/Moon/Moon.mv1");
	int moonB = MV1DuplicateModel(moonA);
	MV1SetPosition(moonA, VGet(-150.0f, 0.0f, 0.0f));
	MV1SetPosition(moonB, VGet(150.0f, 0.0f, 0.0f));

	// シェーダー
	auto shaders = std::make_unique<sk::ShaderCache>("Data/Shader/");

	// マテリアル（同じシェーダーで色だけ違う）
	auto whiteMat = std::make_unique<sk::Material>(*shaders, "StdModelVS.cso", "LitPS.cso");
	auto redMat = std::make_unique<sk::Material>(*shaders, "StdModelVS.cso", "LitPS.cso");
	whiteMat->SetPSParams(LitParams{ { 1.0f, 1.0f, 1.0f, 1.0f } });
	redMat->SetPSParams(LitParams{ { 1.0f, 0.5f, 0.5f, 1.0f } });

	// フレーム共通の定数（ステップ3で Renderer に移す）
	auto frameCB = std::make_unique<sk::ConstantBuffer<FrameData>>();

	// カメラ
	VECTOR cameraPos = VGet(0.0f, 0.0f, -500.0f);
	SetCameraNearFar(1.0f, 10000.0f);
	SetCameraPositionAndTarget_UpVecY(cameraPos, VGet(0.0f, 0.0f, 0.0f));

	frameCB->Data().cameraPos = { cameraPos.x, cameraPos.y, cameraPos.z, 1.0f };
	frameCB->Data().lightDir = { 1.0f, 0.0f, 0.0f, 0.0f };   // 左から右へ進む光
	frameCB->Data().lightColor = { 1.0f, 1.0f, 1.0f, 1.0f };
	frameCB->Data().ambient = { 0.2f, 0.2f, 0.2f, 1.0f };

	while (ProcessMessage() == 0 && CheckHitKey(KEY_INPUT_ESCAPE) == 0)
	{
		ClearDrawScreen();

		frameCB->UploadAndBind(sk::ShaderStage::Pixel, 4);

		whiteMat->Apply();
		MV1DrawModel(moonA);
		whiteMat->Unapply();

		redMat->Apply();
		MV1DrawModel(moonB);
		redMat->Unapply();

		DrawFormatString(10, 10, GetColor(255, 255, 255), "%s", sk::GetVersion());

		ScreenFlip();
	}

	MV1DeleteModel(moonB);
	MV1DeleteModel(moonA);

	// DxLib を終了する前に ShaderKit のものを解放する
	redMat.reset();
	whiteMat.reset();
	frameCB.reset();
	shaders.reset();

	DxLib_End();
	return 0;
}