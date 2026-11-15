#include "HostEnemySynchronizer.h"
#include "Scene/BattleScene/Character/Enemy/EnemySlimeCharacter.h"


void HostEnemySynchronizer::Update(
	NetworkClient& client,
	const std::vector<std::unique_ptr<EnemyCharacter>>& enemies ,
	int currentPlayerCount)
{
	if (currentPlayerCount > m_prevPlayerCount)
	{
		m_sentFrames = 0;
	}
	m_prevPlayerCount = currentPlayerCount;

	if (m_sentFrames < kEnemyInitResendFrames)
	{
		SendEnemyInit(client, enemies);
		++m_sentFrames;
	}
	SendEnemyPositions(client, enemies);
}

void HostEnemySynchronizer::SendEnemyInit(
	NetworkClient& client,
	const std::vector<std::unique_ptr<EnemyCharacter>>& enemies )
{
	std::vector<EnemyInitEntry> entries;
	entries.reserve( enemies.size() );

	for (const auto& enemy : enemies)
	{
		EnemyInitEntry entry;
		entry.enemyId = enemy->GetEnemyId();
		// dynamic_castでSlime/Ghostを判別してenemyTypeを決める。
		entry.enemyType = dynamic_cast< const EnemySlimeCharacter* >( enemy.get() ) ? 0 : 1;
		entry.x = enemy->GetX();
		entry.y = enemy->GetY();
		entry.hp = enemy->GetHp();
		entries.push_back( entry );
	}
	client.SendEnemyInit( entries );
}

void HostEnemySynchronizer::SendEnemyPositions(
	NetworkClient& client,
	const std::vector<std::unique_ptr<EnemyCharacter>>& enemies )
{
	std::vector<EnemyPositionEntry> entries;
	for (const auto& enemy : enemies)
	{
		if (enemy->IsDead()) continue;
		const int id = enemy->GetEnemyId();
		const float x = enemy->GetX(), y = enemy->GetY();
		const bool fl = enemy->IsFacingLeft(), al = enemy->IsAlerting();
		auto it = m_prevEnemyState.find( id );
		if (it != m_prevEnemyState.end())
		{
			const auto& prev = it->second;
			// 変化量が閾値以下かつboolも同じなら送らない
			if (std::abs( x - prev.x ) < kPosTolerance &&
				std::abs( y - prev.y ) < kPosTolerance &&
				fl == prev.isFacingLeft && al == prev.isAlerting)
			{
				continue;
			}
		}
		EnemyPositionEntry entry;
		entry.enemyId = id; entry.x = x; entry.y = y;
		entry.isFacingLeft = fl; entry.isAlerting = al;
		entries.push_back( entry );
		m_prevEnemyState[id] = {x, y, fl, al};
	}
	if (!entries.empty())
		client.SendEnemyPositions( entries );
}
