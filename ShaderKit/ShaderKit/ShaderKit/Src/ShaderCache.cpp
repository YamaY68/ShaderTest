#include <DxLib.h>
#include <ShaderKit/ShaderCache.h>
#include "EmbeddedShaders.h"

namespace sk
{
	ShaderCache::ShaderCache(const std::string& baseDir)
		: baseDir_(baseDir)
	{
	}

	ShaderCache::~ShaderCache(void)
	{
		Clear();
	}

	int ShaderCache::LoadVS(const std::string& fileName)
	{
		return Load(vsCache_, fileName, true);
	}

	int ShaderCache::LoadPS(const std::string& fileName)
	{
		return Load(psCache_, fileName, false);
	}

	void ShaderCache::Clear(void)
	{
		for (auto& pair : vsCache_)
		{
			DeleteShader(pair.second);
		}
		for (auto& pair : psCache_)
		{
			DeleteShader(pair.second);
		}
		vsCache_.clear();
		psCache_.clear();
	}

	int ShaderCache::Load(std::unordered_map<std::string, int>& cache,
		const std::string& fileName, bool isVS)
	{
		// 読み込み済みならそれを返す
		auto it = cache.find(fileName);
		if (it != cache.end())
		{
			return it->second;
		}

		// 初めてなら読み込む：まずライブラリに埋め込んだものから探し、なければファイルから読む
		int handle = -1;
		EmbeddedShader embedded = FindEmbeddedShader(fileName);
		if (embedded.data != nullptr)
		{
			handle = isVS
				? LoadVertexShaderFromMem(embedded.data, embedded.size)
				: LoadPixelShaderFromMem(embedded.data, embedded.size);
		}
		else
		{
			std::string path = baseDir_ + fileName;
			handle = isVS
				? LoadVertexShader(path.c_str())
				: LoadPixelShader(path.c_str());
		}

		if (handle == -1)
		{
			printfDx("[ShaderKit] シェーダーの読み込みに失敗：%s\n", fileName.c_str());
			return -1;
		}

		cache.emplace(fileName, handle);
		return handle;
	}
}