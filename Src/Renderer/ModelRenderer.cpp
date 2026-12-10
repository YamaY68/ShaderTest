#include "ModelRenderer.h"
#include"../Manager/SceneManager.h"
#include"../Manager/Camera.h"

ModelRenderer::ModelRenderer(int& modelId, ModelMaterial& modelMaterial) 
	: modelId_(modelId), modelMaterial_(modelMaterial)
{
	InitGlobalConstantBuffer();
}

ModelRenderer::~ModelRenderer(void)
{
}

void ModelRenderer::Draw(void)
{
	// オリジナルシェーダ設定(ON)
	MV1SetUseOrigShader(true);
	
	// シェーダ設定(頂点)
	SetReserveVS();

	// シェーダ設定(ピクセル)
	SetReservePS();

	// テクスチャアドレスタイプの取得
	auto texA = modelMaterial_.GetTextureAddress();
	int texAType = static_cast<int>(texA);

	// テクスチャアドレスタイプを変更
	SetTextureAddressModeUV(texAType, texAType);


	// 描画
	MV1DrawModel(modelId_);

	// テクスチャアドレスタイプを元に戻す
	SetTextureAddressModeUV(DX_TEXADDRESS_CLAMP, DX_TEXADDRESS_CLAMP);

	// 後始末
	//-----------------------------------------

	// テクスチャ解除
	const auto& textures = modelMaterial_.GetTextures();
	size_t size = textures.size();
	if (size == 0)
	{
		// 前回使用分のテクスチャを引き継がないように
		SetUseTextureToShader(0, -1);
	}
	else
	{
		for (const auto& pair : textures)
		{
			SetUseTextureToShader(pair.first, -1);
		}
	}

	// 頂点シェーダ解除
	SetUseVertexShader(-1);
	
	// ピクセルシェーダ解除
	SetUsePixelShader(-1);

	// オリジナルシェーダ設定(OFF)
	MV1SetUseOrigShader(false);
	//-----------------------------------------

}

void ModelRenderer::InitGlobalConstantBuffer(void)
{
	// ピクセルシェーダーにテクスチャを転送
	const auto& textures = modelMaterial_.GetTextures();
	size_t size = textures.size();
	if (size == 0)
	{
		// 前回使用分のテクスチャを引き継がないように
		SetUseTextureToShader(0, -1);
	}
	else
	{
		for (const auto& pair : textures)
		{
			SetUseTextureToShader(pair.first, pair.second);
		}
	}

	cameraConstBuf_ = CreateShaderConstantBuffer(sizeof(FLOAT4));
	FLOAT4* ptr = (FLOAT4*)GetBufferShaderConstantBuffer(cameraConstBuf_);
	auto& camera = SceneManager::GetInstance().GetCamera();
	ptr->x = camera.GetPos().x;
	ptr->y = camera.GetPos().y;
	ptr->z = camera.GetPos().z;
	ptr->w = -1;
	UpdateShaderConstantBuffer(cameraConstBuf_);
	SetShaderConstantBuffer(cameraConstBuf_, DX_SHADERTYPE_PIXEL, CONSTANT_BUF_CAMERA_SLOT_PS);
	SetUsePixelShader(cameraConstBuf_);

	directionLightConstBuf_ = CreateShaderConstantBuffer(sizeof(FLOAT4));
	ptr = (FLOAT4*)GetBufferShaderConstantBuffer(directionLightConstBuf_);
	auto dir = GetLightDirection();
	ptr->x = dir.x;
	ptr->y = dir.y;
	ptr->z = dir.z;
	ptr->w = -1;
	UpdateShaderConstantBuffer(directionLightConstBuf_);
	SetShaderConstantBuffer(directionLightConstBuf_, DX_SHADERTYPE_PIXEL, CONSTANT_BUF_DIRECTIONLIGHT_SLOT_PS);
		SetUsePixelShader(directionLightConstBuf_);

	ambientConstBuf_ = CreateShaderConstantBuffer(sizeof(FLOAT4));
	ptr = (FLOAT4*)GetBufferShaderConstantBuffer(ambientConstBuf_);
	ptr->x = 1.0f;
	ptr->y = 0.0f;
	ptr->z = 0.0f;
	ptr->w = -1;
	UpdateShaderConstantBuffer(ambientConstBuf_);
	SetShaderConstantBuffer(ambientConstBuf_, DX_SHADERTYPE_PIXEL, CONSTANT_BUF_AMBIENT_SLOT_PS);
		SetUsePixelShader(ambientConstBuf_);

}

void ModelRenderer::UpdateGlobalConstantBufferPS(void)
{
	FLOAT4* ptr = (FLOAT4*)GetBufferShaderConstantBuffer(cameraConstBuf_);
	auto& camera = SceneManager::GetInstance().GetCamera();
	ptr->x = camera.GetPos().x;
	ptr->y = camera.GetPos().y;
	ptr->z = camera.GetPos().z;
	ptr->w = -1;
	UpdateShaderConstantBuffer(cameraConstBuf_);
	SetShaderConstantBuffer(cameraConstBuf_, DX_SHADERTYPE_PIXEL, CONSTANT_BUF_CAMERA_SLOT_PS);

	ptr = (FLOAT4*)GetBufferShaderConstantBuffer(directionLightConstBuf_);
	auto dir = GetLightDirection();
	ptr->x = dir.x;
	ptr->y = dir.y;
	ptr->z = dir.z;
	ptr->w = -1;
	UpdateShaderConstantBuffer(directionLightConstBuf_);
	SetShaderConstantBuffer(directionLightConstBuf_, DX_SHADERTYPE_PIXEL, CONSTANT_BUF_DIRECTIONLIGHT_SLOT_PS);

	ptr = (FLOAT4*)GetBufferShaderConstantBuffer(ambientConstBuf_);
	ptr->x = 0.2f;
	ptr->y = 0.2f;
	ptr->z = 0.2f;
	ptr->w = -1;
	UpdateShaderConstantBuffer(ambientConstBuf_);
	SetShaderConstantBuffer(ambientConstBuf_, DX_SHADERTYPE_PIXEL, CONSTANT_BUF_AMBIENT_SLOT_PS);
}

void ModelRenderer::UpdateGlobalConstantBufferVS(void)
{
	auto*cBufs = (FLOAT4*)GetBufferShaderConstantBuffer(modelMaterial_.GetConstBufPS());
	auto s = modelMaterial_.GetConstBufsPS().size();
	for (auto i = 0; i < s; i++)
	{
		if (i != 0)
		{
			cBufs++;
		}
		cBufs->x = modelMaterial_.GetConstBufsPS()[i].x;
		cBufs->y = modelMaterial_.GetConstBufsPS()[i].y;
		cBufs->z = modelMaterial_.GetConstBufsPS()[i].z;
		cBufs->w = modelMaterial_.GetConstBufsPS()[i].w;
	}
	UpdateShaderConstantBuffer(modelMaterial_.GetConstBufPS());
	SetShaderConstantBuffer(modelMaterial_.GetConstBufPS(), DX_SHADERTYPE_PIXEL, ModelRenderer::CONSTANT_BUF_SLOT_BEGIN_PS);
	SetUsePixelShader(modelMaterial_.GetShaderPS());
}

void ModelRenderer::UpdateLocalConstantBufferPS(void)
{
	// ピクセルシェーダーにテクスチャを転送
	const auto& textures = modelMaterial_.GetTextures();
	size_t size = textures.size();
	if (size == 0)
	{
		// 前回使用分のテクスチャを引き継がないように
		SetUseTextureToShader(0, -1);
	}
	else
	{
		for (const auto& pair : textures)
		{
			SetUseTextureToShader(pair.first, pair.second);
		}
	}

	FLOAT4* cBufs = (FLOAT4*)GetBufferShaderConstantBuffer(modelMaterial_.GetConstBufVS());
	auto s = modelMaterial_.GetConstBufsVS().size();
	for (auto i = 0; i < s; i++)
	{
		if (i != 0)
		{
			cBufs++;
		}
		cBufs->x = modelMaterial_.GetConstBufsVS()[i].x;
		cBufs->y = modelMaterial_.GetConstBufsVS()[i].y;
		cBufs->z = modelMaterial_.GetConstBufsVS()[i].z;
		cBufs->w = modelMaterial_.GetConstBufsVS()[i].w;
	}
	UpdateShaderConstantBuffer(modelMaterial_.GetConstBufVS());
	SetShaderConstantBuffer(modelMaterial_.GetConstBufVS(), DX_SHADERTYPE_VERTEX, ModelRenderer::CONSTANT_BUF_SLOT_BEGIN_VS);
	SetUseVertexShader(modelMaterial_.GetShaderVS());
}

void ModelRenderer::UpdateLocalConstantBufferVS(void)
{
}

void ModelRenderer::SetReserveVS(void)
{
#pragma region MyRegion


	// 定数バッファハンドル
	int constBuf = modelMaterial_.GetConstBufVS();

	FLOAT4* constBufsPtr = (FLOAT4*)GetBufferShaderConstantBuffer(constBuf);
	const auto& constBufs = modelMaterial_.GetConstBufsVS();

	size_t size = constBufs.size();
	for (int i = 0; i < size; i++)
	{
		if (i != 0)
		{
			constBufsPtr++;
		}
		constBufsPtr->x = constBufs[i].x;
		constBufsPtr->y = constBufs[i].y;
		constBufsPtr->z = constBufs[i].z;
		constBufsPtr->w = constBufs[i].w;
	}

	// 頂点シェーダー用の定数バッファを更新して書き込んだ内容を反映する
	UpdateShaderConstantBuffer(constBuf);

	// 頂点シェーダー用の定数バッファを定数バッファレジスタにセット
	SetShaderConstantBuffer(
		constBuf, DX_SHADERTYPE_VERTEX, CONSTANT_BUF_SLOT_BEGIN_VS);

	// 頂点シェーダー設定
	SetUseVertexShader(modelMaterial_.GetShaderVS());
#pragma endregion
	UpdateGlobalConstantBufferVS();
	UpdateLocalConstantBufferVS();
}

void ModelRenderer::SetReservePS(void)
{
#pragma region MyRegion


	// ピクセルシェーダーにテクスチャを転送
	const auto& textures = modelMaterial_.GetTextures();
	size_t size = textures.size();
	if (size == 0)
	{
		// 前回使用分のテクスチャを引き継がないように
		SetUseTextureToShader(0, -1);
	}
	else
	{
		for (const auto& pair : textures)
		{
			SetUseTextureToShader(pair.first, pair.second);
		}
	}

	// 定数バッファハンドル
	int constBuf = modelMaterial_.GetConstBufPS();

	FLOAT4* constBufsPtr = (FLOAT4*)GetBufferShaderConstantBuffer(constBuf);
	const auto& constBufs = modelMaterial_.GetConstBufsPS();

	size = constBufs.size();
	for (int i = 0; i < size; i++)
	{
		if (i != 0)
		{
			constBufsPtr++;
		}
		constBufsPtr->x = constBufs[i].x;
		constBufsPtr->y = constBufs[i].y;
		constBufsPtr->z = constBufs[i].z;
		constBufsPtr->w = constBufs[i].w;
	}

	// ピクセルシェーダー用の定数バッファを更新して書き込んだ内容を反映する
	UpdateShaderConstantBuffer(constBuf);

	// ピクセルシェーダー用の定数バッファを定数バッファレジスタにセット
	SetShaderConstantBuffer(
		constBuf, DX_SHADERTYPE_PIXEL, CONSTANT_BUF_SLOT_BEGIN_PS);

	// ピクセルシェーダー設定
	SetUsePixelShader(modelMaterial_.GetShaderPS());
#pragma endregion
	UpdateGlobalConstantBufferPS();
	UpdateLocalConstantBufferPS();
}
