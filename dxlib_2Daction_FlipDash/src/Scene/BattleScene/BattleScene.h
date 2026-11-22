#pragma once
#include "Scene/IScene.h"
#include "Character/Player/PlayerCharacter.h"
#include "Character/Enemy/EnemyCharacter.h"
#include "Camera/Camera.h"
#include "DrawInterface/DrawableList.h"
#include "Network/NetworkClient.h"
#include "Map/Map.h"
#include "Scene/BattleScene/Character/Enemy/HostEnemySynchronizer.h"
#include "Scene/BattleScene/Character/Enemy/EnemySynchronizer.h"
#include "PlayerInputSender.h"
#include "Scene/MultiScene/RemotePlayerManager.h"
#include "StompHandler.h"
#include <memory>

class BattleScene : public IScene {
public:
    BattleScene();
    ~BattleScene() override;

	void Initialize( const NetworkContext& networkContext ) override;
	void Update( SceneChanger* sceneChanger, float deltaTime,
		const ScreenSizeManager&, NetworkContext&, InputHandler& ) override;
	void Draw( const ScreenSizeManager& screenSizeManager ) override;
	void Finalize() override;

private:
	// マルチ時の入力送信・GameState受信処理。
	void UpdateNetwork( NetworkContext& networkContext );
	void UpdateEnemies( float deltaTime );
	void BuildDrawList();
	std::vector<EnemyCharacter::PlayerPosition> BuildPlayerPositions() const;

	std::unique_ptr<PlayerCharacter>             m_player;
	std::vector<std::unique_ptr<EnemyCharacter>> m_enemies;
	std::unique_ptr<Map>                         m_map;
	DrawableList                                 m_drawableList;
	Camera                                       m_camera;

	// サーバーから受信した最新のゲーム状態。
	GameStateData m_latestGameState;

	// 自分のプレイヤーID（NetworkContext.playerIdと同じ値）。
	int m_myPlayerId = -1;

	bool m_isHost = false;
	bool m_enemiesInitialized = false;
	bool m_isMultiplayer = false;

	const NetworkContext* m_networkContext = nullptr;

	HostEnemySynchronizer  m_hostSync;
	EnemySynchronizer	   m_guestSync;
	PlayerInputSender      m_inputSender;
	RemotePlayerManager    m_remotePlayerManager;
	StompHandler           m_stompHandler;

	int m_hitstopTimer = 0;
	int m_bgmHandle = -1;
	uint32_t m_mapSeed = 0;
	static constexpr int kHitstopFrames = 5;
};
