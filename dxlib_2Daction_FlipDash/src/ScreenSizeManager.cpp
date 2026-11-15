#include "ScreenSizeManager.h"
#include "Scene/BattleScene/map/StageInformation.h"
#include "GameInfo.h"
#include "DxLib.h"
#include <algorithm>

ScreenSizeManager::ScreenSizeManager()
    : m_virtualScreenHandle(-1)
    , m_monitorWidth(0)
    , m_monitorHeight(0)
    , m_logicalHeight(stage_information::kCameraHeight)
	, m_logicalWidth(0)
{}

ScreenSizeManager::~ScreenSizeManager() {
    if (m_virtualScreenHandle != -1) {
        // DxLib_Endが呼ばれると自動で解放されるため、明示的にDeleteGraphしなくても良い
    }
}

void ScreenSizeManager::SetupPreInit()
{
	m_monitorWidth  = GetSystemMetrics( SM_CXSCREEN );
	m_monitorHeight = GetSystemMetrics( SM_CYSCREEN );
	m_logicalHeight = stage_information::kCameraHeight;
	m_logicalWidth  = stage_information::kCameraWidth; // モニター解像度によらず固定（マルチプレイで視野を統一）

	SetGraphMode( m_monitorWidth, m_monitorHeight, 32 );
	ChangeWindowMode( TRUE );
	SetWindowStyleMode( 7 );
	SetMainWindowText( GameInfo::kTitle );
}

bool ScreenSizeManager::SetupPostInit()
{
	SetCurrentDirectory( _T( "resource" ) );
	m_virtualScreenHandle = MakeScreen( m_logicalWidth, m_logicalHeight, FALSE );
	if (m_virtualScreenHandle == -1) return false;
	SetDrawMode( DX_DRAWMODE_NEAREST );
	return true;
}

void ScreenSizeManager::BeginDraw() {
    SetDrawScreen(m_virtualScreenHandle);
    ClearDrawScreen();
}

void ScreenSizeManager::EndDraw() {
    SetDrawScreen(DX_SCREEN_BACK);
	ClearDrawScreen();

    float scaleX = (float)m_monitorWidth / m_logicalWidth;
    float scaleY = (float)m_monitorHeight / m_logicalHeight;
    float scale = (std::min)(scaleX, scaleY);

    int drawWidth = (int)(m_logicalWidth * scale);
    int drawHeight = (int)(m_logicalHeight * scale);

    int offsetX = (m_monitorWidth - drawWidth) / 2;
    int offsetY = (m_monitorHeight - drawHeight) / 2;

    DrawExtendGraph(offsetX, offsetY, offsetX + drawWidth, offsetY + drawHeight, m_virtualScreenHandle, TRUE);

    // 画面反映
    ScreenFlip();
	WaitVSync( 0 );
}

//マウスの位置を修正するためのメゾット
void ScreenSizeManager::ConvertMousePoint( int& mx, int& my ) const{
    float scaleX = (float)m_monitorWidth / m_logicalWidth;
    float scaleY = (float)m_monitorHeight / m_logicalHeight;
	float scale = ( std::min ) ( scaleX, scaleY );

	int drawWidth = ( int ) ( m_logicalWidth * scale );
	int drawHeight = ( int ) ( m_logicalHeight * scale );

	int offsetX = ( m_monitorWidth - drawWidth ) / 2;
	int offsetY = ( m_monitorHeight - drawHeight ) / 2;

	mx = ( int ) ( ( mx - offsetX ) / scale );
	my = ( int ) ( ( my - offsetY ) / scale );
}
