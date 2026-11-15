#include "RemotePlayerRenderer.h"
#include "DxLib.h"

RemotePlayerRenderer::RemotePlayerRenderer()
	: m_currentX( 0.0f )
	, m_currentY( 0.0f )
	, m_targetX( 0.0f )
	, m_targetY( 0.0f )
	, m_isFacingLeft( false )
	, m_isGrounded( false )
	, m_isGravityUp( false )
	, m_isBouncing( false )
	, m_isFallingInGravity( false )
	, m_horizontalSpeed( 0.0f )
{}

void RemotePlayerRenderer::Initialize()
{
	m_animComponent.Initialize();
}

void RemotePlayerRenderer::ApplyState( const PlayerStateData& state )
{
	m_playerId = state.playerId;
	m_playerName = state.playerName;

	// hp=0 means respawning (blinking)
	const int prevHp = m_hp;
	m_hp = state.hp;
	if (m_hp <= 0 && !m_isRespawning)
	{
		m_isRespawning = true;
		m_blinkCounter = 0;
	}
	else if (m_hp > 0 && m_isRespawning)
	{
		m_isRespawning = false;
		m_blinkCounter = 0;
	}

	if (!m_isGoalReached)
		m_isGoalReached = state.isGoalReached;
	m_targetX = state.x;
	m_targetY = state.y;
	m_isFacingLeft = state.isFacingLeft;
	m_isGrounded = state.isGrounded;
	m_isGravityUp = state.isGravityUp;
	m_isBouncing = state.isBouncing;

	if (state.isMoving)
		m_horizontalSpeed = state.isFacingLeft ? -1.0f : 1.0f;
	else
		m_horizontalSpeed = 0.0f;

	m_isFallingInGravity = !state.isGrounded && !state.isBouncing;
}
void RemotePlayerRenderer::Update( float deltaTime )
{
	const float t = kLerpSpeed;
	m_currentX += ( m_targetX - m_currentX ) * t;
	m_currentY += ( m_targetY - m_currentY ) * t;

	if (m_isRespawning) ++m_blinkCounter;

	m_animComponent.Update( BuildAnimInput() );
}

PlayerAnimInput RemotePlayerRenderer::BuildAnimInput() const
{
	return PlayerAnimInput
	{
		m_isGrounded,
		m_isBouncing,
		m_isFallingInGravity,
		m_horizontalSpeed,
		m_isFacingLeft,
		m_isGravityUp
	};
}
void RemotePlayerRenderer::Draw( float cameraX, float cameraY ) const
{
	// Skip drawing if goal reached or blink-hidden frame.
	if (m_isGoalReached) return;
	if (m_isRespawning && ( m_blinkCounter / kBlinkInterval ) % 2 == 1) return;

	const float drawX = m_currentX - cameraX;
	float drawY = m_currentY - cameraY;

	if (m_isGravityUp)
	{
		const float shiftY = ( kColliderOffsetY * 2.0f ) + kColliderHeight - kDrawHeight;
		drawY += shiftY;
	}

	m_animComponent.Draw( drawX, drawY, BuildAnimInput() );

	const std::wstring nameW( m_playerName.begin(), m_playerName.end() );
	constexpr int kNameOffsetY = 10;
	DrawString(
		static_cast< int >( drawX ),
		static_cast< int >( drawY ) - kNameOffsetY,
		nameW.c_str(),
		GetColor( 255, 255, 255 ) );
}
