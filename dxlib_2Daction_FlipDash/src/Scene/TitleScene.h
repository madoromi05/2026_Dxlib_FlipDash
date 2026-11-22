#pragma once
#include "IScene.h"
#include "Input/InputHandler.h"
#include <DxLib.h>
#include <array>

// タイトル画面。シングル／マルチの選択をキーボードとマウスで操作できる。
class TitleScene : public IScene
{
public:
	void Initialize( const NetworkContext& /*networkContext*/ ) override;
	void Update( SceneChanger* sceneChanger, float deltaTime,
		const ScreenSizeManager&, NetworkContext& , InputHandler& input ) override;
	void Draw( const ScreenSizeManager& ) override;
	void Finalize() override;


private:
	static constexpr int kItemCount		= 3;
	static constexpr int kItemSingle	= 0;
	static constexpr int kItemMulti		= 1;
	static constexpr int kItemExit		= 2;

	// ボタン矩形（左上XY・幅・高さ）
	static constexpr int kBtnW = 240;
	static constexpr int kBtnH = 60;
	static constexpr int kBtnX = 280;
	static constexpr int kBtnSingleY = 320;
	static constexpr int kBtnMultiY = 420;
	static constexpr int kBtnExitY = 520;

	int  m_selectedIndex = 0;
	int  m_bgmHandle = -1;

	static bool IsMouseOver( int itemIndex, const ScreenSizeManager& screenSizeManager );
	static bool IsInsideBtn( int mx, int my, int btnY );
};
