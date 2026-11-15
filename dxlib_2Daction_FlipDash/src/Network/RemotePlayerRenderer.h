#pragma once
#include "Scene/BattleScene/Character/Player/PlayerAnimationComponent.h"
#include "Network/NetworkMessage.h"

// サーバーから受信した他プレイヤーの状態を補間しながら描画するクラス。
// 座標は受信するたびに目標値として設定し、毎フレーム現在座標を補間する。
class RemotePlayerRenderer
{
public:
	RemotePlayerRenderer();
	void Initialize();

	// サーバーから受信した状態を目標値として設定する。
	void ApplyState( const PlayerStateData& state );
	void Update( float deltaTime );
	void Draw( float cameraX, float cameraY ) const;

	int			GetPlayerId()  const { return m_playerId; }
	float		GetCurrentX()  const { return m_currentX; }
	float		GetCurrentY()  const { return m_currentY; }
private:
	int m_playerId = -1;
	std::string m_playerName;

	// 現在の描画座標（補間済み）
	float m_currentX;
	float m_currentY;

	// サーバーから受け取った目標座標
	float m_targetX;
	float m_targetY;

	bool m_isFacingLeft;
	bool m_isGrounded;
	bool m_isGravityUp;
	bool m_isBouncing;
	bool  m_isFallingInGravity;
	float m_horizontalSpeed;

	// リスポーン / ゴール状態
	int  m_hp            = 1;
	bool m_isRespawning  = false;
	int  m_blinkCounter  = 0;
	bool m_isGoalReached = false;

	// 補間速度。
	static constexpr float kLerpSpeed      = 0.3f;
	static constexpr float kColliderOffsetY = 40.0f;
	static constexpr float kColliderHeight  = 90.0f;
	static constexpr float kDrawHeight      = 128.0f;
	static constexpr int   kBlinkInterval   = 5;  // 点滅の ON/OFF 切り替えフレーム数

	PlayerAnimInput BuildAnimInput() const;

	PlayerAnimationComponent m_animComponent;
};
