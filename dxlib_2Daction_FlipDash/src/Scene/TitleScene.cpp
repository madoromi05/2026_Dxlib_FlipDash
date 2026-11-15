#include "TitleScene.h"
#include "SceneChanger.h"
#include "SoundPath.h"
#include "GameInfo.h"

void TitleScene::Initialize( const NetworkContext& /*networkContext*/ )
{
	m_selectedIndex = 0;
	m_bgmHandle = LoadSoundMem( SoundPath::BGM::kTitle );
	if (m_bgmHandle != -1)
	{
		ChangeVolumeSoundMem( SoundPath::Volume::kBGM, m_bgmHandle );
		PlaySoundMem( m_bgmHandle, DX_PLAYTYPE_LOOP, TRUE );
	}
}

void TitleScene::Finalize()
{
	if (m_bgmHandle != -1)
	{
		StopSoundMem( m_bgmHandle );
		DeleteSoundMem( m_bgmHandle );
		m_bgmHandle = -1;
	}
}

void TitleScene::Update(SceneChanger* sceneChanger, float /*deltaTime*/,
	const ScreenSizeManager& screenSizeManager, NetworkContext& /*networkContext*/, InputHandler& input )
{
	int mx, my;
	GetMousePoint( &mx, &my );
	screenSizeManager.ConvertMousePoint( mx, my );

	// マウスホバーで選択インデックスを更新する
	const int btnYList[kItemCount] = {kBtnSingleY, kBtnMultiY, kBtnExitY};
	for (int i = 0; i < kItemCount; ++i)
	{
		if (IsInsideBtn( mx, my, btnYList[i] )) m_selectedIndex = i;
	}

	// キーボード上下で選択
	if (input.IsKeyTriggered( KEY_INPUT_UP ) && m_selectedIndex > 0)               --m_selectedIndex;
	if (input.IsKeyTriggered( KEY_INPUT_DOWN ) && m_selectedIndex < kItemCount - 1) ++m_selectedIndex;

	const bool spaceTriggered = input.IsKeyTriggered( KEY_INPUT_SPACE )
		|| input.IsKeyTriggered( KEY_INPUT_RETURN );
	const bool clickTriggered = input.IsMouseTriggered( MOUSE_INPUT_LEFT )
		&& IsMouseOver( m_selectedIndex, screenSizeManager );

	if (spaceTriggered || clickTriggered)
	{
		input.ConsumeKey( KEY_INPUT_SPACE );
		input.ConsumeKey( KEY_INPUT_RETURN );
		input.ConsumeMouse( MOUSE_INPUT_LEFT );

		if (m_selectedIndex == kItemSingle)
			sceneChanger->ChangeScene( SceneType::Battle );
		else if (m_selectedIndex == kItemMulti)
			sceneChanger->ChangeScene( SceneType::MultiMenu );
		else
			DxLib_End();
	}
}

void TitleScene::Draw( const ScreenSizeManager& screenSizeManager )
{
	const int titleColor = GetColor( 255, 255, 100 );
	const int normalColor = GetColor( 200, 200, 200 );
	const int selectedColor = GetColor( 255, 255, 0 );
	const int hoverBgColor = GetColor( 60, 60, 60 );
	const int borderColor = GetColor( 150, 150, 150 );

	DrawString( 220, 180, GameInfo::kTitle, titleColor );

	const int btnYList[kItemCount] = {kBtnSingleY, kBtnMultiY, kBtnExitY};
	const TCHAR* labels[kItemCount] = {_T( "SINGLE PLAY" ), _T( "MULTI PLAY" ), _T( "EXIT" )};

	for (int i = 0; i < kItemCount; ++i)
	{
		const int by = btnYList[i];
		const bool isSelected = ( m_selectedIndex == i );

		// ホバー時は背景を塗る
		if (isSelected)
		{
			DrawBox( kBtnX, by, kBtnX + kBtnW, by + kBtnH, hoverBgColor, TRUE );
		}
		DrawBox( kBtnX, by, kBtnX + kBtnW, by + kBtnH, borderColor, FALSE );

		const int color = isSelected ? selectedColor : normalColor;
		DrawString( kBtnX + 20, by + 18, labels[i], color );
	}
#ifdef _DEBUG
	// ボタン矩形の可視化
	const int debugColor = GetColor( 0, 200, 255 );
	for (int i = 0; i < kItemCount; ++i)
	{
		const int by = btnYList[i];
		DrawBox( kBtnX, by, kBtnX + kBtnW, by + kBtnH, debugColor, FALSE );
	}
#endif
}

bool TitleScene::IsMouseOver( int itemIndex ,const ScreenSizeManager& screenSizeManager) const
{
	int mx, my;
	GetMousePoint( &mx, &my );
	screenSizeManager.ConvertMousePoint( mx, my );
	const int btnYList[kItemCount] = {kBtnSingleY, kBtnMultiY, kBtnExitY};
	const int btnY = btnYList[itemIndex];
	return IsInsideBtn( mx, my, btnY );
}

bool TitleScene::IsInsideBtn( int mx, int my, int btnY ) const
{
	return mx >= kBtnX && mx <= kBtnX + kBtnW
		&& my >= btnY && my <= btnY + kBtnH;
}
