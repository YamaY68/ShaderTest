// VS/PS共通
#include "../Common/VertexToPixelHeader.hlsli"

// IN
#define PS_INPUT VertexToPixelLit

//OUT
#define PS_OUTPUT VertexToPixelLit

// PS
#include "../Common/Pixel/PixelShader3DHeader.hlsli"

//グローバル
cbuffer camera : register(b4)
{
    float3 g_camera_pos;
    float dummy1;
}

cbuffer directionLight : register(b5)
{
    float3 g_light_direction;
    float dummy2;
}

cbuffer ambientColor : register(b6)
{
    float3 g_ambient_color;
    float dummy3;
}

//ローカル
cbuffer cbParam : register(b7)
{
    float3 g_specular_color;
    float g_specular_pow;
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

    float3 norm = normalize(PSInput.normal); 

    float3 lightDir = normalize(-g_light_direction);
    float3 toEye = normalize(g_camera_pos - PSInput.worldPos);
    
    float difDot = dot(norm, lightDir);
    float3 diffuse = texColor.rgb * (difDot * g_diff_color);
    
  
    float3 refDir = normalize(reflect(-lightDir, norm));
    float refDot = saturate(dot(refDir, toEye));
    float refDotEx = pow(refDot, g_specular_pow);
    float3 specular = refDotEx * g_specular_color;
    
    float3 rgb = diffuse + specular + g_ambient_color;
    
    return float4(rgb, texColor.a);
}