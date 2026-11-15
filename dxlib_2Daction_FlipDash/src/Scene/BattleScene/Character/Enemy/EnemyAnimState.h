#pragma once
// 敵キャラクター専用のアニメーションステート。
// Count は AnimationController のステート数計算にのみ使用し、
// 実際のステートとして ChangeState() に渡してはならない。
enum class EnemyAnimState
{
	Walk = 0,
	Damaged,
	Dead,
	Count
};
