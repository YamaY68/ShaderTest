#include <DxLib.h>
#include "ScreenUtil.h"

namespace sk
{
	void SetDrawScreenKeepCamera(int screen)
	{
		MATRIX view = GetCameraViewMatrix();
		MATRIX proj = GetCameraProjectionMatrix();

		SetDrawScreen(screen);

		SetCameraViewMatrix(view);
		SetupCamera_ProjectionMatrix(proj);
	}
}