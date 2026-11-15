#pragma once
#include "EnemyCharacter.h"

class Map;

// 重力なし・壁衝突あり・ステアリングベースの空中移動実装（ゴースト系敵向け）。
//
// 毎フレーム以下の3ステップで移動方向を決定する。
//   1. プレイヤーへの追跡ベクトルを算出する。
//   2. 前方・左斜め前・右斜め前の3本のレイで壁を検出し、
//      壁に近いほど強い反発ベクトルを追跡ベクトルに加算する。
//   3. 合成ベクトルを正規化してスピードを掛けて移動し、
//      最後に軸分離の衝突解決でめり込みを防ぐ。
//
// 座標系: ワールド空間ピクセル座標、Y軸は下方向が正。
class EnemyGhostCharacter : public EnemyCharacter
{
public:
	static constexpr float kColliderOffsetX = 28.0f;
	static constexpr float kColliderOffsetY = 28.0f;
	static constexpr float kColliderWidth	= 40.0f;
	static constexpr float kColliderHeight  = 40.0f;

	static constexpr int   kDrawWidth = 96;
	static constexpr int   kDrawHeight = 96;

	static constexpr float kMoveSpeed = 1.5f;

	// 待機から追跡に切り替わるプレイヤーとの直線距離（ピクセル）。
	static constexpr float kDetectionRange = 300.0f;

	// 壁を検出するレイの長さ（ピクセル）。
	static constexpr float kRayLength = 48.0f;

	// 壁回避ベクトルに掛ける重み。
	static constexpr float kAvoidanceWeight = 2.0f;

	// レイを左右に広げる角度（ラジアン）。π/4（45度）。
	static constexpr float kRaySideAngle = 0.785398f;

	EnemyGhostCharacter();

	void Initialize( float spawnX, float spawnY, int hp = 3, int enemyId = -1);
protected:
	void SetPositionImpl( float x, float y ) override
	{
		m_posX = x;
		m_posY = y;
	}
	int   GetDrawWidth()  const override { return kDrawWidth; }
	int   GetDrawHeight() const override { return kDrawHeight; }
	void  InitializeAnimation() override;

	// 重力を持たないため何もしない。
	void  UpdatePhysics( Map* /*map*/, float deltaTime );
	void  Move( Map* map, float playerX, float playerY, bool isAlive, float deltaTime )   override;
	void  UpdateColliderPosition()                                        override;
	float GetXImpl()         const override { return m_posX; }
	float GetYImpl()         const override { return m_posY; }
	bool  IsFacingLeftImpl() const override { return m_isFacingLeft; }
	const AabbCollider& GetBodyColliderImpl() const override { return m_bodyCollider; }
	float GetDetectionRange() const override { return kDetectionRange; }
private:
	// 指定方向にレイを飛ばし、壁に当たるまでの距離を返す。
	// 壁に当たらなかった場合は kRayLength を返す。
	float CastRay( Map* map, float originX, float originY,
		float dirX, float dirY ) const;

	// 現在の移動方向ベクトルをもとに壁回避ベクトルを算出して
	// (outAvoidX, outAvoidY) に加算する。
	void CalcAvoidanceVector( Map* map,
		float dirX, float dirY,
		float& outAvoidX, float& outAvoidY ) const;

	bool IsCollidingWithMap( Map* map, float nextX, float nextY );

	float m_posX;
	float m_posY;

	bool m_isFacingLeft;

	AabbCollider m_bodyCollider;
};
