#pragma once

// 重力の向きを表す列挙型。
// int値として -1(Up) / +1(Down) を持ち、物理演算の符号計算に直接利用できる。
enum class GravityDirection : int
{
	Up = -1,
	Down = 1
};
