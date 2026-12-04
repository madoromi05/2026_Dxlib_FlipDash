#pragma once
#include "Scene/IScene.h"
#include "Network/NetworkClient.h"
#include "Input/InputHandler.h"
#include <string>
#include "DxLib.h"

// マルチプレイ用メニュー画面。
// ホスト（部屋を作る）またはゲスト（部屋IDを入力して参加）を選択し、
// NetworkClient を通じてC#サーバーと通信する。
class MultiMenuScene : public IScene
{
public:
	void Initialize( const NetworkContext& /*networkContext*/ ) override;
	void Update( SceneChanger* sceneChanger, float deltaTime,
		const ScreenSizeManager&, NetworkContext& networkContext , InputHandler& input ) override;
	void Draw( const ScreenSizeManager& ) override;
	void Finalize() override;

private:
	enum class State
	{
		SelectRole,    // ホスト/ゲスト選択
		InputRoomId,   // ゲスト：部屋ID入力中
		Connecting,    // サーバーへ接続中
		WaitingRoom,   // 待機室
		ConnectFailed, // サーバーから返事が無かったことを知らせ、時間がたったらタイトルへ戻る
	};

	static constexpr int kRoleCount = 2;
	static constexpr int kRoleHost  = 0;
	static constexpr int kRoleGuest = 1;

	static constexpr int kBtnW		= 240;
	static constexpr int kBtnH		= 60;
	static constexpr int kBtnX		= 280;
	static constexpr int kBtnHostY	= 280;
	static constexpr int kBtnGuestY = 380;
	
	State m_state = State::SelectRole;
	int   m_selectedIndex = 0;

	std::string        m_allowedChars;
	int                m_roomIdLength = 0;

	std::vector<TCHAR> m_roomId;
	int                m_roomIdLen = 0;

	RoomStateData m_roomState;
	std::string   m_errorMessage;

	// サーバーの返事を待っている秒数。ゲストは毎秒 Ping を再送する
	// 部屋を作る・部屋の設定を受け取る・部屋に入る、のどれも 10 秒で返事が無ければ接続できなかったとみなす
	float              m_connectingTimer = 0.0f;
	float              m_pingRetryTimer = 0.0f;
	float              m_connectFailedTimer = 0.0f;	// 接続できなかった知らせを出してからの秒数
	float              m_deltaTime = 0.0f;
	static constexpr float kConnectTimeoutSec = 10.0f;
	static constexpr float kPingRetryIntervalSec = 1.0f;
	static constexpr float kConnectFailedShowSec = 3.0f;	// 知らせを読めるだけ出してからタイトルへ戻す

	// Update中のみ有効なポインタ。コールバックからアクセスするために保持する。
	NetworkContext* m_networkContext = nullptr;
	SceneChanger* m_sceneChanger = nullptr;
	InputHandler* m_input = nullptr;

	void UpdateSelectRole( const ScreenSizeManager& );
	void UpdateInputRoomId();
	void UpdateWaitingRoom();
	void UpdateConnectFailed();

	// 返事を待つ時間を進める。時間切れなら接続を切って知らせの画面へ移り、true を返す
	bool TickConnectTimeout();

	void DrawSelectRole()  const;
	void DrawInputRoomId() const;
	void DrawWaitingRoom() const;
	void DrawConnectFailed() const;

	// NetworkClient のコールバックを登録する。
	void SetupNetworkCallbacks( NetworkContext& networkContext );
	static bool IsInsideBtn( int mx, int my, int btnY );

	int m_bgmHandle = -1;
};
