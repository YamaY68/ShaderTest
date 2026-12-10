#pragma once
#include <cstddef>

namespace sk
{
	// どのシェーダーに渡すか
	enum class ShaderStage
	{
		Vertex,
		Pixel,
	};

	// 定数バッファの本体（DxLib を呼ぶ部分。中身は .cpp）
	class ConstantBufferBase
	{
	public:

		explicit ConstantBufferBase(std::size_t size);
		~ConstantBufferBase(void);

		// ハンドルを持っているのでコピー禁止
		ConstantBufferBase(const ConstantBufferBase&) = delete;
		ConstantBufferBase& operator=(const ConstantBufferBase&) = delete;

		// 指定したシェーダーのスロット（register(bN) の N）にセット
		void Bind(ShaderStage stage, int slot) const;

		int GetHandle(void) const;

	protected:

		// data の中身を GPU に送る
		void UploadRaw(const void* data, std::size_t size);

	private:

		int handle_;
		std::size_t size_;
	};

	// 構造体 T をそのまま定数バッファとして扱う
	template <typename T>
	class ConstantBuffer : public ConstantBufferBase
	{
		static_assert(sizeof(T) % 16 == 0,
			"定数バッファの構造体は16バイトの倍数にしてください（float4 単位でそろえる）");

	public:

		ConstantBuffer(void)
			: ConstantBufferBase(sizeof(T)), data_{}
		{
		}

		// 中身を直接書き換える
		T& Data(void) { return data_; }
		const T& Data(void) const { return data_; }

		// 中身を丸ごと差し替える
		void Set(const T& data) { data_ = data; }

		// 今の中身を GPU に送る
		void Upload(void) { UploadRaw(&data_, sizeof(T)); }

		// 送ってからセットまでまとめて
		void UploadAndBind(ShaderStage stage, int slot)
		{
			Upload();
			Bind(stage, slot);
		}

	private:

		T data_;
	};
}