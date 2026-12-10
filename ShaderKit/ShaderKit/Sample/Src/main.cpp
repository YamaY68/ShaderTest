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

	// モデル読み込み
	int moon = MV1LoadModel("Data/Model/Moon/Moon.mv1");

	// シェーダー読み込み
	auto shaders = std::make_unique<sk::ShaderCache>("Data/Shader/");
	int vs = shaders->LoadVS("StdModelVS.cso");
	int ps = shaders->LoadPS("LitPS.cso");

	// 定数バッファ
	auto frameCB = std::make_unique<sk::ConstantBuffer<FrameData>>();
	auto litCB = std::make_unique<sk::ConstantBuffer<LitParams>>();

	// カメラ（原点を少し離れた所から見る）
	VECTOR cameraPos = VGet(0.0f, 0.0f, -500.0f);
	SetCameraNearFar(1.0f, 10000.0f);
	SetCameraPositionAndTarget_UpVecY(cameraPos, VGet(0.0f, 0.0f, 0.0f));

	// ライトとマテリアルの値
	frameCB->Data().cameraPos = { cameraPos.x, cameraPos.y, cameraPos.z, 1.0f };
	frameCB->Data().lightDir = { 1.0f, 0.0f, 0.0f, 0.0f };   // 左から右へ進む光	frameCB->Data().lightColor = { 1.0f, 1.0f, 1.0f, 1.0f };
	frameCB->Data().ambient = { 0.2f, 0.2f, 0.2f, 1.0f };
	litCB->Data().diffColor = { 1.0f, 1.0f, 1.0f, 1.0f };

	while (ProcessMessage() == 0 && CheckHitKey(KEY_INPUT_ESCAPE) == 0)
	{
		ClearDrawScreen();

		// 自作シェーダーで描く
		MV1SetUseOrigShader(TRUE);
		SetUseVertexShader(vs);
		SetUsePixelShader(ps);
		frameCB->UploadAndBind(sk::ShaderStage::Pixel, 4);   // SK_CB_FRAME
		litCB->UploadAndBind(sk::ShaderStage::Pixel, 7);     // SK_CB_MATERIAL

		MV1DrawModel(moon);

		// 後始末（次に描くものに影響しないように戻す）
		SetUseVertexShader(-1);
		SetUsePixelShader(-1);
		MV1SetUseOrigShader(FALSE);

		// ライブラリの関数を呼べているかの確認
		DrawFormatString(10, 10, GetColor(255, 255, 255), "%s", sk::GetVersion());

		ScreenFlip();
	}

	MV1DeleteModel(moon);

	// DxLib を終了する前に ShaderKit のものを解放する
	litCB.reset();
	frameCB.reset();
	shaders.reset();

	DxLib_End();
	return 0;
}