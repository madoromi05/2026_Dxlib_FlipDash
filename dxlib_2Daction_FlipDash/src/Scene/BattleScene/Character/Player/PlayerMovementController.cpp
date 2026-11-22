#include "PlayerMovementController.h"
#include "Scene/BattleScene/Map/Map.h"
#include "Collider/MapCollider.h"

PlayerMovementController::PlayerMovementController()
	: m_posX( 0 )
	, m_posY( 0 )
	, m_horizontalSpeed( 0.0f )
	, m_isFacingLeft( false )
	, m_gravityDirection( GravityDirection::Down )
	, m_verticalSpeed( 0.0f )
	, m_isGrounded( false )
	, m_bodyCollider( 60.0f, 90.0f, 34.0f, 40.0f )
{}

void PlayerMovementController::Initialize( const Map* map ) {
	if (map != nullptr) {
		int baseGridX = map->GetStartX() * stage_information::kMapGridSize;
		int baseGridY = map->GetStartY() * stage_information::kMapGridSize;

		m_posX = baseGridX - ( stage_information::kMapGridSize * 2.0f );
		m_posY = baseGridY - ( stage_information::kMapGridSize * 2.0f ) + 94;
	}
	else {
		m_posX = m_initialPosX;
		m_posY = m_initialPosY;
	}

	m_isFacingLeft = false;
	m_gravityDirection = GravityDirection::Down;
	m_verticalSpeed = 0.0f;
	m_isGrounded = false;

	UpdateColliderPositions();
}

void PlayerMovementController::UpdateColliderPositions() {
	m_bodyCollider.SetWorldPosition( m_posX, m_posY);
}

bool PlayerMovementController::IsCollidingWithMap( Map* map, float nextX, float nextY ) {
	return MapCollider::IsCollidingWithMap(
		m_bodyCollider, map, nextX, nextY);
}

void PlayerMovementController::SetGravityDirection( GravityDirection direction ) {
	if (m_gravityDirection == direction) return;

	m_gravityDirection = direction;
	m_isGrounded = false;
	m_verticalSpeed = 0.0f;
}

// 横方向の移動
void PlayerMovementController::MoveHorizontal( Map* map, bool isRightPressed, bool isLeftPressed, float deltaTime ) {
	const float scale = deltaTime * stage_information::kBaseFrameRate;

	// ノックバック中は入力を無視して強制移動する
	if (m_knockbackTimer > 0)
	{
		--m_knockbackTimer;
		const float move = m_knockbackSpeed * scale;
		m_horizontalSpeed = move;
		const float nextX = m_posX + move;
		if (map == nullptr || !IsCollidingWithMap( map, nextX, m_posY ))
			m_posX = nextX;
		return;
	}

	float nextX = m_posX;

	if (isRightPressed) {
		nextX += m_playerSpeed * scale;
		m_horizontalSpeed = m_playerSpeed * scale;
		m_isFacingLeft = false;
	}
	else if (isLeftPressed) {
		nextX -= m_playerSpeed * scale;
		m_horizontalSpeed = -m_playerSpeed * scale;
		m_isFacingLeft = true;
	}
	else {
		m_horizontalSpeed = 0.0f;
	}

	if (map != nullptr) {
		if (!IsCollidingWithMap( map, nextX, m_posY )) {
			m_posX = nextX;
		}
		else {
			// 段差を乗り越えられるかを重力と逆方向に少しずつ試みる。
			const float stepHeight = m_playerSpeed * scale + 2.0f;
			const float stepDir = static_cast< float >( -static_cast< int >( m_gravityDirection ) );
			bool canStepUp = false;

			for (float s = 2.0f; s <= stepHeight; s += 2.0f) {
				if (!IsCollidingWithMap( map, nextX, m_posY + stepDir * s )) {
					m_posX = nextX;
					m_posY += stepDir * s;
					canStepUp = true;
					break;
				}
			}

			if (!canStepUp) {
				float step = ( nextX > m_posX ) ? 1.0f : -1.0f;
				while (!IsCollidingWithMap( map, m_posX + step, m_posY )) {
					m_posX += step;
				}
			}
		}
	}
	else {
		m_posX = nextX;
	}
}

void PlayerMovementController::UpdatePhysics( Map* map, float deltaTime ) {
	Physics( map, deltaTime );
}

void PlayerMovementController::ApplyBounce() {
	const float bounceSpeed = std::sqrt( 2.0f * kGravityAccel * kBounceHeight );
	m_verticalSpeed = -bounceSpeed * static_cast< float >( static_cast< int >( m_gravityDirection ) );
	m_isGrounded = false;
}

void PlayerMovementController::Jump() {
	if (!m_isGrounded) return;

	const float jumpSpeed = std::sqrt( 2.0f * kGravityAccel * kJumpHeight );
	m_verticalSpeed = -jumpSpeed * static_cast< float >( static_cast< int >( m_gravityDirection ) );
	m_isGrounded = false;
}

bool PlayerMovementController::IsFallingInGravityDirection() const {
	if (m_isGrounded) return false;
	return ( m_verticalSpeed * static_cast< float >( static_cast< int >( m_gravityDirection ) ) ) > 0.0f;
}

void PlayerMovementController::ApplyKnockback( float dirX )
{
	m_knockbackSpeed = kKnockbackSpeed * dirX;
	m_knockbackTimer = kKnockbackFrames;
}

void PlayerMovementController::Physics( Map* map, float deltaTime ) {
	const float scale = deltaTime * stage_information::kBaseFrameRate;
	const float groundCheckOffset = static_cast< float >( static_cast< int >( m_gravityDirection ) );

	if (m_isGrounded && map != nullptr) {
		if (!IsCollidingWithMap( map, m_posX, m_posY + groundCheckOffset )) {
			m_isGrounded = false;
		}
	}

	if (m_isGrounded) {
		m_verticalSpeed = 0.0f;
		return;
	}

	m_verticalSpeed += kGravityAccel * groundCheckOffset * scale;

	const float maxFallSpeed = kMaxFallSpeed * scale;
	if (m_verticalSpeed > maxFallSpeed)  m_verticalSpeed = maxFallSpeed;
	if (m_verticalSpeed < -maxFallSpeed) m_verticalSpeed = -maxFallSpeed;

	float nextY = m_posY + m_verticalSpeed;

	if (map != nullptr) {
		if (!IsCollidingWithMap( map, m_posX, nextY )) {
			m_posY = nextY;
		}
		else {
			m_verticalSpeed = 0.0f;
			m_isGrounded = true;
		}
	}
	else {
		m_posY = nextY;
	}
}
