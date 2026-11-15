#include "EnemySlimeCharacter.h"
#include "Scene/BattleScene/map/Map.h"
#include "Collider/MapCollider.h"
#include "ResourcePath.h"
#include <cmath>
#include <algorithm>

// 左向き時のオフセット反転計算に必要なスプライト幅。
static constexpr int kSpriteWidth = 64;

EnemySlimeCharacter::EnemySlimeCharacter()
	: m_posX( 0.0f )
	, m_posY( 0.0f )
	, m_spawnX( 0.0f )
	, m_isFacingLeft( false )
	, m_isGrounded( false )
	, m_verticalSpeed( 0 )
	, m_verticalForceDecimalPart( 0 )
	, m_bodyCollider(kColliderWidth, kColliderHeight, kColliderOffsetX, kColliderOffsetY )
{}

void EnemySlimeCharacter::Initialize( float spawnX, float spawnY , int hp, int enemyId)
{
	m_posX = spawnX;
	m_posY = spawnY;
	m_spawnX = spawnX;

	m_isFacingLeft = false;
	m_isGrounded = false;
	m_verticalSpeed = 0;
	m_verticalForceDecimalPart = 0;

	EnemyCharacter::Initialize( spawnX, spawnY, hp, enemyId);
}

void EnemySlimeCharacter::InitializeAnimation()
{
	const std::array<AnimationConfig, AnimationController<EnemyAnimState>::kStateCount> configs = {{
		//                        総数  列  行  幅   高  速度  ループ
		{ ResourcePath::Enemy::kSlime, 8, 8, 1, 64, 64, 15, true  },
		{ ResourcePath::Enemy::kSlime, 8, 8, 1, 64, 64,  9, false },
		{ ResourcePath::Enemy::kSlime, 8, 8, 1, 64, 64, 12, false },
	}};
	m_animController.Initialize( configs );
}

void EnemySlimeCharacter::UpdatePhysics( Map* map, float deltaTime )
{
	const float scale = deltaTime * stage_information::kBaseFrameRate;
	constexpr float kGroundCheckOffset = 1.0f;

	// 1フレーム前に着地していた場合、足元に地面がまだあるか確認する。
	if (m_isGrounded && map != nullptr)
	{
		if (!IsCollidingWithMap( map, m_posX, m_posY + kGroundCheckOffset ))
		{
			m_isGrounded = false;
		}
	}

	if (m_isGrounded)
	{
		m_verticalSpeed = 0;
		m_verticalForceDecimalPart = 0;
		return;
	}

	// 浮動小数点の誤差を防ぐため、重力を 1/256 px 単位の固定小数点で蓄積する。
	m_verticalForceDecimalPart += static_cast< int >( kGravityAccel * scale );
	while (m_verticalForceDecimalPart >= 256)
	{
		m_verticalForceDecimalPart -= 256;
		++m_verticalSpeed;
	}
	m_verticalSpeed = ( std::min ) ( m_verticalSpeed, kMaxFallSpeed );

	const float nextY = m_posY + static_cast< float >( m_verticalSpeed ) * scale;

	if (map == nullptr)
	{
		m_posY = nextY;
		return;
	}

	if (!IsCollidingWithMap( map, m_posX, nextY ))
	{
		m_posY = nextY;
	}
	else
	{
		constexpr float kSnapOffset = 1.0f;
		while (!IsCollidingWithMap( map, m_posX, m_posY + kGroundCheckOffset ))
		{
			m_posY += kGroundCheckOffset;
		}
		m_verticalSpeed = 0;
		m_verticalForceDecimalPart = 0;
		m_isGrounded = true;
	}
}

void EnemySlimeCharacter::Move( Map* map, float playerX, float /*playerY*/, bool isAlive, float deltaTime )
{
	if (!isAlive || !m_isGrounded) return;

	const float scale = deltaTime * stage_information::kBaseFrameRate;
	const float distanceToPlayer = std::abs( playerX - m_posX );
	const bool  isChasing = ( distanceToPlayer <= kDetectionRange );

	if (isChasing)
	{
		m_isFacingLeft = ( playerX < m_posX );
	}
	else
	{
		// 巡回: スポーン地点から一定距離で折り返す。
		const float distanceFromSpawn = m_posX - m_spawnX;
		if (distanceFromSpawn > kPatrolRange) m_isFacingLeft = true;
		if (distanceFromSpawn < -kPatrolRange) m_isFacingLeft = false;
	}

	const float step = m_isFacingLeft ? -static_cast< float >( kMoveSpeed ) * scale
										: static_cast< float >( kMoveSpeed )* scale;
	const float nextX = m_posX + step;

	if (map == nullptr)
	{
		m_posX = nextX;
		return;
	}

	if (!IsCollidingWithMap( map, nextX, m_posY ))
	{
		m_posX = nextX;
	}
	else
	{
		m_isFacingLeft = !m_isFacingLeft;
	}
}

void EnemySlimeCharacter::UpdateColliderPosition()
{
	m_bodyCollider.SetWorldPosition( m_posX, m_posY);
}

bool EnemySlimeCharacter::IsCollidingWithMap( Map* map, float nextX, float nextY )
{
	return MapCollider::IsCollidingWithMap(
		m_bodyCollider, map, nextX, nextY);
}
