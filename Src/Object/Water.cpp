#include "Water.h"

Water::Water(void)
{
}

Water::~Water(void)
{
}

void Water::Init(void)
{
	transform_.modelId = MV1LoadModel("Data/Model/Water/WaterWaveCube.mv1");
	transform_.scl.x = 5;
	transform_.scl.z = 5;
	transform_.pos = VGet(-700, -10, 0);
	modelMaterial_ = std::make_unique<ModelMaterial>("WaterWaveVS.cso", 2, "WaterWavePS.cso",2);
	modelMaterial_->SetConstBufVS(0, { 4,4});
	modelRenderer_ = std::make_unique<ModelRenderer>(transform_.modelId, *modelMaterial_);

}

void Water::Update(void)
{
}
