#pragma once
#include <string>
#include <unordered_map>

namespace sk
{
	// シェーダーの読み込みとキャッシュ
	class ShaderCache
	{
	public:

		// baseDir：.cso が置いてあるフォルダ（例 "Data/Shader/"）
		// ※ライブラリのシェーダーは .lib に埋め込んであり、そちらを先に使う。ファイルから読むのは、それ以外のシェーダーだけ
		explicit ShaderCache(const std::string& baseDir);
		~ShaderCache(void);

		// ハンドルを持っているのでコピー禁止（コピーすると二重に解放してしまう）
		ShaderCache(const ShaderCache&) = delete;
		ShaderCache& operator=(const ShaderCache&) = delete;

		// 読み込み（読み込み済みならキャッシュから返す）。失敗したら -1
		int LoadVS(const std::string& fileName);
		int LoadPS(const std::string& fileName);

		// 読み込んだシェーダーを全部解放
		void Clear(void);

	private:

		int Load(std::unordered_map<std::string, int>& cache,
			const std::string& fileName, bool isVS);

		std::string baseDir_;
		std::unordered_map<std::string, int> vsCache_;
		std::unordered_map<std::string, int> psCache_;
	};
}