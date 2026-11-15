#pragma once
#include "NetworkMessage.h"
#include <string>
#include <functional>
#include <thread>
#include <mutex>
#include <atomic>
#include <queue>
#include <optional>
#include <fstream>
#include <sstream>

// WinSock2 を使った非同期UDP通信クライアント。
// 受信は別スレッドで常時待機し、受信したパケットをコールバックで通知する。
//
// 使い方:
//   1. Connect() でサーバーに接続する。
//   2. 毎フレーム PollEvents() を呼び、受信イベントを処理する。
//   3. CreateRoom() / JoinRoom() / SendInput() で送信する。
//   4. アプリ終了時に Disconnect() を呼ぶ。
class NetworkClient
{
public:
	NetworkClient();
	~NetworkClient();

	NetworkClient( const NetworkClient& ) = delete;
	NetworkClient& operator=( const NetworkClient& ) = delete;

	bool ConnectServer( const std::string& host, int port );
	bool IsConnected() const { return m_isConnected; }
	void Disconnect();

	// 送信
	void SendPing();
	void CreateRoom( const std::string& playerName );
	void JoinRoom( const std::string& roomId, const std::string& playerName );
	void StartGame( const std::string& roomId );
	void SendEnemyDamage( int enemyId, int damage );
	void SendEnemyInit( const std::vector<EnemyInitEntry>& enemies );
	void SendEnemyPositions( const std::vector<EnemyPositionEntry>& enemies );
	void SendLeaveRoom();
	void SendInput(
		int playerId,
		bool isRightPressed,
		bool isLeftPressed,
		bool isJumpTriggered,
		bool isGravityUpTriggered,
		bool isGravityDownTriggered,
		float x,
		float y,
		bool isFacingLeft,
		bool isGrounded,
		bool isGravityUp,
		bool isBouncing,
		bool isMoving,
		bool isGoalReached = false );

	// 各イベントはメインスレッドの PollEvents() 内で呼ばれる。
	std::function<void()>                    OnPong;
	std::function<void( RoomConfigData )>    OnRoomConfig;
	std::function<void( RoomStateData )>     OnRoomState;
	std::function<void( GameStateData )>     OnGameState;
	std::function<void( EnemyInitData )>     OnEnemyInit;
	std::function<void( std::string )>       OnError;

	// 受信キューを処理してコールバックを呼ぶ。毎フレーム呼ぶこと。
	void PollEvents();

	// BattleScene より前に届いた EnemyInit を保持する。取り出したら空になる。
	std::optional<EnemyInitData> ConsumePendingEnemyInit();
private:
	// 受信スレッドから受け取るイベントの種別。
	struct ReceivedEvent
	{
		PacketType  type;
		std::string payload;
	};

	void ReceiveLoop();
	void Send( PacketType type, const std::string& payload );

	// JSONから各データを解析する簡易パーサー。
	// 外部ライブラリ不使用のため手動でキーを検索する。
	RoomStateData ParseRoomState( const std::string& json ) const;
	GameStateData ParseGameState( const std::string& json ) const;
	RoomConfigData ParseRoomConfig( const std::string& json ) const;

	EnemyInitData ParseEnemyInit( const std::string& json ) const;

	// JSONから文字列値を取得するユーティリティ。
	// キーが見つからない場合は空文字を返す。
	std::string ExtractString( const std::string& json, const std::string& key ) const;

	// JSONから数値を取得するユーティリティ。
	float ExtractFloat( const std::string& json, const std::string& key ) const;
	int   ExtractInt( const std::string& json, const std::string& key ) const;
	bool  ExtractBool( const std::string& json, const std::string& key ) const;

	// JSON配列の各要素を文字列として返す。
	std::vector<std::string> ExtractArray( const std::string& json, const std::string& key ) const;

	// JSON配列内のオブジェクトリストを返す（各要素が "{...}" 形式）。
	std::vector<std::string> ExtractObjectArray( const std::string& json, const std::string& key ) const;

	uintptr_t         m_socket;       // SOCKET型をWinSock非依存で保持する
	std::atomic<bool> m_isConnected;
	std::thread       m_receiveThread;

	// 受信スレッド → メインスレッドへのイベントキュー。
	std::mutex                  m_queueMutex;
	std::queue<ReceivedEvent>   m_eventQueue;

	// OnEnemyInit 未設定のときに届いた EnemyInit（1件のみ保持）。
	std::optional<EnemyInitData> m_pendingEnemyInit;

	static constexpr int kBufferSize = 4096;
};
