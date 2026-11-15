#pragma once
#include <memory>
#include "IScene.h"
#include "ScreenSizeManager.h"
#include "Network/NetworkContext.h"

class SceneChanger {
public:
    SceneChanger();
    ~SceneChanger();

    // シーンを変更するメソッド
    void ChangeScene(SceneType nextScene);

    // 現在のシーンの更新と描画を呼ぶ
    void Update(float deltaTime, const ScreenSizeManager& screenSizeManager );
    void Draw(const ScreenSizeManager& screenSizeManager );
private:
	InputHandler m_input;
	std::unique_ptr<IScene> m_currentScene;
	// マルチプレイ時の接続情報。シングルプレイ時は client が nullptr。
	NetworkContext m_networkContext;
};
