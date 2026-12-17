# ShaderKit：使い方と、自分でシェーダーを書くときの決まり

「0」は、ShaderKit を別のプロジェクトで使うときの手順と決まりです。
「1」から後は、ShaderKit で使うシェーダーを自分で書くときに、守らないと絵が壊れる決まりをまとめたものです。
ここに書いてある決まりは、コードを読まないと分からず、破っても**エラーにはならずに見た目だけが崩れる**ものが多いので、書く前に一度読んでください。

---

## 0. 別のプロジェクトで使う

### 0-1. 用意するもの
ShaderKit のソリューションで、**x64 の Debug と Release を両方**ビルドし、使う側のプロジェクトに次のようにコピーします。

```
（使う側のプロジェクト）
└ ShaderKit
   ├ include\ShaderKit\…        ← このライブラリの include\ShaderKit を丸ごと
   ├ lib\Debug\ShaderKit.lib    ← x64\Debug\ShaderKit.lib
   ├ lib\Release\ShaderKit.lib  ← x64\Release\ShaderKit.lib
   ├ shaders\…                  ← 自分でシェーダーを書くときだけ（.hlsli と SlotConfig.h）
   └ README.md
```

- ライブラリのシェーダーは `.lib` に入っているので、`.cso` をコピーする必要はありません。
- ShaderKit を直したときは、**`.lib` と `include` を両方**コピーし直してください。片方だけだと、ビルドは通るのに実行中に落ちることがあります。

### 0-2. 使う側のプロジェクトの設定（x64、Debug と Release の両方）

| 場所 | 設定 |
|---|---|
| C/C++ → 追加のインクルードディレクトリ | `$(ProjectDir)ShaderKit\include;$(DXLIB_DIR)` |
| リンカー → 追加のライブラリディレクトリ | `$(ProjectDir)ShaderKit\lib\$(Configuration);$(DXLIB_DIR)` |
| リンカー → 追加の依存ファイル | `ShaderKit.lib` |
| C/C++ → ランタイムライブラリ | Debug：`/MTd`、Release：`/MT`（ずれると LNK2038） |
| C/C++ → C++ 言語標準 | C++20 |
| 文字セット | マルチバイト |

自分でシェーダーを書くときは、`.hlsl` の HLSL コンパイラの設定で次のようにします。
- シェーダーモデル：5.0
- 追加のインクルードディレクトリ：`$(ProjectDir)ShaderKit\shaders`
- オブジェクトファイル名：`$(ProjectDir)Data\Shader\%(Filename).cso`（`RendererDesc::shaderDir` と同じ場所）

### 0-3. 1フレームの流れ
1. 初期化（1回だけ）：`DxLib_Init` の後に `Renderer::Init`。使うマテリアルをここで作る。
2. 毎フレーム：
   1. Update で、モデルの位置やアニメーションを全部決める。
   2. カメラを設定する（`BeginFrame` より前。DxLib のカメラは `SetDrawScreen` で戻るので、その後に）。
   3. `BeginFrame(カメラの位置)`
   4. 描く物を `Submit`、点光源を `SubmitPointLight` で登録する（`MV1DrawModel` の代わり）。
   5. `EndFrame`：影・ライティング・半透明・ブルーム・ポストエフェクトまで描いて、バックバッファに写す。
   6. UI や文字を描く（**`EndFrame` より前に DxLib で直接描いた物は、ShaderKit の絵で上書きされて消える**）。
   7. `ScreenFlip`
3. 終わり：`DxLib_End` の前に `Renderer::Shutdown`。

### 0-4. マテリアルの決まり
- `CreateMaterial` で作ったマテリアルは消す関数がなく、`Shutdown` まで残ります。**同じ種類は1回だけ作って**、使い回してください（敵が出るたびに作ると増え続けます）。
- 同じマテリアルを使う物は、中身（パラメータ）を共有しています。1体のために書き換えると全員が変わるので、1体ずつ違う値は `Submit` ごとの値（`instance`）で渡します（「5. マテリアルのパラメータと、Submit ごとの値の使い分け」）。

### 0-5. ShaderKit を通さない 3D の描画（Effekseer、デバッグ用の線など）
`EndFrame` の後に描くと、シーンの深度がないので、物の後ろにあっても手前に見えます。`SetAfterTransparent` に関数を登録すると、`EndFrame` の中の、半透明を描いた直後に呼ばれます。

- 描き先：光を当てた後の絵（この後にブルームとポストエフェクトがかかる）。
- 深度：G-Buffer を描いたときのものを借りている（物の後ろでは隠れる）。
- カメラ：ゲーム側で設定したまま。
- 光る量の書き先とシャドウマップは外してある（ここで描いた物は、ブルームの元にはならない）。
- 一度登録すれば、毎フレーム呼ばれます。やめるときは `nullptr` を渡します。
- 関数がゲーム側の変数を参照で使うときは、その変数が `Shutdown` まで生きているようにしてください。

```cpp
renderer.SetAfterTransparent([&]()
{
    DrawEffekseer3D();    // 更新（UpdateEffekseer3D）は、1フレームに1回、別の所で
#ifdef _DEBUG
    DrawDebugLines();     // 当たり判定の線など
#endif
});
```

---

## 1. シェーダーの置き場所と読み込み

- ライブラリのシェーダー（下の一覧）は `.lib` に埋め込んであり、`.cso` のファイルは要りません。
- それ以外の名前のシェーダーは、`RendererDesc::shaderDir`（例 `Data/Shader/`）から `.cso` を読みます。
- 自分のシェーダーは、ゲームのプロジェクトに `.hlsl` を入れ、HLSL コンパイラーで `.cso` を `shaderDir` に書き出します。
  - 追加のインクルードディレクトリに、ライブラリの `shaders` フォルダーを入れると、下の「6. 使えるインクルードファイル」がそのまま使えます。
- **ライブラリと同じ名前は使わないでください。** 埋め込みの方が先に見つかるので、自分のファイルは読まれません。

ライブラリのシェーダーの名前：
`BlurPS` `CopyPS` `DebugViewPS` `EmissiveAdd` `EmissivePS` `GBufferPS` `LightingPS` `LitPS` `ShadowDepthPS` `Monotone` `Vignette` `UnlitPS` `StdModelVS_1F` `StdModelVS_4F` `StdModelVS_8F` `StdModelVS_N1F` `StdModelVS_N4F` `StdModelVS_N8F`

---

## 2. どの種類を書くか

| 作りたいもの | 手本にするシェーダー | 使い方 |
|---|---|---|
| 不透明なモデル（光を当てる） | `GBufferPS.hlsl` | `CreateMaterial("StdModelVS", "自分の.cso")` |
| 自分で光るモデル（光を当てない） | `EmissivePS.hlsl` | 同上 |
| 光を当てず光りもしないモデル（スカイドームなど） | `UnlitPS.hlsl` | 同上。影を落とさないなら `SetCastShadow(false)` |
| 半透明なモデル | `LitPS.hlsl` | `CreateMaterial(..., RenderPass::Transparent)` と `SetBlendMode(DX_BLENDMODE_ALPHA)`（光るオーラなどは `DX_BLENDMODE_ADD`）。書き方は「3-2」 |
| ポストエフェクト | `Monotone.hlsl` `Vignette.hlsl` | `renderer.PostEffects().Add("自分の.cso")` |
| 頂点シェーダー | `StdModelVS_Body.hlsli` | ふつうは `"StdModelVS"` をそのまま使う |

- 頂点シェーダーを自分で作るときは、頂点の形式ごとに **6つ**（`名前_1F` `_4F` `_8F` `_N1F` `_N4F` `_N8F`）が必要です。`CreateMaterial` には `_1F` などを付けない名前を渡します。
- 位置だけ変えたい（太らせる、揺らすなど）なら、`StdModelVS_Body.hlsli` をそのまま使えます。インクルードする前に `#define SK_MODIFY_WORLD_POS 1` と、関数 `float3 SkModifyWorldPos(float3 worldPos, float3 worldNormal)` を書いておくと、ワールドの位置をその関数で変えてから描きます（Sample の `AuraVS_Body.hlsli` が手本）。
- 頂点シェーダーからピクセルシェーダーへ渡すものは、`SkVertexToPixel.hlsli` の形にそろえます（ピクセルシェーダーはこの形を前提にしています）。
- シャドウマップを描くときは、マテリアルの頂点シェーダーに、影用のピクセルシェーダー（`ShadowDepthPS`）を組み合わせて描きます。頂点シェーダーで形を変えると、影の形も一緒に変わります。

---

## 3. G-Buffer に書くときの決まり（いちばん大事）

不透明なモデルのピクセルシェーダーは、4枚の書き先（G-Buffer）に**全部**書きます。

| 書き先 | 中身 | rgb（xyz） | a（w） |
|---|---|---|---|
| `SV_TARGET0` | 色 | 光を当てる前の色 | **1** |
| `SV_TARGET1` | 光る量 | 光る色 × 強さ（光らないなら 0） | **1** |
| `SV_TARGET2` | 法線 | 向き（長さ 1）×（質感の番号 + 1）。光を当てない物は (0, 0, 0) | **1** |
| `SV_TARGET3` | 位置 | ワールドの位置 | **1** |

### a（w）は、いつも 1 にする
DxLib はモデルを描くとき、ふだんから半透明の混ぜ合わせ（アルファブレンド）をしています。
混ぜ合わせでは、書き込む値が「新しい値 × a ＋ 前の値 × (1 − a)」になります。

- a が 1 なら、新しい値がそのまま書かれます。
- a が 1 以外だと、**モデルのパーツが重なった所だけ**、前の値と混ざった、ずれた値が書かれます。
  - 法線が壊れると、光の当たり方がまだらになり、影の境目もギザギザになります（実際に起きました）。
  - a が 0 だと、何も書かれず、後ろにある物の値が残ります（光らせたい物に、後ろの物の光が当たります）。

### 法線の長さに、質感の番号を入れる
- `Surface.hlsli` をインクルードすると、描いているマテリアルの質感の番号が `g_surfaceId.x` で読めます。
- 法線は `N * (g_surfaceId.x + 1.0f)` で書きます。ライティングパスは、長さから番号を読み戻し、長さで割って向きに戻します。
- 光を当てない物（自分で光る物など）は、法線を `(0, 0, 0)` にします（長さ 0 ＝ 光を当てない）。
- 法線は 16bit 小数で書くので、番号は 0～15（質感の最大数 16 個）まで正しく読めます。

### 抜き（透明な部分）
テクスチャの a が小さい所は `discard` で描かないようにします。a に 0 を書いても、上の理由で消えません。

## 3-2. 半透明のシェーダーの決まり

半透明は、G-Buffer ではなく、光を当てた後の絵の上に描きます。書き先は2枚です。

| 書き先 | 中身 | rgb | a |
|---|---|---|---|
| `SV_TARGET0` | 色 | 見える色 | 不透明度 |
| `SV_TARGET1` | 光る量（ブルーム用） | 光る色 × 強さ（光らないなら 0） | **色と同じ不透明度** |

- **2枚とも必ず出してください。** 1番を出さないと、光る量の中身が不定になることがあります。
- 2枚とも、マテリアルのブレンドモードで混ぜ合わせられます。
  - 加算（`DX_BLENDMODE_ADD`）なら、光る量も足されます。重なるほど明るくにじみます。
  - 半透明（`DX_BLENDMODE_ALPHA`）で光る量を 0 にすると、後ろの光る物のにじみが、透けない分だけ弱まります。
- 手本は `LitPS.hlsl` です。

---

## 4. 番号（スロット）

番号は `shaders/SlotConfig.h` で決めています。C++ と HLSL の両方から読むので、番号を変えるときはここだけ変えます。

### 定数バッファ

| 番号 | 中身 | 送るもの |
|---|---|---|
| b0～b3 | DxLib が使う | DxLib |
| b4 | カメラとライト（`Frame.hlsli`） | `Renderer::BeginFrame` |
| b5 | 点光源と影のカプセル（`PointLights.hlsli`） | `Renderer::EndFrame` |
| b6 | 質感の表（`Surface.hlsli`） | `Renderer::EndFrame` |
| **b7** | **マテリアルごとのパラメータ（自分の `cbMaterial` はここ）** | `Material::SetPSParams` `SetVSParams`、`PostEffect::SetParams` |
| b8 | 描いている物1つ分：質感の番号と、Submit ごとの値（`Instance.hlsli`） | `Material`（描く直前） |
| b9 | 影（シャドウマップの情報） | `Renderer::EndFrame` |

自分のパラメータは b7 の1つにまとめてください。新しい番号を増やすと、DxLib の使う番号とぶつかることがあります。

### テクスチャ（モデル用のピクセルシェーダー）

**DxLib が扱えるのは t0～t10 までです。** t11 以上を使うと、描くときに落ちます。

| 番号 | 中身 |
|---|---|
| t0 | テクスチャ（モデルの色） |
| t1 | 法線マップ |
| t2～t7 | DxLib が使う（スペキュラーマップ、トゥーン、サブテクスチャなど。モデルの設定による） |
| t8 | ShaderKit のシャドウマップ |
| t9, t10 | 空き（DxLib の影の機能用だが、ShaderKit は使わない） |

`Material::SetTexture` で追加のテクスチャを渡すときは、t9 か t10 を使ってください。

### テクスチャ（ポストエフェクト用のピクセルシェーダー）

| 番号 | 中身 |
|---|---|
| t0 | 前の段階の絵 |
| t1 | ぼかした光（ブルーム用。光るものの周りだけ明るい） |
| t2～t7 | 空き（t2～t4 はライティングパスの中だけ ShaderKit が使うが、ポストエフェクトのときは外してある） |

**全画面の処理では t8 以降を使わないでください。** Debug では動いても、Release で落ちます（DxLib の 2D の描画が t8 以降を正しく扱えないため）。ShaderKit のライティングパスも、シャドウマップを t4 で受け取っています。

---

## 5. C++ 側のパラメータの構造体

- HLSL の `cbMaterial` と**同じ並び**にします。
- 大きさを **16 バイトの倍数**にします（足りない分は `float pad` で埋めます）。`SetPSParams` などは、16 バイトの倍数でないとコンパイルエラーにします。
- `float3` の後ろには、`float` が1つ詰められることに気をつけてください（`float3` と `float` で 16 バイト）。

### マテリアルのパラメータと、Submit ごとの値の使い分け
- `SetPSParams` / `SetVSParams`：マテリアルに1つ。**そのマテリアルで描く物すべてに同じ値**が使われます（色、見た目の種類）。
- `Submit` の最後の引数（`Float4`）：**登録1回ごとに別の値**を渡せます。シェーダーでは `g_instance` で読みます（斬撃の進み具合、敵ごとの光る強さなど）。
- `Submit` しても、その場では描きません。描くのは `EndFrame` でまとめてです。そのため、`Submit` の間に `SetPSParams` で値を変えても、全部が最後の値で描かれます。1つずつ違う値は、`Submit` の引数で渡してください。

---

## 6. 使えるインクルードファイル

| ファイル | 中身 |
|---|---|
| `SlotConfig.h` | 番号の決まり（`SK_B(...)` `SK_T(...)` で `register` に書ける） |
| `Frame.hlsli` | カメラの位置、平行光源の向きと色、環境光、フォグの設定 |
| `SkVertexToPixel.hlsli` | 頂点シェーダーからピクセルシェーダーへ渡すもの |
| `NormalMap.hlsli` | `GetWorldNormal`：法線マップも使ったワールドの法線 |
| `Instance.hlsli` | `g_surfaceId`：質感の番号、`g_instance`：Submit ごとの値（頂点シェーダーでも読める） |
| `Surface.hlsli` | `GetSurface`：質感の表を引く、`Specular`：光沢 |
| `PointLights.hlsli` | `AddPointLights`：点光源の光を全部足す、`CapsuleVisibility`：カプセルの影 |
| `Shadow.hlsli` | `GetShadow`：平行光源のシャドウマップの影 |
| `Fog.hlsli` | `ApplyFog`：距離と高さのフォグ（`Renderer::Fog()` の設定。質感の `fog` が受ける割合） |

光の当て方を自分で変えたいときは、`LitPS.hlsl`（半透明用。光の計算をその場でしている）が、これらを全部使った手本になります。
