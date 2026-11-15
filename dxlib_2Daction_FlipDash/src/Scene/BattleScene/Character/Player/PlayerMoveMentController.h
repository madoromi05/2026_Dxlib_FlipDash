#pragma once
#include "Collider/AabbCollider.h"
#include "GravityDirection.h"

class Map;

// キャラクターの移動・物理・コライダー管理を担うクラス。
// 重力方向を実行時に切り替えられる特殊な物理モデルを持つ。
// 速度は float で管理し、毎フレーム重力加速度を加算する方式をとる。
class PlayerMovementController {
public:
	PlayerMovementController();
    void Initialize(Map* map);

    void UpdateColliderPositions();
    void MoveHorizontal(Map* map, bool isRightPressed, bool isLeftPressed, float deltaTime);

	// 重力方向を切り替える。同じ方向を再セットした場合は何もしない。
	void SetGravityDirection( GravityDirection direction );
	void UpdatePhysics( Map* map, float deltaTime);

	// 踏みつけ跳ね返りを適用する。
	void ApplyBounce();
	void ApplyKnockback( float dirX );
	void Jump();
	// 重力方向に落下中かどうかを返す。踏みつけ判定の可否に使用する。
	bool IsFallingInGravityDirection() const;

    // 座標・状態の取得
	float GetX()                    const { return m_posX; }
	float GetY()                    const { return m_posY; }
	float GetHorizontalSpeed()      const { return m_horizontalSpeed; }
	float GetVerticalSpeed()        const { return m_verticalSpeed; }
	bool  IsGrounded()              const { return m_isGrounded; }
	bool  IsFacingLeft()            const { return m_isFacingLeft; }
	GravityDirection GetGravityDirection() const { return m_gravityDirection; }

    // コライダー（デバッグ描画用）
    const AabbCollider& GetBodyCollider() const { return m_bodyCollider; }

private:
    void Physics(Map* map, float deltaTime );
    bool IsCollidingWithMap(Map* map, float nextX, float nextY);

	float m_posX;
	float m_posY;

	float m_initialPosX = 0;
	float m_initialPosY = 475;

	float m_horizontalSpeed;
	float m_playerSpeed = 4.0f;

	bool m_isFacingLeft;

	GravityDirection m_gravityDirection;
	float m_verticalSpeed;
	bool  m_isGrounded;

	int   m_knockbackTimer = 0;
	float m_knockbackSpeed = 0.0f;

	static constexpr float kKnockbackSpeed = 12.0f;
	static constexpr int   kKnockbackFrames = 15;

	static constexpr float kGravityAccel = 0.3f;
	static constexpr float kMaxFallSpeed = 20.0f;
	static constexpr float kJumpHeight = 150.0f;
	static constexpr float kBounceHeight = 60.0f;

	AabbCollider m_bodyCollider;

	static constexpr float kSpriteWidth = 128.0f;
	static constexpr float kSpriteHeight = 128.0f;
};
