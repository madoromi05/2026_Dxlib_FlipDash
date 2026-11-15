#include "EnemySpawner.h"
#include "Scene/BattleScene/map/Map.h"
#include "Scene/BattleScene/Character/Enemy/EnemySlimeCharacter.h"
#include "Scene/BattleScene/Character/Enemy/EnemyGhostCharacter.h"

std::vector<std::unique_ptr<EnemyCharacter>> EnemySpawner::Spawn( const Map& map, std::mt19937& gen )
{
	std::vector<std::unique_ptr<EnemyCharacter>> enemies;
	int nextEnemyId = 0;

	auto spawnFromTiles = [&](
		const std::vector<std::pair<int, int>>& candidates,
		int count,
		auto factory  // 敵を生成するラムダ
		) {
			std::vector<std::pair<int, int>> shuffled = candidates;
			std::shuffle( shuffled.begin(), shuffled.end(), gen );
			const int actualCount = (std::min)( count, static_cast< int >( shuffled.size() ) );
			for (int i = 0; i < actualCount; ++i) {
				factory( shuffled[i].first, shuffled[i].second );
			}
		};

	spawnFromTiles(
		map.GetGroundCandidateTiles(), kSlimeSpawerCount,
		[&]( int tileX, int tileY ) {
			const float pixelX = tileX * stage_information::kMapGridSize
				+ stage_information::kMapGridSize / 2.0f;
			const float pixelY = tileY * stage_information::kMapGridSize
				- ( EnemySlimeCharacter::kColliderOffsetY
					+ EnemySlimeCharacter::kColliderHeight );
			auto enemy = std::make_unique<EnemySlimeCharacter>();
			enemy->Initialize( pixelX, pixelY, /*hp=*/ 3, nextEnemyId++ );
			enemies.push_back( std::move( enemy ) );
		}
	);

	spawnFromTiles(
		map.GetAirCandidateTiles(), kGhostSpawerCount,
		[&]( int tileX, int tileY ) {
			const float pixelX = tileX * stage_information::kMapGridSize
				+ stage_information::kMapGridSize / 2.0f;
			const float pixelY = tileY * stage_information::kMapGridSize
				- ( EnemyGhostCharacter::kColliderOffsetY
					+ EnemyGhostCharacter::kColliderHeight / 2.0f );
			auto enemy = std::make_unique<EnemyGhostCharacter>();
			enemy->Initialize( pixelX, pixelY, /*hp=*/ 3, nextEnemyId++ );
			enemies.push_back( std::move( enemy ) );
		}
	);
	return enemies;
}
