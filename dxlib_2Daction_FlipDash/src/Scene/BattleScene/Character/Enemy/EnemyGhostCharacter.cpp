#include "EnemyGhostCharacter.h"
#include "Scene/BattleScene/map/Map.h"
#include "Collider/MapCollider.h"
#include "Scene/BattleScene/map/StageInformation.h"
#include "ResourcePath.h"
#include <cmath>
#include <algorithm>
#include <limits>
#include <array>

// 左向き時のオフセット反転計算に必要なスプライト幅。
static constexpr int   kSpriteWidth = 64;


EnemyGhostCharacter::EnemyGhostCharacter()
	: m_posX( 0.0f )
	, m_posY( 0.0f )
	, m_isFacingLeft( false )
	, m_bodyCollider(kColliderWidth, kColliderHeight,kColliderOffsetX, kColliderOffsetY )
{}

void EnemyGhostCharacter::Initialize( float spawnX, float spawnY ,int hp, int enemyId)
{
	m_posX = spawnX;
	m_posY = spawnY;
	m_isFacingLeft = false;

	UpdateColliderPosition();
	EnemyCharacter::Initialize( spawnX, spawnY, hp, enemyId);
}

void EnemyGhostCharacter::InitializeAnimation()
{
	const std::array<AnimationConfig, AnimationController<EnemyAnimState>::kStateCount> configs = {{
			//                        総数  列  行  幅   高  速度  ループ
		{ ResourcePath::Enemy::kGhostIdle, 4, 4, 1, 48, 48, 15, true  },
		{ ResourcePath::Enemy::kGhostWalk, 4, 4, 1, 48, 48,  9, false },
		{ ResourcePath::Enemy::kGhostWalk, 4, 4, 1, 48, 48, 12, false },
	}};
	m_animController.Initialize( configs );
}

void EnemyGhostCharacter::Move( Map* map, float playerX, float playerY, bool isAlive, float deltaTime )
{
	if (!isAlive) return;
	const float scale = deltaTime * stage_information::kBaseFrameRate;
	const float dx = playerX - m_posX;
	const float dy = playerY - m_posY;
	const float distanceToPlayer = std::sqrt( dx * dx + dy * dy );

	if (distanceToPlayer > kDetectionRange) return;
	if (distanceToPlayer < 0.1f)            return;

	const float invDist = 1.0f / distanceToPlayer;
	float dirX = dx * invDist;
	float dirY = dy * invDist;

	float avoidX = 0.0f;
	float avoidY = 0.0f;
	if (map != nullptr)
	{
		CalcAvoidanceVector( map, dirX, dirY, avoidX, avoidY );
	}

	float moveX = dirX + avoidX;
	float moveY = dirY + avoidY;

	const float moveLen = std::sqrt( moveX * moveX + moveY * moveY );
	if (moveLen > 0.1f)
	{
		const float invMoveLen = kMoveSpeed * scale / moveLen;
		moveX *= invMoveLen;
		moveY *= invMoveLen;
	}

	if (map == nullptr)
	{
		m_posX += moveX;
		m_posY += moveY;
	}
	else
	{
		// X・Y軸を独立して解決することで、壁に沿ったスライドが可能になる。
		if (!IsCollidingWithMap( map, m_posX + moveX, m_posY )) m_posX += moveX;
		if (!IsCollidingWithMap( map, m_posX, m_posY + moveY )) m_posY += moveY;
	}

	m_isFacingLeft = ( moveX < 0.0f );
}

float EnemyGhostCharacter::CastRay(
	Map* map,
	float originX, float originY,
	float dirX, float dirY ) const
{
	// DDA（Digital Differential Analyzer）でグリッド境界を正確に走査する。
	const float gridSize = static_cast< float >( stage_information::kMapGridSize );

	const int stepX = ( dirX >= 0.0f ) ? 1 : -1;
	const int stepY = ( dirY >= 0.0f ) ? 1 : -1;

	int tileX = static_cast< int >( originX / gridSize );
	int tileY = static_cast< int >( originY / gridSize );

	float distToNextX = ( dirX != 0.0f )
		? std::abs( ( ( stepX > 0 ? ( tileX + 1 ) * gridSize : tileX * gridSize ) - originX ) / dirX )
		: std::numeric_limits<float>::infinity();

	float distToNextY = ( dirY != 0.0f )
		? std::abs( ( ( stepY > 0 ? ( tileY + 1 ) * gridSize : tileY * gridSize ) - originY ) / dirY )
		: std::numeric_limits<float>::infinity();

	const float deltaDistX = ( dirX != 0.0f ) ? std::abs( gridSize / dirX )
		: std::numeric_limits<float>::infinity();
	const float deltaDistY = ( dirY != 0.0f ) ? std::abs( gridSize / dirY )
		: std::numeric_limits<float>::infinity();

	float traveled = 0.0f;
	while (traveled < kRayLength)
	{
		if (distToNextX < distToNextY)
		{
			traveled = distToNextX;
			distToNextX += deltaDistX;
			tileX += stepX;
		}
		else
		{
			traveled = distToNextY;
			distToNextY += deltaDistY;
			tileY += stepY;
		}

		if (traveled >= kRayLength) break;

		const float checkX = ( tileX + 0.5f ) * gridSize;
		const float checkY = ( tileY + 0.5f ) * gridSize;
		if (map->IsWall( checkX, checkY ))
		{
			return traveled;
		}
	}

	return kRayLength;
}

void EnemyGhostCharacter::CalcAvoidanceVector(
	Map* map,
	float dirX, float dirY,
	float& outAvoidX, float& outAvoidY ) const
{
	const float sinL = std::sin( kRaySideAngle );
	const float cosL = std::cos( kRaySideAngle );
	const float sinR = std::sin( -kRaySideAngle );
	const float cosR = std::cos( -kRaySideAngle );

	// 3方向: 正面・左斜め前・右斜め前。
	const float rayDirs[3][2] =
	{
		{ dirX,                       dirY                       },
		{ dirX * cosL - dirY * sinL,  dirX * sinL + dirY * cosL },
		{ dirX * cosR - dirY * sinR,  dirX * sinR + dirY * cosR },
	};

	const float originX = m_posX + kColliderOffsetX + kColliderWidth * 0.5f;
	const float originY = m_posY + kColliderOffsetY + kColliderHeight * 0.5f;

	for (const auto& ray : rayDirs)
	{
		const float hitDistance = CastRay( map, originX, originY, ray[0], ray[1] );

		if (hitDistance < kRayLength)
		{
			// 壁に近いほど回避力を強くする（距離0で最大、kRayLength で0）。
			const float strength = ( 1.0f - hitDistance / kRayLength ) * kAvoidanceWeight;
			outAvoidX -= ray[0] * strength;
			outAvoidY -= ray[1] * strength;
		}
	}
}

void EnemyGhostCharacter::UpdateColliderPosition()
{
	m_bodyCollider.SetWorldPosition( m_posX, m_posY );
}

bool EnemyGhostCharacter::IsCollidingWithMap( Map* map, float nextX, float nextY )
{
	return MapCollider::IsCollidingWithMap(
		m_bodyCollider, map, nextX, nextY );
}
void EnemyGhostCharacter::UpdatePhysics( Map* map, float deltaTime ) {}
