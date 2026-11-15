#pragma once
#include "Network/NetworkMessage.h"
#include "Scene/BattleScene/Character/Enemy/EnemyCharacter.h"
#include <vector>
#include <memory>

// 責務: ゲストがサーバーから受け取った敵情報をローカルに反映する。
//   - EnemyInitDataをもとに敵リストを生成する
//   - サーバーから受け取ったHP・座標を敵リストへ反映する
//   - 敵の死亡状態を同期する
// ゲストのみ使用する。ホスト側では呼ばないこと。
class EnemySynchronizer
{
public:
	EnemySynchronizer() = default;

	// EnemyInitDataをもとに敵リストを生成して返す。
	std::vector<std::unique_ptr<EnemyCharacter>> InitializeEnemies(
		const EnemyInitData& data ) const;

	// ホスト・ゲスト共通：サーバーのHPを反映する。
	void ApplyEnemyStates(
		const GameStateData& state,
		std::vector<std::unique_ptr<EnemyCharacter>>& enemies ) const;

	// ゲストのみ：サーバーから受け取った座標を反映する。
	void GestEnemyPositions(
		const GameStateData& state,
		std::vector<std::unique_ptr<EnemyCharacter>>& enemies ) const;
};
