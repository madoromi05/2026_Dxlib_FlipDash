#include "EnemySynchronizer.h"
#include "Scene/BattleScene/Character/Enemy/EnemySlimeCharacter.h"
#include "Scene/BattleScene/Character/Enemy/EnemyGhostCharacter.h"

std::vector<std::unique_ptr<EnemyCharacter>> EnemySynchronizer::InitializeEnemies(
	const EnemyInitData& data ) const
{
	std::vector<std::unique_ptr<EnemyCharacter>> enemies;
	enemies.reserve( data.enemies.size() );

	for (const auto& entry : data.enemies)
	{
		std::unique_ptr<EnemyCharacter> enemy;
		// enemyType 0 = Slime, 1 = Ghost
		if (entry.enemyType == 0)
			enemy = std::make_unique<EnemySlimeCharacter>();
		else
			enemy = std::make_unique<EnemyGhostCharacter>();

		enemy->Initialize( entry.x, entry.y, entry.hp, entry.enemyId );
		enemies.push_back( std::move( enemy ) );
	}
	return enemies;
}

void EnemySynchronizer::ApplyEnemyStates(
	const GameStateData& state,
	std::vector<std::unique_ptr<EnemyCharacter>>& enemies ) const
{
	for (const auto& enemyData : state.enemies)
	{
		for (auto& enemy : enemies)
		{
			if (enemy->GetEnemyId() != enemyData.enemyId) continue;

			if (enemy->GetHp() != enemyData.hp || ( enemyData.isDead && !enemy->IsDead() ))
			{
				enemy->SyncHpFromServer( enemyData.hp );
			}
			break;
		}
	}
}


void EnemySynchronizer::GestEnemyPositions(
	const GameStateData& state,
	std::vector<std::unique_ptr<EnemyCharacter>>& enemies ) const
{
	for (const auto& enemyData : state.enemies)
	{
		for (auto& enemy : enemies)
		{
			if (enemy->GetEnemyId() != enemyData.enemyId) continue;
			enemy->SetPosition( enemyData.x, enemyData.y );
			enemy->SetAlerting( enemyData.isAlerting );
			break;
		}
	}
}
