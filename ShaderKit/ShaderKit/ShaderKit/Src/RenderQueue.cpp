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
		// •s“§–¾F“o˜^‡‚É•`‚­
		for (const auto& item : opaque_)
		{
			Draw(item);
		}

		// ”¼“§–¾FƒJƒƒ‰‚©‚ç‚Ì‹——£‚ğŒvZ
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

		// ‰“‚¢‡‚É•À‚×‘Ö‚¦‚é
		std::sort(transparent_.begin(), transparent_.end(),
			[](const DrawItem& a, const DrawItem& b)
			{
				return a.distSq > b.distSq;
			});

		// ”¼“§–¾‚Í[“x‚ğ‘‚©‚È‚¢i”äŠr‚Í‚·‚éj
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
			MV1DrawModel(item.model);
		}
		else
		{
			MV1DrawFrame(item.model, item.frame);
		}

		item.material->Unapply();
	}
}