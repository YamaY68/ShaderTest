#include "RimMoon.h"
#include"../Manager/ResourceManager.h"

namespace {
	const COLOR_F DIFFUSE_COLOR = { 0.5f,0.5f,0.5f,1.0f };
}

RimMoon::RimMoon(void)
{
}

RimMoon::~RimMoon(void)
{
}

void RimMoon::Init(void)
{
	//transform_.SetModel(resMng_.Load(ResourceManager::SRC::MOON).handleId_);
	transform_.modelId = MV1LoadModel("Data/Model/Moon/Moon.mv1");
	modelMaterial_ = std::make_unique<ModelMaterial>("StdModelVS.cso", 1, "RimLightPS.cso", 1);
	modelMaterial_->SetConstBufPS(0, { DIFFUSE_COLOR.r,DIFFUSE_COLOR.g,DIFFUSE_COLOR.b,DIFFUSE_COLOR.a });
	modelRenderer_ = std::make_unique<ModelRenderer>(transform_.modelId, *modelMaterial_);
	transform_.pos = { 400,0,0 };
	transform_.Update();
}

void RimMoon::Update(void)
{

}
