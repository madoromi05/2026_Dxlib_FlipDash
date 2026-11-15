#pragma once
#include <tchar.h>

namespace SoundPath
{
	namespace SE
	{
		constexpr const TCHAR* kStomp  = _T( "Sound/se_stomp.wav" );
		constexpr const TCHAR* kJump   = _T( "Sound/se_jump.wav" );
		constexpr const TCHAR* kDamage = _T( "Sound/se_damage.wav" );
	}
	namespace BGM
	{
		constexpr const TCHAR* kBattle   = _T( "Sound/bgm_battle.wav" );
		constexpr const TCHAR* kTitle    = _T( "Sound/bgm_title.wav" );
		constexpr const TCHAR* kClear    = _T( "Sound/bgm_clear.wav" );
	}

	// 音量定数 (0〜255)  ← ここを変えるだけで全体の音量を調整できる
	namespace Volume
	{
		constexpr int kSE  = 150; // SE 音量
		constexpr int kBGM = 100; // BGM 音量
	}
}
