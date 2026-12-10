#include "Common/VertexToPixelHeader.hlsli"
#include "Common/Vertex/VertexInputType.hlsli"
#define VERTEX_INPUT DX_MV1_VERTEX_TYPE_NMAP_1FRAME
#define VS_OUTPUT VertexToPixelLit
#include "Common/Vertex/VertexShader3DHeader.hlsli"

VS_OUTPUT main(VS_INPUT VSInput)
{
    VS_OUTPUT ret;

    // ローカル → ワールド → ビュー → 射影
    float4 localPos = float4(VSInput.pos, 1.0f);
    float4 worldPos = float4(mul(localPos, g_base.localWorldMatrix), 1.0f);
    float4 viewPos = float4(mul(worldPos, g_base.viewMatrix), 1.0f);
    ret.svPos = mul(viewPos, g_base.projectionMatrix);

    ret.worldPos = worldPos.xyz;
    ret.vwPos = viewPos.xyz;
    ret.uv = VSInput.uv0.xy;
    ret.normal = normalize(mul(VSInput.norm, (float3x3) g_base.localWorldMatrix));
    ret.diffuse = VSInput.diffuse;

    // 使わないが、出力に含まれているので 0 を入れておく
    ret.lightDir = float3(0.0f, 0.0f, 0.0f);
    ret.lightAtPos = float3(0.0f, 0.0f, 0.0f);

    return ret;
}