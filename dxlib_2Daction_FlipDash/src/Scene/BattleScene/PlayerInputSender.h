// 責務: 自プレイヤーの入力を毎フレームサーバーへ送信する。
//   - プレイヤーの移動・ジャンプ・重力方向をサーバーへ送信する
//   - 前フレームとの差分からトリガー入力を検出する
#pragma once
#include "Network/NetworkClient.h"
#include "Character/Player/PlayerCharacter.h"

class PlayerInputSender
{
public:
	PlayerInputSender() = default;

	void Update(
		NetworkClient& client,
		int playerId,
		const PlayerCharacter& player );

private:
	// チャタリング防止用
	bool m_prevJump = false;
	bool m_prevGravityUp = false;
	bool m_prevGravityDown = false;

	struct InputSnapshot {
		bool isRightPressed, isLeftPressed;
		float x, y;
		bool isFacingLeft, isGrounded, isGravityUp, isBouncing, isMoving;
		bool isGoalReached;
		bool operator==( const InputSnapshot& ) const = default;
	};
	InputSnapshot m_prevSnapshot {};
};
