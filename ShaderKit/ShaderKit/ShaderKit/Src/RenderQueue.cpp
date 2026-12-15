#include <algorithm>
#include <DxLib.h>
#include <ShaderKit/Material.h>
#include "RenderQueue.h"

namespace sk
{
	void RenderQueue::Add(int model, int frame, const Material& material,
		const std::vector<int>& excludeFrames, const Float4& instance)
	{
		DrawItem item = { model, frame, &material, 0.0f, excludeFrames, instance };

		if (material.GetPass() == RenderPass::Transparent)
		{
			transparent_.push_back(item);
		}
		else
		{
			opaque_.push_back(item);
		}
	}

	void RenderQueue::ExecuteOpaque(void)
	{
		// 不透明：登録順に描く
		for (const auto& item : opaque_)
		{
			Draw(item);
		}
	}

	void RenderQueue::ExecuteTransparent(const Float3& cameraPos)
	{
		// 半透明：カメラからの距離を計算
		for (auto& item : transparent_)
		{
			VECTOR pos = (item.frame < 0)
				? MV1GetPosition(item.model)
				: MV1GetFramePosition(item.model, item.frame);

			float dx = pos.x - cameraPos.x;
			float dy = pos.y - cameraPos.y;
			float dz = pos.z - cameraPos.z;
			item.distSq = dx * dx + dy * dy + dz * dz;
		}

		// 遠い順に並べ替える
		std::sort(transparent_.begin(), transparent_.end(),
			[](const DrawItem& a, const DrawItem& b)
			{
				return a.distSq > b.distSq;
			});

		// 半透明は深度を書かない（比較はする）
		SetWriteZBuffer3D(FALSE);
		for (const auto& item : transparent_)
		{
			Draw(item);
		}
		SetWriteZBuffer3D(TRUE);
	}

	void RenderQueue::ExecuteShadow(int shadowPS) const
	{
		// 自作シェーダーで、PS は影用のものに固定する（VS は DrawTriangleList が形式ごとに選ぶ）
		MV1SetUseOrigShader(TRUE);
		SetUsePixelShader(shadowPS);

		for (const auto& item : opaque_)
		{
			// 影を落とさないマテリアル（床など）は描かない
			if (!item.material->GetCastShadow())
			{
				continue;
			}
			DrawFrames(item);
		}

		SetUseVertexShader(-1);
		SetUsePixelShader(-1);
		MV1SetUseOrigShader(FALSE);
	}

	void RenderQueue::Clear(void)
	{
		opaque_.clear();
		transparent_.clear();
	}

	void RenderQueue::Draw(const DrawItem& item) const
	{
		item.material->Apply(item.instance);
		DrawFrames(item);
		item.material->Unapply();
	}

	void RenderQueue::DrawFrames(const DrawItem& item) const
	{
		if (item.frame >= 0)
		{
			// フレームだけ
			DrawFrame(item.model, item.frame, *item.material);
			return;
		}

		// モデル全体：全部のフレームをたどる（除くフレームは飛ばす）
		int frameNum = MV1GetFrameNum(item.model);
		for (int f = 0; f < frameNum; f++)
		{
			bool excluded = std::find(item.excludeFrames.begin(), item.excludeFrames.end(), f)
				!= item.excludeFrames.end();
			if (excluded)
			{
				continue;
			}
			DrawFrame(item.model, f, *item.material);
		}
	}

	void RenderQueue::DrawFrame(int model, int frame, const Material& material) const
	{
		// MV1SetFrameVisible で非表示にされていたら描かない
		if (MV1GetFrameVisible(model, frame) == FALSE)
		{
			return;
		}

		// フレームのメッシュ → メッシュのトライアングルリスト の順にたどる
		int meshNum = MV1GetFrameMeshNum(model, frame);
		for (int m = 0; m < meshNum; m++)
		{
			int mesh = MV1GetFrameMesh(model, frame, m);

			// MV1SetMeshVisible で非表示にされていたら描かない
			if (MV1GetMeshVisible(model, mesh) == FALSE)
			{
				continue;
			}

			int tlNum = MV1GetMeshTListNum(model, mesh);
			for (int t = 0; t < tlNum; t++)
			{
				DrawTriangleList(model, MV1GetMeshTList(model, mesh, t), material);
			}
		}
	}

	void RenderQueue::DrawTriangleList(int model, int triangleList, const Material& material) const
	{
		int vs = material.GetVertexShader(MV1GetTriangleListVertexType(model, triangleList));
		if (vs == -1)
		{
			return;   // この形式の VS がない
		}

		SetUseVertexShader(vs);
		MV1DrawTriangleList(model, triangleList);
	}
}