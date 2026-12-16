#include <DxLib.h>   // 書き出されたヘッダーが BYTE（Windows の型）を使うので先に読む
#include "EmbeddedShaders.h"

// シェーダーのビルドで書き出されたヘッダー（generated フォルダー）
#include "../generated/BlurPS.h"
#include "../generated/CopyPS.h"
#include "../generated/DebugViewPS.h"
#include "../generated/EmissiveAdd.h"
#include "../generated/EmissivePS.h"
#include "../generated/GBufferPS.h"
#include "../generated/LightingPS.h"
#include "../generated/LitPS.h"
#include "../generated/ShadowDepthPS.h"
#include "../generated/Monotone.h"
#include "../generated/Vignette.h"
#include "../generated/UnlitPS.h"
#include "../generated/StdModelVS_1F.h"
#include "../generated/StdModelVS_4F.h"
#include "../generated/StdModelVS_8F.h"
#include "../generated/StdModelVS_N1F.h"
#include "../generated/StdModelVS_N4F.h"
#include "../generated/StdModelVS_N8F.h"

namespace sk
{
	namespace
	{
		struct Entry
		{
			const char* name;
			const void* data;
			int size;
		};

		// 名前（"〇〇.cso"）と変数（g_sk_〇〇）を1か所から作る
#define SK_EMBED(name) { #name ".cso", g_sk_##name, static_cast<int>(sizeof(g_sk_##name)) }
		const Entry ENTRIES[] =
		{
			SK_EMBED(BlurPS),
			SK_EMBED(CopyPS),
			SK_EMBED(DebugViewPS),
			SK_EMBED(EmissiveAdd),
			SK_EMBED(EmissivePS),
			SK_EMBED(GBufferPS),
			SK_EMBED(LightingPS),
			SK_EMBED(LitPS),
			SK_EMBED(ShadowDepthPS),
			SK_EMBED(Monotone),
			SK_EMBED(Vignette),
			SK_EMBED(UnlitPS),
			SK_EMBED(StdModelVS_1F),
			SK_EMBED(StdModelVS_4F),
			SK_EMBED(StdModelVS_8F),
			SK_EMBED(StdModelVS_N1F),
			SK_EMBED(StdModelVS_N4F),
			SK_EMBED(StdModelVS_N8F),
		};
#undef SK_EMBED
	}

	EmbeddedShader FindEmbeddedShader(const std::string& fileName)
	{
		for (const Entry& e : ENTRIES)
		{
			if (fileName == e.name)
			{
				return { e.data, e.size };
			}
		}
		return { nullptr, 0 };
	}
}
