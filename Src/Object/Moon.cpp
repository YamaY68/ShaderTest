#include "Moon.h"
#include"../Manager/ResourceManager.h"

namespace {
	const COLOR_F SPECULAR_COLOR = { 0.5f,0.5f,0.5f,1.0f };
	const float SPECULAR_POW = 50.0f;
	const COLOR_F DIFFUSE_COLOR = { 0.5f,0.5f,0.5f,1.0f };
}

Moon::Moon(void)
{
}

Moon::~Moon(void)
{
}

void Moon::Init(void)
{
	//transform_.SetModel(resMng_.Load(ResourceManager::SRC::MOON).handleId_);
	transform_.modelId = MV1LoadModel("Data/Model/Moon/Moon.mv1");
	modelMaterial_ = std::make_unique<ModelMaterial>("StdModelVS.cso", 1, "PhongReflectionPS.cso", 2);
	modelMaterial_->SetConstBufPS(0, { SPECULAR_COLOR.r,SPECULAR_COLOR.g,SPECULAR_COLOR.b,SPECULAR_POW });
	modelMaterial_->SetConstBufPS(1, { DIFFUSE_COLOR.r,DIFFUSE_COLOR.g,DIFFUSE_COLOR.b,DIFFUSE_COLOR.a });
	modelRenderer_ = std::make_unique<ModelRenderer>(transform_.modelId, *modelMaterial_);
	transform_.pos = { 0,0,0 };
}

void Moon::Update(void)
{

}
