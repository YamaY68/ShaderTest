// ShaderKit の頂点シェーダーからピクセルシェーダーへ渡すもの
// 向き（法線・接線・従法線）はすべてワールド空間
#ifndef SK_VERTEX_TO_PIXEL_HLSLI
#define SK_VERTEX_TO_PIXEL_HLSLI

struct SkVertexToPixel
{
    float4 svPos    : SV_POSITION;  // 座標（射影空間）
    float2 uv       : TEXCOORD0;    // テクスチャ座標
    float3 worldPos : TEXCOORD1;    // 座標（ワールド）
    float3 normal   : TEXCOORD2;    // 法線（ワールド）
    float3 tangent  : TEXCOORD3;    // 接線（ワールド）。法線マップ用の形式でなければ 0
    float3 binormal : TEXCOORD4;    // 従法線（ワールド）。法線マップ用の形式でなければ 0
    float4 diffuse  : COLOR0;       // ディフューズカラー
};

#endif
