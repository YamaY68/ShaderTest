#include <DxLib.h>
#include "ScreenUtil.h"

namespace sk
{
	namespace
	{
		constexpr int NUM_VERTEX = 4;
		constexpr int NUM_INDEX = 6;
		constexpr int NUM_POLYGON = 2;
	}

	void SetDrawScreenKeepCamera(int screen)
	{
		MATRIX view = GetCameraViewMatrix();
		MATRIX proj = GetCameraProjectionMatrix();

		SetDrawScreen(screen);

		SetCameraViewMatrix(view);
		SetupCamera_ProjectionMatrix(proj);
	}

	void DrawFullscreenQuad(int pixelShader, int srcGraph, int width, int height)
	{
		float w = static_cast<float>(width);
		float h = static_cast<float>(height);

		/*
			0-----1
			|     |
			|     |
			3-----2
		*/
		VERTEX2DSHADER v[NUM_VERTEX];
		for (int i = 0; i < NUM_VERTEX; i++)
		{
			v[i].rhw = 1.0f;
			v[i].dif = GetColorU8(255, 255, 255, 255);
			v[i].spc = GetColorU8(255, 255, 255, 255);
			v[i].su = 0.0f;
			v[i].sv = 0.0f;
		}

		// 左上
		v[0].pos = VGet(0.0f, 0.0f, 0.0f);
		v[0].u = 0.0f;
		v[0].v = 0.0f;

		// 右上
		v[1].pos = VGet(w, 0.0f, 0.0f);
		v[1].u = 1.0f;
		v[1].v = 0.0f;

		// 右下
		v[2].pos = VGet(w, h, 0.0f);
		v[2].u = 1.0f;
		v[2].v = 1.0f;

		// 左下
		v[3].pos = VGet(0.0f, h, 0.0f);
		v[3].u = 0.0f;
		v[3].v = 1.0f;

		// 0-1-3 と 1-2-3 の2枚の三角形
		WORD idx[NUM_INDEX] = { 0, 1, 3, 1, 2, 3 };

		// シェーダーと画像をセットして描く
		SetUsePixelShader(pixelShader);
		SetUseTextureToShader(0, srcGraph);

		DrawPolygonIndexed2DToShader(v, NUM_VERTEX, idx, NUM_POLYGON);

		// 後始末
		SetUseTextureToShader(0, -1);
		SetUsePixelShader(-1);
	}

	int MakeFloatScreen(int width, int height, int bitDepth, int channels)
	{
		SetDrawValidFloatTypeGraphCreateFlag(TRUE);
		SetCreateDrawValidGraphChannelNum(channels);
		SetCreateGraphChannelBitDepth(bitDepth);

		int screen = MakeScreen(width, height, FALSE);

		// 設定を元に戻す（戻さないと、この後に作るスクリーンも小数になる）
		SetDrawValidFloatTypeGraphCreateFlag(FALSE);
		SetCreateDrawValidGraphChannelNum(0);
		SetCreateGraphChannelBitDepth(0);

		return screen;
	}
}