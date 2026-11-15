#include "SceneChanger.h"
#include "Scene/BattleScene/BattleScene.h"
#include "GameClearScene.h"
#include "TitleScene.h"
#include "Scene/MultiScene/MultiMenuScene.h"

SceneChanger::SceneChanger() : m_currentScene(nullptr) {
	m_networkContext.LoadServerConfig( "server_config.json" );
    ChangeScene(SceneType::Title);
}

SceneChanger::~SceneChanger() {
    if (m_currentScene != nullptr) {
        m_currentScene->Finalize();
    }
}

void SceneChanger::ChangeScene(SceneType nextScene) {
    if (m_currentScene != nullptr) {
        m_currentScene->Finalize();
        m_currentScene.reset();
    }

    // 次のシーンを生成（ここで分岐）
	switch (nextScene) {
	case SceneType::Title:
		// タイトルに戻る際はネットワーク接続を切断してリセットする。
		if (m_networkContext.client)
		{
			m_networkContext.client->Disconnect();
			m_networkContext.client.reset();
		}
		m_networkContext.roomId.clear();
		m_networkContext.playerId = -1;
		m_currentScene = std::make_unique<TitleScene>();
		break;
	case SceneType::MultiMenu:
		m_currentScene = std::make_unique<MultiMenuScene>();
		break;
	case SceneType::Battle:
		m_currentScene = std::make_unique<BattleScene>();
		break;
	case SceneType::GameClear:
		m_currentScene = std::make_unique<GameClearScene>();
		break;
default:
		break;
	}

    if (m_currentScene != nullptr) {
        m_currentScene->Initialize( m_networkContext );
    }
}

void SceneChanger::Update( float deltaTime, const ScreenSizeManager& screenSizeManager )
{
	m_input.Update();
	if (m_currentScene != nullptr)
	{
		m_currentScene->Update( this, deltaTime, screenSizeManager, m_networkContext, m_input );
	}
}

void SceneChanger::Draw( const ScreenSizeManager& screenSizeManager ) {
	if (m_currentScene != nullptr) {
		m_currentScene->Draw( screenSizeManager );
	}
}
