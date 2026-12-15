// StdModelVS の本体
// 形式ごとの小さな .hlsl で VERTEX_INPUT を決めてから、これをインクルードする

#include "SkVertexToPixel.hlsli"
#include "Common/Vertex/VertexInputType.hlsli"
#define VS_OUTPUT SkVertexToPixel
#include "Common/Vertex/VertexShader3DHeader.hlsli"

// 1つの頂点に影響するボーンの数（形式から決める）
#if (VERTEX_INPUT == DX_MV1_VERTEX_TYPE_4FRAME) || (VERTEX_INPUT == DX_MV1_VERTEX_TYPE_NMAP_4FRAME)
#define SK_BONE_NUM 4
#elif (VERTEX_INPUT == DX_MV1_VERTEX_TYPE_8FRAME) || (VERTEX_INPUT == DX_MV1_VERTEX_TYPE_NMAP_8FRAME)
#define SK_BONE_NUM 8
#else
#define SK_BONE_NUM 1
#endif

// 接線・従法線を持っている形式か（法線マップ用の形式）
#if (VERTEX_INPUT == DX_MV1_VERTEX_TYPE_NMAP_1FRAME) || (VERTEX_INPUT == DX_MV1_VERTEX_TYPE_NMAP_4FRAME) || (VERTEX_INPUT == DX_MV1_VERTEX_TYPE_NMAP_8FRAME)
#define SK_HAS_TANGENT 1
#else
#define SK_HAS_TANGENT 0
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

// 向き（法線など）をローカル → ワールドに回す（回転だけ使うので xyz の部分）
float3 RotateToWorld(float3 v, float4 lw[3])
{
    return normalize(float3(
        dot(v, lw[0].xyz),
        dot(v, lw[1].xyz),
        dot(v, lw[2].xyz)));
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

    // 法線をワールドの向きにする（形を変えるときに使うので、先に求める）
    ret.normal = RotateToWorld(VSInput.norm, lw);

#ifdef SK_MODIFY_WORLD_POS
    // 自作の頂点シェーダー用の入り口：ワールドの位置を変える（オーラで太らせるなど）
    // このファイルをインクルードする前に、SK_MODIFY_WORLD_POS と SkModifyWorldPos(位置, 法線) を用意しておく
    worldPos.xyz = SkModifyWorldPos(worldPos.xyz, ret.normal);
#endif

    float4 viewPos = float4(mul(worldPos, g_base.viewMatrix), 1.0f);
    ret.svPos = mul(viewPos, g_base.projectionMatrix);

    ret.worldPos = worldPos.xyz;
    ret.uv = VSInput.uv0.xy;

    // 接線・従法線をワールドの向きにする（法線は上で求めた）
#if SK_HAS_TANGENT
    ret.tangent = RotateToWorld(VSInput.tan, lw);
    ret.binormal = RotateToWorld(VSInput.bin, lw);
#else
    // 法線マップ用の形式でない：0 にしておく（PS は 0 を見て頂点の法線を使う）
    ret.tangent = float3(0.0f, 0.0f, 0.0f);
    ret.binormal = float3(0.0f, 0.0f, 0.0f);
#endif

    ret.diffuse = VSInput.diffuse;

    return ret;
}
