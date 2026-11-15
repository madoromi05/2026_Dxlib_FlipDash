// 責務: プレイヤーと敵の衝突判定・ダメージ処理を担う。
//   - プレイヤーと敵のAABB重複を判定する
//   - 踏みつけ条件（落下中・敵の中心より上）を判定する
//   - 踏みつけ時はダメージをサーバーへ通知またはローカルへ適用する
//   - 被ダメージ時はゲームオーバーかどうかを返す
#pragma once
#include "Character/Player/PlayerCharacter.h"
#include "Character/Enemy/EnemyCharacter.h"
#include "Network/NetworkClient.h"
#include <vector>
#include <memory>

class StompHandler
{
public:
	StompHandler();
	~StompHandler();

	struct HitStompResult
	{
		bool gameOver = false;
		bool hitOccurred = false;
		bool playerDamaged = false;
	};

	// 衝突判定・ダメージ処理を行う。
	// client が nullptr の場合はシングルプレイとして処理する。
	HitStompResult Update(
		PlayerCharacter& player,
		std::vector<std::unique_ptr<EnemyCharacter>>& enemies,
		NetworkClient* client );

private:
	int m_seStompHandle = -1;
};
