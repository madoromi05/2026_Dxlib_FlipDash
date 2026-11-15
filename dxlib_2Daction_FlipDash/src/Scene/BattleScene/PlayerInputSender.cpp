#include "PlayerInputSender.h"
#include "Character/Player/PlayerMovementController.h"

void PlayerInputSender::Update(
	NetworkClient& client,
	int playerId,
	const PlayerCharacter& player )
{
	const auto& movement = player.GetMovement();

	const bool jumpNow = !movement.IsGrounded() && !movement.IsFallingInGravityDirection();
	const bool gravityUpNow = ( movement.GetGravityDirection() == GravityDirection::Up );
	const bool gravityDownNow = ( movement.GetGravityDirection() == GravityDirection::Down );

	const bool jumpTriggered = jumpNow && !m_prevJump;
	const bool gravityUpTriggered = gravityUpNow && !m_prevGravityUp;
	const bool gravityDownTriggered = gravityDownNow && !m_prevGravityDown;

	InputSnapshot snap {
		movement.GetHorizontalSpeed() > 0.0f,
		movement.GetHorizontalSpeed() < 0.0f,
		movement.GetX(), movement.GetY(),
		movement.IsFacingLeft(), movement.IsGrounded(),
		gravityUpNow, player.IsBouncing(),
		movement.GetHorizontalSpeed() != 0.0f,
		player.IsGoalReached()
	};

	const bool anyTrigger = jumpTriggered || gravityUpTriggered || gravityDownTriggered;
	if (snap == m_prevSnapshot && !anyTrigger) {
		m_prevJump = jumpNow; m_prevGravityUp = gravityUpNow; m_prevGravityDown = gravityDownNow;
		return;
	}
	client.SendInput( playerId, snap.isRightPressed, snap.isLeftPressed,
		jumpTriggered, gravityUpTriggered, gravityDownTriggered,
		snap.x, snap.y, snap.isFacingLeft, snap.isGrounded,
		snap.isGravityUp, snap.isBouncing, snap.isMoving, snap.isGoalReached );

	m_prevSnapshot = snap;
	m_prevJump = jumpNow; m_prevGravityUp = gravityUpNow; m_prevGravityDown = gravityDownNow;
}
