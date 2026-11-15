#include "PlayerCharacter.h"
#include "DxLib.h"
#include "Scene/BattleScene/map/Map.h"
#include "SoundPath.h"

PlayerCharacter::PlayerCharacter()
	: m_isDebugMode( false )
	, m_isBouncing( false )
	, m_hp( kMaxHp )
	, m_invincibleTimer( 0 )
	, m_respawnTimer( 0 )
	, m_blinkCounter( 0 )
	, m_isGoalReached( false )
{
	m_seJumpHandle   = LoadSoundMem( SoundPath::SE::kJump );
	m_seDamageHandle = LoadSoundMem( SoundPath::SE::kDamage );
	if (m_seJumpHandle   != -1) ChangeVolumeSoundMem( SoundPath::Volume::kSE, m_seJumpHandle );
	if (m_seDamageHandle != -1) ChangeVolumeSoundMem( SoundPath::Volume::kSE, m_seDamageHandle );
}

PlayerCharacter::~PlayerCharacter()
{
	if (m_seJumpHandle   != -1) DeleteSoundMem( m_seJumpHandle );
	if (m_seDamageHandle != -1) DeleteSoundMem( m_seDamageHandle );
}

void PlayerCharacter::Initialize(Map* map) {
	m_map = map;
	m_movement.Initialize(map);
    m_isBouncing = false;
	m_hp = kMaxHp;
	m_invincibleTimer = 0;
	m_respawnTimer = 0;
	m_blinkCounter = 0;
	m_isGoalReached = false;
	m_hpUI.Initialize();
	m_stompCombo = 0;
	m_animComponent.Initialize();
}

void PlayerCharacter::Update(Map* map, float deltaTime ) {
    m_input.Update();

	if (m_invincibleTimer > 0) --m_invincibleTimer;
	if (m_damagedTimer > 0)    --m_damagedTimer;

	UpdateRespawn();
	if (IsRespawning()) return;

    HandleGravityInput();
	if (m_input.IsJumpTriggered()) {
		m_movement.Jump();
		if (m_seJumpHandle != -1)
			PlaySoundMem( m_seJumpHandle, DX_PLAYTYPE_BACK, TRUE );
	}

	m_movement.MoveHorizontal( map, m_input.IsRightPressed(), m_input.IsLeftPressed(), deltaTime );
	m_movement.UpdatePhysics( map, deltaTime );
    if (m_isBouncing && m_movement.IsGrounded()) {
		if (m_isBouncing) {
			m_isBouncing = false;
		}
		m_stompCombo = 0;
    }
    m_movement.UpdateColliderPositions();

	const PlayerAnimInput animInput
	{
		m_movement.IsGrounded(),
		m_isBouncing,
		m_movement.IsFallingInGravityDirection(),
		m_movement.GetHorizontalSpeed(),
		m_movement.IsFacingLeft(),
		m_movement.GetGravityDirection() == GravityDirection::Up,
		IsDamaged()
	};
	m_animComponent.Update( animInput );
}

void PlayerCharacter::HandleGravityInput() {
	if (m_input.IsGravityUpTriggered()) {
		m_movement.SetGravityDirection( GravityDirection::Up );
	}
	else if (m_input.IsGravityDownTriggered()) {
		m_movement.SetGravityDirection( GravityDirection::Down );
	}
}

int PlayerCharacter::OnStompEnemy() {
	++m_stompCombo;
	m_movement.ApplyBounce();
	m_isBouncing = true;
	m_invincibleTimer = kInvincibleFrames;
	return m_stompCombo;
}

void PlayerCharacter::Draw(float cameraX, float cameraY) const {
	if (m_isGoalReached || IsBlinkHidden()) return;
    float drawX = m_movement.GetX() - cameraX;
    float drawY = m_movement.GetY() - cameraY;

    bool isGravityUp = (m_movement.GetGravityDirection() == GravityDirection::Up );

	if (isGravityUp)
	{
		const float shiftY = ( kColliderOffsetY * 2.0f ) + kColliderHeight - kDrawHeight;
		drawY += shiftY;
	}

	const PlayerAnimInput animInput
	{
		m_movement.IsGrounded(),
		m_isBouncing,
		m_movement.IsFallingInGravityDirection(),
		m_movement.GetHorizontalSpeed(),
		m_movement.IsFacingLeft(),
		isGravityUp
	};
	m_animComponent.Draw( drawX, drawY, animInput );

	m_hpUI.Draw( m_hp, kMaxHp );

    if (m_isDebugMode) {
        const AabbCollider& body = m_movement.GetBodyCollider();
        Vec2 bodyMin, bodyMax;
        body.GetBoundingBox(bodyMin, bodyMax);
        DrawBox(
            static_cast<int>(bodyMin.m_x - cameraX),
            static_cast<int>(bodyMin.m_y - cameraY),
            static_cast<int>(bodyMax.m_x - cameraX),
            static_cast<int>(bodyMax.m_y - cameraY),
            GetColor(0, 255, 0), FALSE
        );
    }
}

bool PlayerCharacter::TakeDamage( int damage, float knockbackDirX )
{
	if (IsRespawning() || IsInvincible()) return false;

	m_hp -= damage;
	m_invincibleTimer = kInvincibleFrames;
	m_damagedTimer = kDamagedFrames;
	if (m_seDamageHandle != -1)
		PlaySoundMem( m_seDamageHandle, DX_PLAYTYPE_BACK, TRUE );

	if (knockbackDirX != 0.0f) {
		m_movement.ApplyKnockback( knockbackDirX );
	}
	if (m_hp <= 0)
	{
		m_hp = 0;
		m_respawnTimer = kRespawnFrames;
		m_blinkCounter = 0;
		return false;
	}
	return false;
}

bool PlayerCharacter::IsBlinkHidden() const
{
	if (m_respawnTimer <= 0) return false;
	return ( m_blinkCounter / kBlinkInterval ) % 2 == 1;
}

void PlayerCharacter::UpdateRespawn()
{
	if (m_respawnTimer <= 0) return;

	++m_blinkCounter;
	--m_respawnTimer;

	if (m_respawnTimer == 0)
	{
		// Respawn: reset HP and return to spawn position.
		m_hp = kMaxHp;
		m_blinkCounter = 0;
		m_invincibleTimer = kInvincibleFrames;
		m_isBouncing = false;
		m_stompCombo = 0;
		m_movement.Initialize( m_map ); // Return to spawn using cached map
	}
}
