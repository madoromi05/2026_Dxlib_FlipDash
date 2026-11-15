// 責務: 他プレイヤーの状態管理と描画を担う。
//   - サーバーから受け取った状態を各RemotePlayerRendererへ反映する
//   - 毎フレームRemotePlayerRendererを更新する
//   - RemotePlayerRendererを描画する
//   - 敵AIへ渡すリモートプレイヤー座標リストを提供する
#pragma once
#include "Network/RemotePlayerRenderer.h"
#include "Network/NetworkMessage.h"
#include "Scene/BattleScene/Character/Enemy/EnemyCharacter.h"
#include <unordered_map>
#include <string>
#include <vector>

class RemotePlayerManager
{
public:
	RemotePlayerManager() = default;

	// サーバーから受け取った最新GameStateを反映する。
	// myPlayerId に一致するプレイヤーはスキップする。
	void ApplyGameState(
		const GameStateData& state,
		int myPlayerId );

	// 補間更新を行う。
	void Update( float deltaTime );
	void Draw( float cameraX, float cameraY ) const;

	// 敵AIへ渡す座標リストを構築して返す。
	std::vector<EnemyCharacter::PlayerPosition> BuildPlayerPositions() const;

	void RemovePlayer( int playerId );

private:
	std::unordered_map<int, RemotePlayerRenderer> m_remotePlayers;
};
