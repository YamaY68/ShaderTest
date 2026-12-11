// StdModelVS の本体
// 形式ごとの小さな .hlsl で VERTEX_INPUT を決めてから、これをインクルードする

#include "Common/VertexToPixelHeader.hlsli"
#include "Common/Vertex/VertexInputType.hlsli"
#define VS_OUTPUT VertexToPixelLit
#include "Common/Vertex/VertexShader3DHeader.hlsli"

// 1つの頂点に影響するボーンの数（形式から決める）
#if (VERTEX_INPUT == DX_MV1_VERTEX_TYPE_4FRAME) || (VERTEX_INPUT == DX_MV1_VERTEX_TYPE_NMAP_4FRAME)
#define SK_BONE_NUM 4
#elif (VERTEX_INPUT == DX_MV1_VERTEX_TYPE_8FRAME) || (VERTEX_INPUT == DX_MV1_VERTEX_TYPE_NMAP_8FRAME)
#define SK_BONE_NUM 8
#else
#define SK_BONE_NUM 1
#endif

#if SK_BONE_NUM > 1
// ボーン4本分の行列を、重みを掛けて m に足す
// idx は DxLib が3倍して入れているので、idx + 0, 1, 2 がその行列の3行になる
void AddBoneMatrix(int4 idx, float4 weight, inout float4 m[3])
{
    [unroll]
    for (int i = 0; i < 4; i++)
    {
        int b = idx[i];
        float w = weight[i];
        m[0] += g_localWorldMatrix.lwMatrix[b + 0] * w;
        m[1] += g_localWorldMatrix.lwMatrix[b + 1] * w;
        m[2] += g_localWorldMatrix.lwMatrix[b + 2] * w;
    }
}
#endif

// ローカル → ワールドの行列を作る（float4 が3つ。dot でワールドの x, y, z が出る形）
void GetLocalWorldMatrix(VS_INPUT VSInput, out float4 m[3])
{
#if SK_BONE_NUM == 1
    // ボーンなし：DxLib が送ってくる行列を、同じ形に並べ替えて使う
    float3x4 t = transpose(g_base.localWorldMatrix);
    m[0] = t[0];
    m[1] = t[1];
    m[2] = t[2];
#else
    // ボーンあり：ボーンの行列を重みで混ぜる
    m[0] = float4(0.0f, 0.0f, 0.0f, 0.0f);
    m[1] = float4(0.0f, 0.0f, 0.0f, 0.0f);
    m[2] = float4(0.0f, 0.0f, 0.0f, 0.0f);
    AddBoneMatrix(VSInput.blendIndices0, VSInput.blendWeight0, m);
#if SK_BONE_NUM == 8
    AddBoneMatrix(VSInput.blendIndices1, VSInput.blendWeight1, m);
#endif
#endif
}

VS_OUTPUT main(VS_INPUT VSInput)
{
    VS_OUTPUT ret;

    float4 lw[3];
    GetLocalWorldMatrix(VSInput, lw);

    // ローカル → ワールド → ビュー → 射影
    float4 localPos = float4(VSInput.pos, 1.0f);
    float4 worldPos = float4(
        dot(localPos, lw[0]),
        dot(localPos, lw[1]),
        dot(localPos, lw[2]),
        1.0f);
    float4 viewPos = float4(mul(worldPos, g_base.viewMatrix), 1.0f);
    ret.svPos = mul(viewPos, g_base.projectionMatrix);

    ret.worldPos = worldPos.xyz;
    ret.vwPos = viewPos.xyz;
    ret.uv = VSInput.uv0.xy;

    // 法線は回転だけ使う（xyz の部分）
    float3 n = VSInput.norm;
    ret.normal = normalize(float3(
        dot(n, lw[0].xyz),
        dot(n, lw[1].xyz),
        dot(n, lw[2].xyz)));

    ret.diffuse = VSInput.diffuse;

    // 使わないが、出力に含まれているので 0 を入れておく
    ret.lightDir = float3(0.0f, 0.0f, 0.0f);
    ret.lightAtPos = float3(0.0f, 0.0f, 0.0f);

    return ret;
}
