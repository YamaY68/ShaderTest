
// VS/PS共通
#include "../Common/VertexToPixelHeader.hlsli"

// IN
#define PS_INPUT VertexToPixelLit

// PS
#include "../Common/Pixel/PixelShader3DHeader.hlsli"


cbuffer cbParam : register(b7)
{
    float4 g_diffuse;
}


float4 main(PS_INPUT PSInput) : SV_TARGET
{

    float4 color;

   
	
	// テクスチャーの色を取得
    color = diffuseMapTexture.Sample(diffuseMapSampler, PSInput.uv);
    if (color.a < 0.01f)
    {
        discard;
    }
    
    
	// 関数の戻り値がラスタライザに渡される
    return color * g_diffuse;
}