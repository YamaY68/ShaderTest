#include "../Manager/ResourceManager.h"
#include "../Manager/SceneManager.h"
#include "ActorBase.h"

ActorBase::ActorBase(void)
	: resMng_(ResourceManager::GetInstance()),
	scnMng_(SceneManager::GetInstance())
{
}

ActorBase::~ActorBase(void)
{
}

void ActorBase::Draw(void)
{
	transform_.Update();
	if (modelRenderer_)
	{
		modelRenderer_->Draw();
	}
	else
	{
		MV1DrawModel(transform_.modelId);
	}
	SubDraw();
}

const Transform& ActorBase::GetTransform(void) const
{
	return transform_;
}
