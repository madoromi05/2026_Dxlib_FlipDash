#include "MultiMenuScene.h"
#include "Scene/SceneChanger.h"
#include "Network/NetworkContext.h"
#include "SoundPath.h"
#include <Dxlib.h>
#include <memory>
#include <cstdio>

void MultiMenuScene::Initialize( const NetworkContext& /*networkContext*/ )
{
	m_state = State::SelectRole;
	m_selectedIndex = 0;
	m_roomIdLen		= 0;
	m_roomId.clear();
	m_errorMessage.clear();
	m_roomState		= {};
	m_networkContext= nullptr;
	m_sceneChanger	= nullptr;
	m_allowedChars.clear();
	m_roomIdLength = 0;
	m_connectingTimer = 0.0f;
	m_pingRetryTimer = 0.0f;
	m_connectFailedTimer = 0.0f;

	m_bgmHandle = LoadSoundMem( SoundPath::BGM::kTitle );
	if (m_bgmHandle != -1)
	{
		ChangeVolumeSoundMem( SoundPath::Volume::kBGM, m_bgmHandle );
		PlaySoundMem( m_bgmHandle, DX_PLAYTYPE_LOOP, TRUE );
	}
}

void MultiMenuScene::Finalize()
{
	if (m_networkContext != nullptr && m_networkContext->client)
	{
		m_networkContext->client->OnRoomConfig = nullptr;
		m_networkContext->client->OnRoomState = nullptr;
		m_networkContext->client->OnGameState = nullptr;
		m_networkContext->client->OnError = nullptr;
		m_networkContext->client->OnPong = nullptr;
	}
	m_networkContext = nullptr;
	m_sceneChanger = nullptr;

	if (m_bgmHandle != -1)
	{
		StopSoundMem( m_bgmHandle );
		DeleteSoundMem( m_bgmHandle );
		m_bgmHandle = -1;
	}
}

void MultiMenuScene::Update(
	SceneChanger* sceneChanger, float deltaTime,
	const ScreenSizeManager& screenSizeManager, NetworkContext& networkContext
	, InputHandler& input )
{
	// Update中だけポインタを保持してコールバックからアクセスできるようにする。
	m_networkContext = &networkContext;
	m_sceneChanger = sceneChanger;
	m_deltaTime = deltaTime;
	m_input		= &input;

	if (networkContext.IsMultiplayer())
	{
		networkContext.client->PollEvents();
	}

	switch (m_state)
	{
	case State::SelectRole:    UpdateSelectRole( screenSizeManager ); break;
	case State::InputRoomId:   UpdateInputRoomId();                   break;
	case State::Connecting:    TickConnectTimeout();                  break;	// 返事が来れば OnRoomState が待機室へ移すので、ここでは時間切れだけを見る
	case State::WaitingRoom:   UpdateWaitingRoom();                   break;
	case State::ConnectFailed: UpdateConnectFailed();                 break;
	}
}

void MultiMenuScene::UpdateSelectRole( const ScreenSizeManager& screenSizeManager )
{
	int mx, my;
	GetMousePoint( &mx, &my );
	screenSizeManager.ConvertMousePoint( mx, my );

	if (IsInsideBtn( mx, my, kBtnHostY ))  m_selectedIndex = kRoleHost;
	if (IsInsideBtn( mx, my, kBtnGuestY )) m_selectedIndex = kRoleGuest;

	if (CheckHitKey( KEY_INPUT_UP ) && m_selectedIndex > 0)                --m_selectedIndex;
	if (CheckHitKey( KEY_INPUT_DOWN ) && m_selectedIndex < kRoleCount - 1) ++m_selectedIndex;

	const bool spaceTriggered = m_input->IsKeyTriggered( KEY_INPUT_SPACE )
    || m_input->IsKeyTriggered( KEY_INPUT_RETURN );
	const bool clickTriggered = m_input->IsMouseTriggered( MOUSE_INPUT_LEFT )
    && IsInsideBtn( mx, my, m_selectedIndex == kRoleHost ? kBtnHostY : kBtnGuestY );

	if (spaceTriggered || clickTriggered)
	{
    m_input->ConsumeKey( KEY_INPUT_SPACE );
    m_input->ConsumeKey( KEY_INPUT_RETURN );
    m_input->ConsumeMouse( MOUSE_INPUT_LEFT );
		m_errorMessage.clear();

		auto client = std::make_unique<NetworkClient>();
		if (!client->ConnectServer( m_networkContext->serverHost, m_networkContext->serverPort ))
		{
			m_errorMessage = "サーバーへの接続に失敗しました。";
			return;
		}

		// NetworkContext にクライアントを移譲してコールバックを登録する。
		m_networkContext->client = std::move( client );
		SetupNetworkCallbacks( *m_networkContext );
		m_connectingTimer = 0.0f;

		if (m_selectedIndex == kRoleHost)
		{
			m_networkContext->isHost = true;
			m_networkContext->client->CreateRoom( "Player" );
			m_state = State::Connecting;
		}
		else
		{
			m_networkContext->isHost = false;
			m_networkContext->client->SendPing();
			m_state = State::InputRoomId;
			m_roomIdLen = 0;
			m_roomId.clear();
			m_pingRetryTimer = 0.0f;
		}
	}

	if (CheckHitKey( KEY_INPUT_ESCAPE ))
	{
		m_sceneChanger->ChangeScene( SceneType::Title );
	}
}

void MultiMenuScene::UpdateInputRoomId()
{
	if (m_allowedChars.empty() || m_roomIdLength <= 0)
	{
		if (TickConnectTimeout()) { return; }
		m_pingRetryTimer += m_deltaTime;

		// 1秒ごとにPingを再送する。
		if (m_pingRetryTimer >= kPingRetryIntervalSec)
		{
			m_pingRetryTimer = 0.0f;
			m_networkContext->client->SendPing();
		}
		return;
	}
	const int maxLen = m_roomIdLength;

	const char triggered = m_input ->GetTriggeredChar();
	if (triggered != '\0' && m_roomIdLen < maxLen)
	{
		const bool isAllowed = ( std::strchr( m_allowedChars.c_str(), triggered ) != nullptr ); if (isAllowed)
		{
			m_roomId[m_roomIdLen++] = static_cast< TCHAR >( triggered );
			m_roomId[m_roomIdLen] = _T( '\0' );
		}
	}

	if (m_input->IsKeyTriggered( KEY_INPUT_BACK ) && m_roomIdLen > 0)
		m_roomId[--m_roomIdLen] = _T( '\0' );

	const bool spaceTriggered = m_input->IsKeyTriggered( KEY_INPUT_SPACE )
		|| m_input->IsKeyTriggered( KEY_INPUT_RETURN );

	if (spaceTriggered && m_roomIdLen == maxLen)
	{
		std::string roomIdStr;
		for (int i = 0; i < m_roomIdLen; ++i)
			roomIdStr += static_cast< char >( m_roomId[i] );
		m_networkContext->client->JoinRoom( roomIdStr, "Player" );
		m_connectingTimer = 0.0f;	// 部屋の設定を受け取った後、部屋に入る返事も 10 秒待つ
		m_state = State::Connecting;
	}

	if (CheckHitKey( KEY_INPUT_ESCAPE ))
		m_state = State::SelectRole;
}


void MultiMenuScene::UpdateWaitingRoom()
{
	if (m_roomState.isGameStarted)
	{
		m_sceneChanger->ChangeScene( SceneType::Battle );
		return;
	}

	const bool spaceTriggered = m_input->IsKeyTriggered( KEY_INPUT_SPACE )
		|| m_input->IsKeyTriggered( KEY_INPUT_RETURN );

	if (spaceTriggered && !m_roomState.playerNames.empty())
	{
		m_networkContext->client->StartGame( m_networkContext->roomId );
	}

	if (CheckHitKey( KEY_INPUT_ESCAPE ))
	{
		m_sceneChanger->ChangeScene( SceneType::Title );
	}
}

void MultiMenuScene::UpdateConnectFailed()
{
	m_connectFailedTimer += m_deltaTime;
	if (m_connectFailedTimer >= kConnectFailedShowSec)
	{
		m_sceneChanger->ChangeScene( SceneType::Title );
	}
}

bool MultiMenuScene::TickConnectTimeout()
{
	m_connectingTimer += m_deltaTime;
	if (m_connectingTimer < kConnectTimeoutSec) { return false; }

	m_networkContext->client->Disconnect();	// 遅れて届いた返事で待機室へ進まないよう、知らせを出す前に切る
	m_networkContext->client.reset();
	m_connectFailedTimer = 0.0f;
	m_state = State::ConnectFailed;
	return true;
}

// 描画

void MultiMenuScene::Draw( const ScreenSizeManager& )
{
	switch (m_state)
	{
	case State::SelectRole:  DrawSelectRole();  break;
	case State::Connecting:
		DrawString( 200, 300, _T( "Connecting..." ), GetColor( 200, 200, 200 ) );
		break;
	case State::InputRoomId: DrawInputRoomId(); break;
	case State::WaitingRoom: DrawWaitingRoom(); break;
	case State::ConnectFailed: DrawConnectFailed(); break;
	}

	if (!m_errorMessage.empty())
		DrawString( 180, 560, _T( "接続エラー" ), GetColor( 255, 80, 80 ) );
}

void MultiMenuScene::DrawSelectRole() const
{
	const int titleColor = GetColor( 255, 255, 100 );
	const int normalColor = GetColor( 200, 200, 200 );
	const int selectedColor = GetColor( 255, 255, 0 );
	const int hoverBgColor = GetColor( 60, 60, 60 );
	const int borderColor = GetColor( 150, 150, 150 );
	const int hintColor = GetColor( 120, 120, 120 );

	DrawString( 220, 160, _T( "MULTI PLAY" ), titleColor );
	DrawString( 210, 220, _T( "SELECT YOUR ROLE" ), normalColor );

	const int    btnYList[kRoleCount] = {kBtnHostY, kBtnGuestY};
	const TCHAR* labels[kRoleCount] = {
		_T( "HOST  ( Create Room )" ),
		_T( "GUEST ( Join Room )" )
	};

	for (int i = 0; i < kRoleCount; ++i)
	{
		const int  by = btnYList[i];
		const bool isSelected = ( m_selectedIndex == i );
		if (isSelected)
			DrawBox( kBtnX, by, kBtnX + kBtnW, by + kBtnH, hoverBgColor, TRUE );
		DrawBox( kBtnX, by, kBtnX + kBtnW, by + kBtnH, borderColor, FALSE );
		DrawString( kBtnX + 12, by + 18, labels[i], isSelected ? selectedColor : normalColor );
	}
	DrawString( 210, 480, _T( "ESC : Back to Title" ), hintColor );
}

void MultiMenuScene::DrawInputRoomId() const
{
	const int titleColor	= GetColor( 255, 255, 100 );
	const int normalColor	= GetColor( 200, 200, 200 );
	const int inputColor	= GetColor( 255, 255, 255 );
	const int hintColor		= GetColor( 120, 120, 120 );
	const int boxColor		= GetColor( 60, 60, 60 );
	const int borderColor	= GetColor( 150, 150, 150 );
	const int waitingColor  = GetColor( 255, 200, 0 );

	DrawString( 200, 160, _T( "ENTER ROOM ID" ), titleColor );
	if (m_allowedChars.empty() || m_roomIdLength <= 0)
	{
		DrawString( 180, 300, _T( "接続中..." ), waitingColor );
		DrawString( 180, 425, _T( "ESC : Back to Title" ), hintColor );
		return;
	}
	DrawString( 180, 220, _T( "6-character room ID (A-Z, 2-9)" ), normalColor );

	constexpr int kBoxX = 180, kBoxY = 300, kBoxW = 440, kBoxH = 60;
	DrawBox( kBoxX, kBoxY, kBoxX + kBoxW, kBoxY + kBoxH, boxColor, TRUE );
	DrawBox( kBoxX, kBoxY, kBoxX + kBoxW, kBoxY + kBoxH, borderColor, FALSE );
	if (!m_roomId.empty())
	{
		DrawString( kBoxX + 12, kBoxY + 18, m_roomId.data(), inputColor );
	}
	DrawString( 180, 400, _T( "ENTER : Connect (need 6 chars)" ), hintColor );
	DrawString( 180, 425, _T( "ESC : Back to Title" ), hintColor );
}

void MultiMenuScene::DrawWaitingRoom() const
{
	const int titleColor	= GetColor( 255, 255, 100 );
	const int normalColor	= GetColor( 200, 200, 200 );
	const int hintColor		= GetColor( 120, 120, 120 );

	DrawString( 200, 160, _T( "WAITING ROOM" ), titleColor );

	const std::wstring roomIdW( m_roomState.roomId.begin(), m_roomState.roomId.end() );
	const std::wstring roomIdDisplay = L"Room ID: " + roomIdW;
	DrawString( 200, 220, roomIdDisplay.c_str(), GetColor( 255, 200, 0 ) );

	DrawString( 200, 280, _T( "Players:" ), normalColor );
	for (int i = 0; i < static_cast< int >( m_roomState.playerNames.size() ); ++i)
	{
		const std::wstring nameW(
			m_roomState.playerNames[i].begin(),
			m_roomState.playerNames[i].end() );
		DrawString( 220, 310 + i * 30, nameW.c_str(), normalColor );
	}

	DrawString( 200, 500, _T( "ENTER : Start Game (Host only)" ), hintColor );
	DrawString( 200, 525, _T( "ESC : Back to Title" )					, hintColor );
}

void MultiMenuScene::DrawConnectFailed() const
{
	const int errorColor	= GetColor( 255, 80, 80 );
	const int normalColor	= GetColor( 200, 200, 200 );
	constexpr int kMessageX		= 180;
	constexpr int kMessageY		= 300;
	constexpr int kLineSpacing	= 40;

	DrawString( kMessageX, kMessageY, _T( "サーバーに接続できませんでした。" ), errorColor );
	DrawString( kMessageX, kMessageY + kLineSpacing, _T( "タイトルに戻ります。" ), normalColor );
}

// コールバック登録

void MultiMenuScene::SetupNetworkCallbacks( NetworkContext& networkContext )
{
	networkContext.client->OnRoomConfig = [this]( const RoomConfigData& data )
		{
			m_allowedChars = data.chars;
			m_roomIdLength = data.length;
			m_roomId.assign( m_roomIdLength + 1, _T( '\0' ) );
		};

	networkContext.client->OnRoomState = [this, &networkContext]( const RoomStateData& data )
		{
			m_roomState = data;
			networkContext.roomId = data.roomId;
			networkContext.mapSeed = data.mapSeed;

			if (networkContext.playerId == -1)
			{
				networkContext.playerId = data.myPlayerId;
			}

#ifdef _DEBUG
			{
				char dbgBuf[256];
				std::snprintf( dbgBuf, sizeof( dbgBuf ),
					"[MultiMenuScene::OnRoomState] mapSeed=%u  isGameStarted=%d"
					"  playerId=%d  isHost=%d\n",
					data.mapSeed, (int)data.isGameStarted,
					data.myPlayerId, (int)networkContext.isHost );
				OutputDebugStringA( dbgBuf );
			}
#endif

			m_roomIdLen = static_cast< int >( data.roomId.size() );
			for (int i = 0; i < m_roomIdLen && i < m_roomIdLength; ++i)
				m_roomId[i] = static_cast< TCHAR >( data.roomId[i] );
			m_roomId[m_roomIdLen] = _T( '\0' );

			m_state = State::WaitingRoom;
		};

	networkContext.client->OnGameState = [this]( GameStateData )
		{
			m_roomState.isGameStarted = true;
		};

	networkContext.client->OnError = [this, &networkContext]( const std::string& message )
		{
			m_errorMessage = message;
			networkContext.client->Disconnect();
			networkContext.client.reset();
			m_state = State::SelectRole;
		};

	networkContext.client->OnPong = []() {};
}

bool MultiMenuScene::IsInsideBtn( int mx, int my, int btnY )
{
	return mx >= kBtnX && mx <= kBtnX + kBtnW
		&& my >= btnY && my <= btnY + kBtnH;
}
