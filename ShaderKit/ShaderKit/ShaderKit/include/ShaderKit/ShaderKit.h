#pragma once
#include "Types.h"
#include "LightSettings.h"
#include "BloomSettings.h"
#include "ShadowSettings.h"
#include "FogSettings.h"
#include "ShaderCache.h"
#include "ConstantBuffer.h"
#include "Material.h"
#include "Renderer.h"
#include "PostEffect.h"
#include "PostEffectChain.h"
#include "PointLight.h"
#include "ShadowCapsule.h"
#include "Surface.h"

namespace sk
{
	// ライブラリのバージョン（リンク確認用）
	const char* GetVersion(void);
}