// VS/PS共通
#include "../Common/VertexToPixelHeader.hlsli"

// IN
#define PS_INPUT VertexToPixelLit

// PS
#include "../Common/Pixel/PixelShader3DHeader.hlsli"

cbuffer camera : register(b4)
{
    float3 g_camera_pos;
    float dummy1;
}

cbuffer cbParam : register(b5)
{
    float3 g_light_direction;
    float dummy;
}

cbuffer ambientColor : register(b6)
{
    float3 g_ambient_color;
    float dummy3;
}

cbuffer cbDiffuse : register(b7)
{
    float3 g_diff_color;
    float dummy4;
}

float4 main(PS_INPUT PSInput) : SV_TARGET0
{    
    // 1. テクスチャーの色を取得
    float4 texColor = diffuseMapTexture.Sample(diffuseMapSampler, PSInput.uv);
    if (texColor.a < 0.01f)
    {
        discard;
    }

    float3 norm = PSInput.normal;
    
    float difDot = dot(norm, -g_light_direction);
    
    float3 toEye = normalize(g_camera_pos - PSInput.worldPos);
    
    float rimDot = dot(norm, toEye);
    
    rimDot = abs(rimDot);
    
    rimDot = 1.0f - rimDot;
    
    rimDot = pow(rimDot, 2.0f);
    
    float4 rimColor = float4(0.0f, 1.0f, 0.0f, 1.0f);
    
    float3 diffuse = texColor.rgb * (difDot * g_diff_color).rgb;
    float3 rgb = diffuse + (rimDot * rimColor.rgb) + g_ambient_color.rgb;
    
    return float4(rgb, texColor.a);

}