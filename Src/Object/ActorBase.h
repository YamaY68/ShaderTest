#pragma once
#include "Common/Transform.h"
#include"../Renderer/ModelMaterial.h"
#include"../Renderer/ModelRenderer.h"

class ResourceManager;
class SceneManager;

class ActorBase
{

public:

	// コンストラクタ
	ActorBase(void);

	// デストラクタ
	virtual ~ActorBase(void);

	virtual void Init(void) = 0;
	virtual void Update(void) = 0;
	void Draw(void);

	const Transform& GetTransform(void) const;

protected:
	virtual void SubDraw(void) {};

	// シングルトン参照
	ResourceManager& resMng_;
	SceneManager& scnMng_;

	// モデル制御の基本情報
	Transform transform_;

	std::unique_ptr<ModelMaterial> modelMaterial_;
	std::unique_ptr<ModelRenderer> modelRenderer_;

};
