#pragma once
#include "Network/NetworkClient.h"
#include "Scene/BattleScene/Character/Enemy/EnemyCharacter.h"
#include <vector>
#include <memory>

// 責務: ホストが敵情報をサーバーへ送信する。
//   - 敵のInitEntryリストを構築する
//   - ゲスト接続直後の一定フレーム間、EnemyInitを再送信する
//   - 毎フレーム敵の座標・向きをサーバーへ送信する
class HostEnemySynchronizer
{
public:
	HostEnemySynchronizer() = default;

	void Update(
		NetworkClient& client,
		const std::vector<std::unique_ptr<EnemyCharacter>>& enemies ,
		int currentPlayerCount);
private:
	void SendEnemyInit(
		NetworkClient& client,
		const std::vector<std::unique_ptr<EnemyCharacter>>& enemies );

	void SendEnemyPositions(
		NetworkClient& client,
		const std::vector<std::unique_ptr<EnemyCharacter>>& enemies );

	// EnemyInitを再送するフレーム数。
	static constexpr int kEnemyInitResendFrames = 60;

	struct EnemySnapshot { float x, y; bool isFacingLeft, isAlerting; };
	std::unordered_map<int, EnemySnapshot> m_prevEnemyState;
	static constexpr float kPosTolerance = 0.5f;
	// 送信済みフレーム数。kEnemyInitResendFrames に達したら送信を止める。
	int m_sentFrames = 0;
	int m_prevPlayerCount = 0;
};
