#pragma once
#include <DxLib.h>
#include "../Common/Vector2.h"
#include "../Renderer/ModelMaterial.h"

class ModelRenderer
{

public:

	// 頂点シェーダ用オリジナル定数バッファの使用開始スロット
	static constexpr int CONSTANT_BUF_SLOT_BEGIN_VS = 7;
	//ピクセルシェーダー用カメラ用定数バッファのスロット
	static constexpr int CONSTANT_BUF_CAMERA_SLOT_PS = 4;
	//ピクセルシェーダー用ディレクショナルライト用定数バッファスロット
	static constexpr int CONSTANT_BUF_DIRECTIONLIGHT_SLOT_PS = 5;
	//ピクセルシェーダー用環境光用定数バッファスロット
	static constexpr int CONSTANT_BUF_AMBIENT_SLOT_PS = 6;

	// ピクセルシェーダ用オリジナル定数バッファの使用開始スロット
	static constexpr int CONSTANT_BUF_SLOT_BEGIN_PS = 7;

	// コンストラクタ
	ModelRenderer(int& modelId_, ModelMaterial& modelMaterial);

	// デストラクタ
	~ModelRenderer(void);

	// 描画
	void Draw(void);

private:
	void InitGlobalConstantBuffer(void);
	void UpdateGlobalConstantBufferPS(void);
	void UpdateGlobalConstantBufferVS(void);
	void UpdateLocalConstantBufferPS(void);
	void UpdateLocalConstantBufferVS(void);

	// モデルのハンドルID
	int& modelId_;

	// モデルマテリアル
	ModelMaterial& modelMaterial_;

	// シェーダ設定(頂点)
	void SetReserveVS(void);

	// シェーダ設定(ピクセル)
	void SetReservePS(void);

	int cameraConstBuf_=-1;
	int directionLightConstBuf_=-1;
	int ambientConstBuf_ = -1;
};
