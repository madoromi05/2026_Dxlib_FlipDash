#pragma once
#include <tchar.h>

namespace ResourcePath
{
	namespace Map
	{
		constexpr const TCHAR* kMapCSV1 = _T("mapData1.csv");
		constexpr const TCHAR* kBackground = _T("Image/Background.png");
		constexpr const TCHAR* kTileMap = _T("Image/Tileset.png");
		constexpr const TCHAR* kTree = _T("Image/Tree.png");
		constexpr const TCHAR* kBush = _T("Image/Bush.png");
		constexpr const TCHAR* kGoal = _T("Image/goal.png");
	}

	namespace Player
	{
		constexpr const TCHAR* kPlayerIdle = _T("Image/Player/Idle.png");
		constexpr const TCHAR* kPlayerJump = _T("Image/Player/Jump.png");
		constexpr const TCHAR* kPlayerDownJump = _T("Image/Player/DownJump.png");
		constexpr const TCHAR* kPlayerRun = _T("Image/Player/Run.png");
		constexpr const TCHAR* kPlayerDamaged = _T( "Image/Player/Run.png" );

	}

	namespace Enemy
	{
		constexpr const TCHAR* kSlime = _T( "Image/Enemy/SlimeWalk.png" );
		constexpr const TCHAR* kGhostIdle = _T( "Image/Enemy/GhostIdle.png" );
		constexpr const TCHAR* kGhostWalk = _T( "Image/Enemy/GhostWalk.png" );
		constexpr const TCHAR* kAlert = _T( "Image/exclamationMark.png" );
	}

	namespace UI
	{
		constexpr const TCHAR* kHeart = _T("Image/heart.png");
	}
}
