#pragma once
#include "Scene/BattleScene/Character/Enemy/EnemyCharacter.h"
#include <random>
#include <vector>
#include <memory>

class Map;

// 敵キャラクターの生成・初期化を一括して担うクラス。
// BattleScene が具体的な敵クラスに依存しないよう、
// 敵の種類・生成数・スポーン座標の解決をここに集約する。
class EnemySpawner
{
public:
	// map のスポーン座標を元に全種類の敵を生成して返す。
	std::vector<std::unique_ptr<EnemyCharacter>> Spawn( const Map& map, std::mt19937& gen );

private:
	static constexpr int kSlimeSpawerCount = 3;
	static constexpr int kGhostSpawerCount = 3;
};
