#pragma once

// プレイヤー専用のアニメーションステート。
// Count は AnimationController のステート数計算にのみ使用し、
// 実際のステートとして ChangeState() に渡してはならない。
enum class PlayerAnimState
{
	Idle = 0,
	Walk,
	Falling,
	Jump,
	Bounce,
	Damaged,
	Count
};
