// VS/PS共通
#include "../Common/VertexToPixelHeader.hlsli"

// IN
#define PS_INPUT VertexToPixelLit

// PS
#include "../Common/Pixel/PixelShader3DHeader.hlsli"

cbuffer cbParam : register(b5)
{
    float3 g_light_direction;
    float dummy;
}

float4 main(PS_INPUT PSInput) : SV_TARGET0
{
    
//        // ③法線がワールド空間になっているか確認
//    return float4(
//PSInput.normal.x, PSInput.normal.y, PSInput.normal.z, 1.0f);
    
//    float3 lightDir = g_common.light[0].direction;
//    return float4(lightDir.x, lightDir.y, lightDir.z, 1.0f);

    
    // 1. テクスチャーの色を取得
    float4 texColor = diffuseMapTexture.Sample(diffuseMapSampler, PSInput.uv);
    if (texColor.a < 0.01f)
    {
        discard;
    }
    
    // 2. 法線とライトの方向を取得
    // ※法線は正規化しておく必要があります
    float3 normal = normalize(PSInput.normal);
    float3 lightDir = normalize(-g_light_direction); // ライトの向きを調整
    // 3. ランバート反射の計算（ドット積）
    // 負の値にならないようsaturateを使用
    float diffIntensity = dot(normal, lightDir);
    
    // ライトの色などを乗算して拡散反射色を作成（ここでは仮に白色(1,1,   1)とする）
    float3 diffuse = texColor.rgb * diffIntensity;

    // 4. 環境光(アンビエントカラー)の加算
    float3 ambient = float3(0.2f, 0.2f, 0.2f);
    float3 finalColor = diffuse + ambient;

    // 最終結果を返す
    return float4(finalColor, texColor.a);
}