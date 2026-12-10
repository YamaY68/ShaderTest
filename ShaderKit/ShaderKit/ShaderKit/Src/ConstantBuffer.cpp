#include <cstring>
#include <DxLib.h>
#include <ShaderKit/ConstantBuffer.h>

namespace sk
{
	ConstantBufferBase::ConstantBufferBase(std::size_t size)
		: handle_(-1), size_(size)
	{
		handle_ = CreateShaderConstantBuffer(static_cast<int>(size));
		if (handle_ == -1)
		{
			printfDx("[ShaderKit] 定数バッファの作成に失敗（サイズ %d）\n", static_cast<int>(size));
		}
	}

	ConstantBufferBase::~ConstantBufferBase(void)
	{
		if (handle_ != -1)
		{
			DeleteShaderConstantBuffer(handle_);
		}
	}

	void ConstantBufferBase::Bind(ShaderStage stage, int slot) const
	{
		int type = (stage == ShaderStage::Vertex)
			? DX_SHADERTYPE_VERTEX
			: DX_SHADERTYPE_PIXEL;
		SetShaderConstantBuffer(handle_, type, slot);
	}

	int ConstantBufferBase::GetHandle(void) const
	{
		return handle_;
	}

	void ConstantBufferBase::UploadRaw(const void* data, std::size_t size)
	{
		if (handle_ == -1)
		{
			return;
		}

		// DxLib が持っているバッファのメモリに書き込んでから、GPU に反映する
		void* dst = GetBufferShaderConstantBuffer(handle_);
		std::memcpy(dst, data, (size < size_) ? size : size_);
		UpdateShaderConstantBuffer(handle_);
	}
}