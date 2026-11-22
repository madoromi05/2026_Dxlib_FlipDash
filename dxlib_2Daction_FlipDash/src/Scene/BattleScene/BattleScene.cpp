#include "Character/Enemy/EnemyCharacter.h"
#include "Collider/AabbCollider.h"
#include "Character/Enemy/EnemySpawner.h"
#include "BattleScene.h"
#include "Scene/SceneChanger.h"
#include "Network/NetworkContext.h"
#include "Map/StageInformation.h"
#include "DxLib.h"
#include "SoundPath.h"
#include <random>
#include <cstdio>

BattleScene::BattleScene()
	: m_player( nullptr )
	, m_map( nullptr )
{}

BattleScene::~BattleScene()
{
	BattleScene::Finalize();	// デストラクタ中は仮想呼び出しが効かないため、呼ぶ先を明示する
}

void BattleScene::Initialize( const NetworkContext& networkContext )
{
	// ----- 共通初期化 -----
	m_map = std::make_unique<Map>();

	const unsigned int seed = networkContext.IsMultiplayer()
		? networkContext.mapSeed
		: std::random_device {}( );
	m_mapSeed = seed;
	m_map->Initialize( seed );

	m_player = std::make_unique<PlayerCharacter>();
	m_player->Initialize( m_map.get() );

#ifdef _DEBUG
	{
		char dbgBuf[512];
		std::snprintf( dbgBuf, sizeof( dbgBuf ),
			"[BattleScene::Init] seed=%u  isHost=%d  isMulti=%d  playerId=%d\n"
			"  mapStart tile(%d,%d)  px(%d,%d)\n"
			"  mapGoal  tile(%d,%d)  px(%d,%d)\n"
			"  playerSpawn px(%.0f, %.0f)\n",
			seed,
			(int)networkContext.isHost,
			(int)networkContext.IsMultiplayer(),
			networkContext.playerId,
			m_map->GetStartX(), m_map->GetStartY(),
			m_map->GetStartX() * stage_information::kMapGridSize,
			m_map->GetStartY() * stage_information::kMapGridSize,
			m_map->GetGoalX(),  m_map->GetGoalY(),
			m_map->GetGoalX()  * stage_information::kMapGridSize,
			m_map->GetGoalY()  * stage_information::kMapGridSize,
			(float)m_player->GetX(), (float)m_player->GetY() );
		OutputDebugStringA( dbgBuf );
	}
#endif

	m_camera.Initialize(
		stage_information::kCameraWidth,
		stage_information::kCameraHeight );

	m_latestGameState = {};

	m_bgmHandle = LoadSoundMem( SoundPath::BGM::kBattle );
	if (m_bgmHandle != -1)
	{
		ChangeVolumeSoundMem( SoundPath::Volume::kBGM, m_bgmHandle );
		PlaySoundMem( m_bgmHandle, DX_PLAYTYPE_LOOP, TRUE );
	}
#ifdef _DEBUG
	else
	{
		OutputDebugStringA( "[BattleScene] BGM load failed: Sound/bgm_battle.wav\n" );
	}
#endif

	// ----- シングルプレイ -----
	if (!networkContext.IsMultiplayer())
	{
		std::mt19937 gen( seed );
		EnemySpawner spawner;
		m_enemies = spawner.Spawn( *m_map, gen );
		m_enemiesInitialized = true;
		return;
	}

	// ----- マルチプレイ -----
	m_isHost = networkContext.isHost;
	m_isMultiplayer = true;
	m_networkContext = &networkContext;
	m_enemiesInitialized = false;

	NetworkClient& client = *networkContext.client;

	client.OnGameState = [this]( const GameStateData& state )
		{
			m_latestGameState = state;
		};

	//ホスト
	if (m_isHost)
	{
		std::mt19937 gen( seed );
		EnemySpawner spawner;
		m_enemies = spawner.Spawn( *m_map, gen );
		m_enemiesInitialized = true;
		return;
	}

	// ゲスト
	// ゲストはホストの EnemyInit まで敵を生成しない（ID・体数をサーバーと一致させる）。
	m_enemies.clear();
	if (auto pending = client.ConsumePendingEnemyInit())
	{
		m_enemies = m_guestSync.InitializeEnemies( *pending );
		m_enemiesInitialized = true;
	}
	else
	{
		client.OnEnemyInit = [this]( const EnemyInitData& data )
			{
				if (!m_enemiesInitialized)
				{
					m_enemies = m_guestSync.InitializeEnemies( data );
					m_enemiesInitialized = true;
				}
			};
	}
}

void BattleScene::Update(
	SceneChanger* sceneChanger, float deltaTime,
	const ScreenSizeManager& /*screenSizeManager*/, NetworkContext& networkContext , InputHandler& /*input*/ )
{
	// マルチプレイ
	if (networkContext.IsMultiplayer())
	{
		m_myPlayerId = networkContext.playerId;
		UpdateNetwork( networkContext );
		m_remotePlayerManager.Update( deltaTime );
	}

	// 共通
	if (m_hitstopTimer > 0)
	{
		--m_hitstopTimer;
	}
	else
	{
		if (m_player != nullptr)
			m_player->Update( m_map.get(), deltaTime );

		UpdateEnemies( deltaTime );
		if (m_player != nullptr)
		{
			NetworkClient* client = networkContext.IsMultiplayer()
				? networkContext.client.get()
				: nullptr;

			const auto hitstompResult = m_stompHandler.Update( *m_player, m_enemies, client );
			if (hitstompResult.hitOccurred)
				m_hitstopTimer = kHitstopFrames;
			if (hitstompResult.playerDamaged)
				m_camera.StartShake( 8.0f, 12 );
		}
	}

	if (m_player != nullptr)
	{
		const float playerX = static_cast< float >( m_player->GetX() );
		const float playerY = static_cast< float >( m_player->GetY() );
		m_camera.Update( playerX, playerY, m_map->GetMapBounds() );

		// Goal check
		if (!m_player->IsGoalReached()
			&& m_map->IsPlayerTouchingGoal( m_player->GetMovement().GetBodyCollider() ))
		{
			m_player->SetGoalReached();
			if (networkContext.IsMultiplayer() && networkContext.client)
			{
				const auto& mv = m_player->GetMovement();
				networkContext.client->SendInput(
					networkContext.playerId,
					false, false, false, false, false,
					mv.GetX(), mv.GetY(),
					mv.IsFacingLeft(), mv.IsGrounded(),
					mv.GetGravityDirection() == GravityDirection::Up,
					m_player->IsBouncing(), false,
					/*isGoalReached=*/true );
				networkContext.client->SendLeaveRoom();
			}
			sceneChanger->ChangeScene( SceneType::GameClear );
			return;
		}
	}

	m_map->Update();
}

void BattleScene::UpdateEnemies( float deltaTime )
{
	if (!m_enemiesInitialized) return;

	const auto playerPositions = BuildPlayerPositions();

	for (auto it = m_enemies.begin(); it != m_enemies.end(); )
	{
		if (( *it )->IsDead())
		{
			it = m_enemies.erase( it );
			continue;
		}

		// ----- ホスト：移動計算を行い、結果をサーバー経由で同期する -----
		if (!m_isMultiplayer || m_isHost)
		{
			( *it )->Update( m_map.get(), playerPositions, deltaTime );
		}
		//  -----ゲスト：アニメーション・死亡判定のみ行う -----
		// 座標は ApplyEnemyStates() でサーバーから受け取った値を使う。
		else
		{
			( *it )->UpdateRemote( deltaTime );
		}
		++it;
	}
}

void BattleScene::UpdateNetwork(NetworkContext& networkContext)
{
	NetworkClient& client = *networkContext.client;
	client.PollEvents();

	if (m_isHost)
	{
		// リモートプレイヤー数を渡して新規参加を検知させる。
		const int remoteCount = static_cast<int>(
			m_latestGameState.players.size());
		m_hostSync.Update(client, m_enemies, remoteCount);
	}

	// ゲストが敵未初期化の場合、pending から再試行する。
	if (!m_isHost && !m_enemiesInitialized)
	{
		if (auto pending = client.ConsumePendingEnemyInit())
		{
			m_enemies = m_guestSync.InitializeEnemies(*pending);
			m_enemiesInitialized = true;
		}
	}

	// 敵未初期化の間は状態反映をスキップする。
	if (m_enemiesInitialized)
	{
		m_guestSync.ApplyEnemyStates(m_latestGameState, m_enemies);
		if (!m_isHost)
		{
			m_guestSync.GestEnemyPositions(m_latestGameState, m_enemies);
		}
	}

	if (m_player != nullptr)
	{
		m_inputSender.Update(client, networkContext.playerId, *m_player);
	}

	m_remotePlayerManager.ApplyGameState(m_latestGameState, m_myPlayerId);

	// サーバーのisGoalReachedに依存せず、座標からゴール到達を判定して即削除する。
	for (const auto& playerData : m_latestGameState.players)
	{
		if (playerData.playerId == m_myPlayerId) continue;
		AabbCollider col( 60.0f, 90.0f, 34.0f, 40.0f );
		col.SetWorldPosition( playerData.x, playerData.y );
		if (m_map->IsPlayerTouchingGoal( col ))
		{
			m_remotePlayerManager.RemovePlayer( playerData.playerId );
		}
	}
}

void BattleScene::BuildDrawList()
{
	if (m_map != nullptr)
		m_map->RegisterTo( &m_drawableList );

	if (m_player != nullptr)
	{
		int zOrder = stage_information::kZOrderObjectBase + static_cast< int >( m_player->GetY() );
		m_drawableList.Add( m_player.get(), zOrder );
	}

	if (m_enemiesInitialized)
	{
		for (const auto& enemy : m_enemies)
		{
			int zOrder = stage_information::kZOrderObjectBase + static_cast< int >( enemy->GetY() );
			m_drawableList.Add( enemy.get(), zOrder );
		}
	}
}

void BattleScene::Draw( const ScreenSizeManager& screenSizeManager )
{
	if (m_map != nullptr)
		m_map->SetViewportWidth( screenSizeManager.GetLogicalWidth() );

	BuildDrawList();
	m_drawableList.DrawAll( m_camera.GetX(), m_camera.GetY() );
	m_remotePlayerManager.Draw( m_camera.GetX(), m_camera.GetY() );
#ifdef _DEBUG
	// --- 行0: seed / role / playerId ---
	DrawFormatString( 0, 80, GetColor( 255, 255, 0 ),
		_T( "seed:%u  isHost:%d  isMulti:%d  playerId:%d  enemies:%d(init:%d)" ),
		m_mapSeed, (int)m_isHost, (int)m_isMultiplayer, m_myPlayerId,
		(int)m_enemies.size(), (int)m_enemiesInitialized );

	// --- 行1: マップ スタート / ゴール ---
	if (m_map != nullptr)
	{
		DrawFormatString( 0, 100, GetColor( 255, 220, 0 ),
			_T( "mapStart tile(%d,%d) px(%d,%d)  goal tile(%d,%d) px(%d,%d)" ),
			m_map->GetStartX(), m_map->GetStartY(),
			m_map->GetStartX() * stage_information::kMapGridSize,
			m_map->GetStartY() * stage_information::kMapGridSize,
			m_map->GetGoalX(),  m_map->GetGoalY(),
			m_map->GetGoalX()  * stage_information::kMapGridSize,
			m_map->GetGoalY()  * stage_information::kMapGridSize );
	}

	// --- 行2: 自プレイヤー座標 ---
	if (m_player != nullptr)
	{
		DrawFormatString( 0, 120, GetColor( 0, 255, 128 ),
			_T( "player pos(%.1f, %.1f)" ),
			(float)m_player->GetX(), (float)m_player->GetY() );
	}

	// --- 行3〜: 敵座標（最大5体）---
	{
		int debugY = 140;
		for (int i = 0; i < (int)m_enemies.size() && i < 5; ++i)
		{
			DrawFormatString( 0, debugY, GetColor( 255, 140, 0 ),
				_T( "enemy[%d] pos(%.1f, %.1f)" ),
				i, m_enemies[i]->GetX(), m_enemies[i]->GetY() );
			debugY += 20;
		}
	}
#endif
}

void BattleScene::Finalize()
{
	if (m_networkContext != nullptr && m_networkContext->client)
	{
		m_networkContext->client->OnGameState = nullptr;
		m_networkContext->client->OnEnemyInit = nullptr;
	}

	if (m_bgmHandle != -1)
	{
		StopSoundMem( m_bgmHandle );
		DeleteSoundMem( m_bgmHandle );
		m_bgmHandle = -1;
	}

	m_player.reset();
	m_enemies.clear();
	m_map.reset();
}

std::vector<EnemyCharacter::PlayerPosition> BattleScene::BuildPlayerPositions() const
{
	std::vector<EnemyCharacter::PlayerPosition> positions;

	if (m_player != nullptr)
	{
		positions.push_back( {
			static_cast< float >( m_player->GetX() ),
			static_cast< float >( m_player->GetY() ),
			} );
	}

	if (m_networkContext != nullptr)
	{
		auto remotePositions = m_remotePlayerManager.BuildPlayerPositions();
		positions.insert( positions.end(), remotePositions.begin(), remotePositions.end() );
	}

	return positions;
}
