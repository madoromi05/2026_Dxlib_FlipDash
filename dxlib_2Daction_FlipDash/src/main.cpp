#include <DxLib.h>
#include "Scene/SceneChanger.h"
#include "ScreenSizeManager.h"
#include "ResourceArchive.h"
#include <chrono>

int WINAPI WinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance,
    _In_ LPSTR lpCmdLine, _In_ int nCmdShow)
{
#ifndef _DEBUG
	SetOutApplicationLogValidFlag(FALSE);	//DxLib_Log.txt）を生成しない（Releaseのみ）
#endif
	ScreenSizeManager screenSizeManager;
	screenSizeManager.SetupPreInit();          // DxLib設定
	SetWaitVSyncFlag( FALSE );
	ResourceArchive::Setup();                  // 画像の DX アーカイブ設定
	if (DxLib_Init() == -1) { return -1; }
	if (!screenSizeManager.SetupPostInit()) {  // スクリーン作成
		DxLib_End();
		return -1;
	}

    try {
		constexpr float kFixedDeltaTime = 1.0f / 60.0f;
		constexpr float kMaxDeltaTime = 0.05f;
		auto sceneChanger = std::make_unique<SceneChanger>();
		auto prevTime = std::chrono::steady_clock::now();
		float accumulator = 0.0f;

		while (ProcessMessage() == 0)
		{
			// 固定タイムステップ
			auto now = std::chrono::steady_clock::now();
			float elapsed = std::chrono::duration<float>( now - prevTime ).count();
			prevTime = now;
			// クランプ処理
			if (elapsed > kMaxDeltaTime) elapsed = kMaxDeltaTime;

			accumulator += elapsed;

			// 蓄積時間が固定ステップ分たまるたびにUpdateを呼ぶ。
			while (accumulator >= kFixedDeltaTime)
			{
				sceneChanger->Update( kFixedDeltaTime, screenSizeManager );
				accumulator -= kFixedDeltaTime;
			}
			screenSizeManager.EndDraw();
			screenSizeManager.BeginDraw();
			sceneChanger->Draw(screenSizeManager );
		}
    }
    catch (const std::exception& e) {
        MessageBoxA(NULL, e.what(), "致命的なエラー", MB_OK | MB_ICONERROR);
    }
	
    DxLib_End();

    return 0;
}
