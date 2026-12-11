#include <algorithm>
#include <DxLib.h>
#include <ShaderKit/Material.h>
#include "RenderQueue.h"

namespace sk
{
	void RenderQueue::Add(int model, int frame, const Material& material)
	{
		DrawItem item = { model, frame, &material, 0.0f };

		if (material.GetPass() == RenderPass::Transparent)
		{
			transparent_.push_back(item);
		}
		else
		{
			opaque_.push_back(item);
		}
	}

	void RenderQueue::Execute(const Float3& cameraPos)
	{
		// 不透明：登録順に描く
		for (const auto& item : opaque_)
		{
			Draw(item);
		}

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

	void RenderQueue::Clear(void)
	{
		opaque_.clear();
		transparent_.clear();
	}

	void RenderQueue::Draw(const DrawItem& item) const
	{
		item.material->Apply();

		if (item.frame < 0)
		{
			// モデル全体：トライアングルリストを全部描く
			int num = MV1GetTriangleListNum(item.model);
			for (int i = 0; i < num; i++)
			{
				DrawTriangleList(item.model, i, *item.material);
			}
		}
		else
		{
			// フレームだけ：フレームのメッシュ → メッシュのトライアングルリスト の順にたどる
			int meshNum = MV1GetFrameMeshNum(item.model, item.frame);
			for (int m = 0; m < meshNum; m++)
			{
				int mesh = MV1GetFrameMesh(item.model, item.frame, m);
				int tlNum = MV1GetMeshTListNum(item.model, mesh);
				for (int t = 0; t < tlNum; t++)
				{
					DrawTriangleList(item.model, MV1GetMeshTList(item.model, mesh, t), *item.material);
				}
			}
		}

		item.material->Unapply();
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