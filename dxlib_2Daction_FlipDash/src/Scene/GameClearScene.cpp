#include "GameClearScene.h"
#include "SceneChanger.h"
#include "DxLib.h"
#include "SoundPath.h"

void GameClearScene::Initialize( const NetworkContext& /*networkContext*/ )
{
	m_bgmHandle = LoadSoundMem( SoundPath::BGM::kClear );
	if (m_bgmHandle != -1)
	{
		ChangeVolumeSoundMem( SoundPath::Volume::kBGM, m_bgmHandle );
		PlaySoundMem( m_bgmHandle, DX_PLAYTYPE_BACK, TRUE );
	}
}

void GameClearScene::Finalize()
{
	if (m_bgmHandle != -1)
	{
		StopSoundMem( m_bgmHandle );
		DeleteSoundMem( m_bgmHandle );
		m_bgmHandle = -1;
	}
}

void GameClearScene::Update(
	SceneChanger* sceneChanger, float /*deltaTime*/,
	const ScreenSizeManager& screenSizeManager,
	NetworkContext& /*networkContext*/, InputHandler& input )
{
	int mx, my;
	GetMousePoint( &mx, &my );
	screenSizeManager.ConvertMousePoint( mx, my );

	const bool spaceTriggered = input.IsKeyTriggered( KEY_INPUT_SPACE )
		|| input.IsKeyTriggered( KEY_INPUT_RETURN );
	const bool clickTriggered = input.IsMouseTriggered( MOUSE_INPUT_LEFT )
		&& mx >= kBtnX && mx <= kBtnX + kBtnW
		&& my >= kBtnTitleY && my <= kBtnTitleY + kBtnH;

	if (spaceTriggered || clickTriggered)
	{
		input.ConsumeKey( KEY_INPUT_SPACE );
		input.ConsumeKey( KEY_INPUT_RETURN );
		input.ConsumeMouse( MOUSE_INPUT_LEFT );
		sceneChanger->ChangeScene( SceneType::Title );
	}
}

void GameClearScene::Draw( const ScreenSizeManager& )
{
	DrawString( 300, 300, _T( "GAME CLEAR" ), GetColor( 255, 255, 0 ) );

	DrawBox( kBtnX, kBtnTitleY, kBtnX + kBtnW, kBtnTitleY + kBtnH,
		GetColor( 60, 60, 60 ), TRUE );
	DrawBox( kBtnX, kBtnTitleY, kBtnX + kBtnW, kBtnTitleY + kBtnH,
		GetColor( 150, 150, 150 ), FALSE );
	DrawString( kBtnX + 20, kBtnTitleY + 18, _T( "BACK TO TITLE" ), GetColor( 255, 255, 255 ) );
}
