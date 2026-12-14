// 法線（ワールド）を求める。法線マップ用の形式なら法線マップも使う
// ※使う前に SkVertexToPixel.hlsli、PixelShader3DHeader.hlsli（BUMPMAP 1）、Frame.hlsli をインクルードしておく
#ifndef SK_NORMAL_MAP_HLSLI
#define SK_NORMAL_MAP_HLSLI

float3 GetWorldNormal(SkVertexToPixel input)
{
    float3 N = normalize(input.normal);

    // 法線マップ（接線が 0 でない＝法線マップ用の形式のときだけ）
    if (g_options.x > 0.5f && dot(input.tangent, input.tangent) > 0.0001f)
    {
        float3 T = normalize(input.tangent);
        float3 B = normalize(input.binormal);

        // 色（0～1）を向き（-1～1）に直す
        float3 nm = normalMapTexture.Sample(normalMapSampler, input.uv).xyz * 2.0f - 1.0f;

        // 面の向き（接線・従法線・法線）を基準にした向きを、ワールドの向きにする
        N = normalize(T * nm.x + B * nm.y + N * nm.z);
    }

    return N;
}

#endif