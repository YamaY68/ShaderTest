#pragma once
#include <vector>
#include <ShaderKit/Types.h>

namespace sk
{
	class Material;

	// 登録された描画1回分
	struct DrawItem
	{
		int model;                       // モデルハンドル
		int frame;                       // フレーム番号（-1 ならモデル全体）
		const Material* material;        // 使うマテリアル
		float distSq;                    // カメラからの距離の2乗（半透明の並べ替え用）
		std::vector<int> excludeFrames;  // モデル全体のとき、描かないフレーム
		Float4 instance;                 // Submit ごとの値（描く直前に送る）
	};

	// Submit されたものを溜めて、決まった順番で描く
	class RenderQueue
	{
	public:

		// 登録（マテリアルの描画パスを見て振り分ける）
		void Add(int model, int frame, const Material& material,
			const std::vector<int>& excludeFrames = {},
			const Float4& instance = { 0.0f, 0.0f, 0.0f, 0.0f });

		// 不透明を登録順に描く（G-Buffer に書く）
		void ExecuteOpaque(void);

		// 半透明をカメラから遠い順に描く（深度は書かない、比較はする）
		void ExecuteTransparent(const Float3& cameraPos);

		// 不透明を、マテリアルの PS の代わりに shadowPS で描く（シャドウマップ用。VS はマテリアルのもの）
		void ExecuteShadow(int shadowPS) const;

		// 登録を全部消す
		void Clear(void);

	private:

		void Draw(const DrawItem& item) const;

		// 登録1つ分のフレームを全部描く（マテリアルの Apply はしない）
		void DrawFrames(const DrawItem& item) const;

		// フレーム1つ分を描く（非表示のフレーム・メッシュは飛ばす）
		void DrawFrame(int model, int frame, const Material& material) const;

		// トライアングルリスト1つを、その形式に合う VS で描く
		void DrawTriangleList(int model, int triangleList, const Material& material) const;

		std::vector<DrawItem> opaque_;
		std::vector<DrawItem> transparent_;
	};
}