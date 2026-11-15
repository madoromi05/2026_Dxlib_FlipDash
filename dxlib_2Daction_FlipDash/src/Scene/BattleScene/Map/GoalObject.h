#pragma once
#include "DrawInterface/IDrawable.h"
#include "Scene/BattleScene/Character/Animation/SpriteAnimation.h"
#include "StageInformation.h"
#include "Collider/AabbCollider.h"

// ゴール地点に表示するアニメーションオブジェクト。
// ゴール区画中央に配置し、ループアニメーションを再生する。
class GoalObject : public IDrawable {
public:
	GoalObject( int goalTileX, int goalTileY );

	void Initialize();
	void Finalize();
	void Update();
	void Draw( float cameraX, float cameraY ) const override;

	// プレイヤーのコライダーがゴール矩形と重なっているか判定する。
	bool IsPlayerTouching( const AabbCollider& playerCollider ) const;

private:
	SpriteAnimation m_animation;
	float m_centerX;
	float m_centerY;

	static constexpr int kDrawSize = 128;
	static constexpr int kTotalFrames = 10;
	static constexpr int kColumns = 5;
	static constexpr int kRows = 2;
	static constexpr int kFrameWidth = 192;
	static constexpr int kFrameHeight = 192;
	static constexpr int kAnimSpeed = 8;
};
