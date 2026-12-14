#pragma once

namespace sk
{
	// 描き先を切り替える（SetDrawScreen でリセットされるカメラを保つ）
	// ShaderKit の中で描き先を切り替えるときは、必ずこれを使う
	void SetDrawScreenKeepCamera(int screen);

	// 画面全体の四角形を描く
	// pixelShader：使うピクセルシェーダー
	// srcGraph   ：t0 に渡す画像（スクリーンでもよい）
	// width, height：描く大きさ（ふつうは画面の大きさ）
	// ※描き先は先に SetDrawScreenKeepCamera で決めておく
	// ※シェーダー用の定数バッファは、呼ぶ前にセットしておく
	void DrawFullscreenQuad(int pixelShader, int srcGraph, int width, int height);

	// 小数のスクリーンを作る
	// bitDepth：16 か 32（32 の方が細かいが、メモリを2倍使う）
	// channels：1 か 4（1 なら r だけ。距離など、数が1つで足りるとき用）
	// 失敗したら -1
	int MakeFloatScreen(int width, int height, int bitDepth = 16, int channels = 4);
}