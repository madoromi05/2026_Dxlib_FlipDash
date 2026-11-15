#include "PlayerHpUI.h"
#include "ResourcePath.h"
#include "DxLib.h"

PlayerHpUI::PlayerHpUI()
	: m_heartImageHandle( -1 )
{
}

void PlayerHpUI::Initialize()
{
	m_heartImageHandle = LoadGraph( ResourcePath::UI::kHeart );
}

void PlayerHpUI::Draw( int currentHp, int maxHp ) const
{
	for (int i = 0; i < maxHp; ++i)
	{
		const int x = kDrawX + i * ( kHeartSize + kHeartSpacing );
		const int y = kDrawY;

		if (i < currentHp)
		{
			DrawGraph( x, y, m_heartImageHandle, TRUE );
		}
		else
		{
			// 空ハートはグレーアウトで代用する。
			SetDrawBlendMode( DX_BLENDMODE_ALPHA, 80 );
			DrawGraph( x, y, m_heartImageHandle, TRUE );
			SetDrawBlendMode( DX_BLENDMODE_NOBLEND, 0 );
		}
	}
}
