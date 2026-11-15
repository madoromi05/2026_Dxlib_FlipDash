#pragma once
#include "Scene/BattleScene/Character/Animation/AnimationController.h"
#include "Scene/BattleScene/Character/Player/PlayerAnimState.h"

// アニメーション更新に必要な状態をまとめた構造体。
// bool を羅列した引数ミスを防ぐために専用の構造体にまとめる。
struct PlayerAnimInput
{
	bool  isGrounded = false;
	bool  isBouncing = false;
	bool  isFallingInGravity = false;
	float horizontalSpeed = 0.0f;
	bool  isFacingLeft = false;
	bool  isGravityUp = false;
	bool  isDamaged = false;
};

// PlayerCharacter と RemotePlayerRenderer で共通するアニメーション処理を担うクラス。
// アニメーション設定の初期化・状態遷移・描画を一括して管理する。
// 使い方: Initialize() → 毎フレーム Update(input) → Draw()
class PlayerAnimationComponent
{
public:
	PlayerAnimationComponent() = default;
	void Initialize();
	void Update( const PlayerAnimInput& input );
	void Draw( float x, float y, const PlayerAnimInput& input ) const;

private:
	void UpdateAnimationState( const PlayerAnimInput& input );

	AnimationController<PlayerAnimState> m_animController;

	static constexpr int kDrawWidth = 128;
	static constexpr int kDrawHeight = 128;
};
