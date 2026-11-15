#pragma once
#include "IScene.h"

// ゲームクリア時に表示する仮シーン。
// GAME CLEAR テキストを表示するのみ。
class GameClearScene : public IScene {
public:
	void Initialize( const NetworkContext& /*networkContext*/ ) override;
	void Update( SceneChanger*, float, const ScreenSizeManager&, NetworkContext&, InputHandler& ) override;
	void Draw( const ScreenSizeManager& ) override;
	void Finalize() override;

private:
	int m_bgmHandle = -1;
	static constexpr int kBtnW = 240;
	static constexpr int kBtnH = 60;
	static constexpr int kBtnX = 280;
	static constexpr int kBtnTitleY = 420;
};
