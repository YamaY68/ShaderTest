// オーラ用の頂点シェーダーの本体：StdModelVS と同じだが、頂点を法線の向きに押し出して、一回り大きくする
// 押し出す量は、Submit ごとの値の w（g_instance.w）。Submit ごとに太さを変えられる
#include "Instance.hlsli"

#define SK_MODIFY_WORLD_POS 1
float3 SkModifyWorldPos(float3 worldPos, float3 worldNormal)
{
    return worldPos + worldNormal * g_instance.w;
}

#include "StdModelVS_Body.hlsli"
