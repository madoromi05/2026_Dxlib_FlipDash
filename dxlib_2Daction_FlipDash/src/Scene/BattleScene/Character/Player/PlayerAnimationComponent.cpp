#include "PlayerAnimationComponent.h"
#include "ResourcePath.h"

void PlayerAnimationComponent::Initialize()
{
	const std::array<AnimationConfig, AnimationController<PlayerAnimState>::kStateCount> configs = {{
		{ ResourcePath::Player::kPlayerIdle,     6, 6, 1, 128, 128,  8, true  },
		{ ResourcePath::Player::kPlayerRun,      8, 8, 1, 128, 128, 10, true  },
		{ ResourcePath::Player::kPlayerDownJump, 6, 6, 1, 128, 128, 10, false },
		{ ResourcePath::Player::kPlayerJump,     6, 6, 1, 128, 128, 10, false },
		{ ResourcePath::Player::kPlayerJump,     6, 6, 1, 128, 128, 10, false },
		{ ResourcePath::Player::kPlayerDamaged,  2, 2, 1, 128, 128, 8, false },
	}};
	m_animController.Initialize( configs );
}

void PlayerAnimationComponent::Update( const PlayerAnimInput& input )
{
	UpdateAnimationState( input );
	m_animController.Update();
}

void PlayerAnimationComponent::UpdateAnimationState( const PlayerAnimInput& input )
{
	// 被弾中は最優先で Damaged アニメーション
	if (input.isDamaged)
	{
		m_animController.ChangeState( PlayerAnimState::Damaged );
		return;
	}

	// 跳ね返り中は着地まで Bounce アニメーションを維持する。
	if (input.isBouncing)
	{
		m_animController.ChangeState( PlayerAnimState::Bounce );
		return;
	}

	if (input.isGrounded)
	{
		if (std::abs( input.horizontalSpeed ) > 0.0f)
		{
			m_animController.ChangeState( PlayerAnimState::Walk );
		}
		else
		{
			m_animController.ChangeState( PlayerAnimState::Idle );
		}
		return;
	}

	if (!input.isFallingInGravity)
	{
		m_animController.ChangeState( PlayerAnimState::Jump );
	}
	else
	{
		m_animController.ChangeState( PlayerAnimState::Falling );
	}
}

void PlayerAnimationComponent::Draw( float x, float y, const PlayerAnimInput& input ) const
{
	const DrawOrientation orientation
	{
		input.isFacingLeft,
		input.isGravityUp
	};
	m_animController.Draw( x, y, kDrawWidth, kDrawHeight, orientation );
}
