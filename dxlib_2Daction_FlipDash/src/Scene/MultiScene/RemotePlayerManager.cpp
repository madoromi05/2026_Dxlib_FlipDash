#include "RemotePlayerManager.h"
#include <unordered_set>

void RemotePlayerManager::ApplyGameState(
	const GameStateData& state,
	int myPlayerId )
{
	//GameStateに含まれるIDを収集
	std::unordered_set<int> activeIds;
	for (const auto& playerData : state.players)
	{
		if (playerData.playerId == myPlayerId) continue;
		if (playerData.isGoalReached) continue;
		activeIds.insert( playerData.playerId );

		// 初めて受信したプレイヤーはRendererを生成して初期化する。
		if (m_remotePlayers.find( playerData.playerId ) == m_remotePlayers.end())
		{
			m_remotePlayers[playerData.playerId].Initialize();
		}
		m_remotePlayers[playerData.playerId].ApplyState( playerData );
	}

	for (auto it = m_remotePlayers.begin(); it != m_remotePlayers.end(); )
	{
		if (activeIds.find( it->first ) == activeIds.end())
			it = m_remotePlayers.erase( it );
		else
			++it;
	}
}

void RemotePlayerManager::Update( float deltaTime )
{
	for (auto& [id, renderer] : m_remotePlayers)
	{
		renderer.Update( deltaTime );
	}
}

void RemotePlayerManager::Draw( float cameraX, float cameraY ) const
{
	for (const auto& [id, renderer] : m_remotePlayers)
	{
		renderer.Draw( cameraX, cameraY );
	}
}

void RemotePlayerManager::RemovePlayer( int playerId )
{
	m_remotePlayers.erase( playerId );
}

std::vector<EnemyCharacter::PlayerPosition> RemotePlayerManager::BuildPlayerPositions() const
{
	std::vector<EnemyCharacter::PlayerPosition> positions;
	positions.reserve( m_remotePlayers.size() );

	for (const auto& [id, renderer] : m_remotePlayers)
	{
		positions.push_back( {renderer.GetCurrentX(), renderer.GetCurrentY(), id} );
	}
	return positions;
}
