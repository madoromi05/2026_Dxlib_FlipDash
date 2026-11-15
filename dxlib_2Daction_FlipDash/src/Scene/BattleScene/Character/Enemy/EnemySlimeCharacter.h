#pragma once
#include "Collider/AabbCollider.h"
#include "EnemyCharacter.h"

class Map;

// 地上を移動する敵の物理演算・移動処理を担当するクラス。
// 重力は常に下向き固定で、重力反転の影響を受けない。
//
// 座標系: ワールド空間ピクセル座標、Y軸は下方向が正。
class EnemySlimeCharacter : public EnemyCharacter
{
public:
	static constexpr float kColliderOffsetX = 40.0f;
	static constexpr float kColliderOffsetY = 40.0f;
	static constexpr float kColliderWidth   = 44.0f;
	static constexpr float kColliderHeight  = 40.0f;

	static constexpr int   kDrawWidth = 128;
	static constexpr int   kDrawHeight = 128;

	static constexpr int   kMoveSpeed = 1;
	static constexpr int   kGravityAccel = 20;   // 固定小数点の重力加速度（1/256 px/frame^2）。
	static constexpr int   kMaxFallSpeed = 12;


	// スポーン地点から折り返すまでの巡回距離（ピクセル）。
	static constexpr float kPatrolRange = 160.0f;

	// 巡回から追跡に切り替わるプレイヤーとの距離（ピクセル）。
	static constexpr float kDetectionRange = 200.0f;

	EnemySlimeCharacter();
	void Initialize( float spawnX, float spawnY, int hp = 5, int enemyId = -1);
	bool IsGrounded() const { return m_isGrounded; }

protected:
	void SetPositionImpl( float x, float y ) override
	{
		m_posX = x;
		m_posY = y;
	}
	int   GetDrawWidth()  const override { return kDrawWidth; }
	int   GetDrawHeight() const override { return kDrawHeight; }
	void  InitializeAnimation() override;

	void  UpdatePhysics( Map* map, float deltaTime ) override;
	void  Move( Map* map, float playerX, float playerY, bool isAlive, float deltaTime )  override;
	void  UpdateColliderPosition()                                       override;
	float GetXImpl()         const override { return m_posX; }
	float GetYImpl()         const override { return m_posY; }
	bool  IsFacingLeftImpl() const override { return m_isFacingLeft; }
	const AabbCollider& GetBodyColliderImpl() const override { return m_bodyCollider; }
	float GetDetectionRange() const override { return kDetectionRange; }
private:
	// (nextX, nextY) にコライダーを移動したときにマップと衝突するか判定する。
	bool IsCollidingWithMap( Map* map, float nextX, float nextY );

	float m_posX;
	float m_posY;

	// 巡回範囲の中心として使うスポーン地点のX座標。
	float m_spawnX;

	bool m_isFacingLeft;
	bool m_isGrounded;

	int m_verticalSpeed;
	int m_verticalForceDecimalPart; // 重力蓄積用の固定小数点余剰分。

	AabbCollider m_bodyCollider;
};
