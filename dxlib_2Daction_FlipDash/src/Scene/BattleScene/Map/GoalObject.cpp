#include "GoalObject.h"
#include "ResourcePath.h"

GoalObject::GoalObject( int goalTileX, int goalTileY )
	: m_centerX( goalTileX* stage_information::kMapGridSize + stage_information::kMapGridSize / 2.0f )
	, m_centerY( goalTileY* stage_information::kMapGridSize + stage_information::kMapGridSize / 2.0f )
{
}

void GoalObject::Initialize() {
	m_animation.Load(
		ResourcePath::Map::kGoal,
		kTotalFrames,
		kColumns, kRows,
		kFrameWidth, kFrameHeight
	);
	m_animation.SetAnimSpeed( kAnimSpeed );
	m_animation.SetLoop( true );
}

void GoalObject::Finalize() {
}

void GoalObject::Update() {
	m_animation.Update();
}

void GoalObject::Draw( float cameraX, float cameraY ) const {
	// スプライト中心がゴール中心に来るよう補正する
	const float drawX = m_centerX - cameraX - kDrawSize / 2.0f;
	const float drawY = m_centerY - cameraY - kDrawSize / 2.0f;
	m_animation.Draw( drawX, drawY, kDrawSize, kDrawSize );
}

bool GoalObject::IsPlayerTouching( const AabbCollider& playerCollider ) const {
	const float halfSize = kDrawSize / 2.0f;
	const float goalLeft = m_centerX - halfSize;
	const float goalRight = m_centerX + halfSize;
	const float goalTop = m_centerY - halfSize;
	const float goalBottom = m_centerY + halfSize;

	Vec2 playerMin, playerMax;
	playerCollider.GetBoundingBox( playerMin, playerMax );

	const bool overlapsX = playerMax.m_x > goalLeft && playerMin.m_x < goalRight;
	const bool overlapsY = playerMax.m_y > goalTop && playerMin.m_y < goalBottom;
	return overlapsX && overlapsY;
}
