#include "NetworkClient.h"
#include <winsock2.h>
#include <ws2tcpip.h>
#include <sstream>
#include <stdexcept>
#include <optional>
#include <utility>

#pragma comment(lib, "Ws2_32.lib")

// std::to_string(float) はロケール依存で小数点が "," になる環境があるため、
// JSON送信用に必ずピリオドを使う独自変換関数を用意する。
static std::string FloatToJsonString(float value)
{
	char buf[64];
	std::snprintf(buf, sizeof(buf), "%.6g", value);
	return buf;
}

NetworkClient::NetworkClient()
	: m_socket( static_cast< uintptr_t >( INVALID_SOCKET ) )
	, m_isConnected( false )
{
	WSADATA wsaData;
	if (WSAStartup( MAKEWORD( 2, 2 ), &wsaData ) != 0)
	{
		throw std::runtime_error( "WSAStartup に失敗しました。" );
	}
}

NetworkClient::~NetworkClient()
{
	Disconnect();
	WSACleanup();
}

bool NetworkClient::ConnectServer( const std::string& host, int port )
{
	SOCKET sock = socket( AF_INET, SOCK_DGRAM, IPPROTO_UDP );
	if (sock == INVALID_SOCKET) return false;

	sockaddr_in serverAddr {};
	serverAddr.sin_family = AF_INET;
	serverAddr.sin_port = htons( static_cast< u_short >( port ) );
	inet_pton( AF_INET, host.c_str(), &serverAddr.sin_addr );

	// UDPはconnectで送信先を固定する（receiveでも同じアドレスからのみ受け取る）。
	if (connect( sock, reinterpret_cast< sockaddr* >( &serverAddr ), sizeof( serverAddr ) ) != 0)
	{
		closesocket( sock );
		return false;
	}

	m_socket = static_cast< uintptr_t >( sock );
	m_isConnected = true;

	m_receiveThread = std::thread( &NetworkClient::ReceiveLoop, this );
	return true;
}

void NetworkClient::Disconnect()
{
	if (!m_isConnected) return;

	m_isConnected = false;
	closesocket( static_cast< SOCKET >( m_socket ) );
	m_socket = static_cast< uintptr_t >( INVALID_SOCKET );

	if (m_receiveThread.joinable())
	{
		m_receiveThread.join();
	}
}

// 送信
void NetworkClient::SendPing()
{
	Send( PacketType::Ping, "" );
}

void NetworkClient::CreateRoom( const std::string& playerName )
{
	// C#サーバーの CreateRoomPayload に合わせたJSON。
	const std::string json = "{\"playerName\":\"" + playerName + "\"}";
	Send( PacketType::CreateRoom, json );
}

void NetworkClient::JoinRoom( const std::string& roomId, const std::string& playerName )
{
	const std::string json =
		"{\"roomId\":\"" + roomId + "\","
		"\"playerName\":\"" + playerName + "\"}";
	Send( PacketType::JoinRoom, json );
}

void NetworkClient::StartGame( const std::string& roomId )
{
	// サーバー側は payload をそのまま roomId として使う。
	const std::string json = "\"" + roomId + "\"";
	Send( PacketType::StartGame, json );
}

void NetworkClient::SendEnemyDamage( int enemyId, int damage )
{
	const std::string json =
		"{\"enemyId\":" + std::to_string( enemyId ) + ","
		"\"damage\":" + std::to_string( damage ) + "}";
	Send( PacketType::EnemyDamage, json );
}

void NetworkClient::SendInput(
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
	bool isGoalReached )
{
	auto boolStr = []( bool b ) { return b ? "true" : "false"; };

	const std::string json =
		"{\"playerId\":" + std::to_string( playerId ) + ","
		"\"isRightPressed\":" + boolStr( isRightPressed ) + ","
		"\"isLeftPressed\":" + boolStr( isLeftPressed ) + ","
		"\"isJumpTriggered\":" + boolStr( isJumpTriggered ) + ","
		"\"isGravityUpTriggered\":" + boolStr( isGravityUpTriggered ) + ","
		"\"isGravityDownTriggered\":" + boolStr( isGravityDownTriggered ) + ","
		"\"x\":" + FloatToJsonString(x) + ","
		"\"y\":" + FloatToJsonString(y) + ","
		"\"isFacingLeft\":" + boolStr( isFacingLeft ) + ","
		"\"isGrounded\":" + boolStr( isGrounded ) + ","
		"\"isGravityUp\":" + boolStr( isGravityUp ) + ","
		"\"isBouncing\":" + boolStr( isBouncing ) + ","
		"\"isMoving\":" + boolStr( isMoving ) + ","
		"\"isGoalReached\":" + boolStr( isGoalReached ) + "}";
	Send( PacketType::PlayerInput, json );
}

void NetworkClient::Send( PacketType type, const std::string& payload )
{
	if (!m_isConnected) return;

	// フォーマット: [1byte: PacketType][残り: UTF-8 JSON]
	std::vector<char> buf;
	buf.reserve( 1 + payload.size() );
	buf.push_back( static_cast< char >( type ) );
	buf.insert( buf.end(), payload.begin(), payload.end() );

	send( static_cast< SOCKET >( m_socket ),
		buf.data(), static_cast< int >( buf.size() ), 0 );
}

// 受信ループ（別スレッド）
void NetworkClient::ReceiveLoop()
{
	char buffer[kBufferSize];

	while (m_isConnected)
	{
		const int received = recv(
			static_cast< SOCKET >( m_socket ),
			buffer, kBufferSize, 0 );

		if (received <= 0) break;

		const auto type = static_cast< PacketType >( static_cast< uint8_t >( buffer[0] ) );
		const std::string payload( buffer + 1, buffer + received );

		// イベントキューに積んでメインスレッドに渡す。
		{
			std::lock_guard<std::mutex> lock( m_queueMutex );
			m_eventQueue.push( {type, payload} );
		}
	}
}

// イベント処理（メインスレッドで毎フレーム呼ぶ）
void NetworkClient::PollEvents()
{
	std::queue<ReceivedEvent> localQueue;
	{
		std::lock_guard<std::mutex> lock( m_queueMutex );
		std::swap( localQueue, m_eventQueue );
	}

	while (!localQueue.empty())
	{
		const auto& ev = localQueue.front();

		switch (ev.type)
		{
		case PacketType::Pong:
			if (OnPong) OnPong();
			break;

		case PacketType::RoomConfig:
			if (OnRoomConfig) OnRoomConfig( ParseRoomConfig( ev.payload ) );
			break;

		case PacketType::RoomState:
			if (OnRoomState) OnRoomState( ParseRoomState( ev.payload ) );
			break;

		case PacketType::GameState:
			if (OnGameState) OnGameState( ParseGameState( ev.payload ) );
			break;

		case PacketType::EnemyInit:
		{
			EnemyInitData data = ParseEnemyInit( ev.payload );
			if (OnEnemyInit) OnEnemyInit( std::move( data ) );
			else m_pendingEnemyInit = std::move( data );
			break;
		}
		case PacketType::Error:
		{
			// {"message":"..."} から message を取り出す。
			const std::string msg = ExtractString( ev.payload, "message" );
			if (OnError) OnError( msg );
			break;
		}
		default:
			break;
		}
		localQueue.pop();
	}
}

// 簡易JSONパーサー
RoomConfigData NetworkClient::ParseRoomConfig( const std::string& json ) const
{
	RoomConfigData data;
	data.chars = ExtractString( json, "chars" );
	data.length = ExtractInt( json, "length" );
	return data;
}

RoomStateData NetworkClient::ParseRoomState( const std::string& json ) const
{
	RoomStateData data;
	data.roomId = ExtractString( json, "roomId" );
	data.isGameStarted = ExtractBool( json, "isGameStarted" );
	data.playerNames = ExtractArray( json, "playerNames" );
	data.mapSeed = static_cast< uint32_t >( ExtractInt( json, "mapSeed" ) );
	data.myPlayerId = ExtractInt( json, "playerId" );
	return data;
}


GameStateData NetworkClient::ParseGameState( const std::string& json ) const
{
	GameStateData data;
	data.frame = static_cast< uint32_t >( ExtractInt( json, "frame" ) );

	for (const auto& obj : ExtractObjectArray( json, "players" ))
	{
		PlayerStateData p;
		p.playerId = ExtractInt( obj, "playerId" );
		p.playerName = ExtractString( obj, "playerName" );
		p.x = ExtractFloat( obj, "x" );
		p.y = ExtractFloat( obj, "y" );
		p.hp = ExtractInt( obj, "hp" );
		p.isFacingLeft = ExtractBool( obj, "isFacingLeft" );
		p.isGrounded = ExtractBool( obj, "isGrounded" );
		p.isGravityUp = ExtractBool( obj, "isGravityUp" );
		p.isBouncing = ExtractBool( obj, "isBouncing" );
		p.isMoving = ExtractBool( obj, "isMoving" );
		p.isGoalReached = ExtractBool( obj, "isGoalReached" );
		data.players.push_back( p );
	}

	for (const auto& obj : ExtractObjectArray( json, "enemies" ))
	{
		EnemyStateData e;
		e.enemyId = ExtractInt( obj, "enemyId" );
		e.x = ExtractFloat( obj, "x" );
		e.y = ExtractFloat( obj, "y" );
		e.hp = ExtractInt( obj, "hp" );
		e.isDead = ExtractBool( obj, "isDead" );
		e.isFacingLeft = ExtractBool( obj, "isFacingLeft" );
		e.isAlerting = ExtractBool( obj, "isAlerting" );
		data.enemies.push_back( e );
	}

	return data;
}

std::optional<EnemyInitData> NetworkClient::ConsumePendingEnemyInit()
{
	return std::exchange( m_pendingEnemyInit, std::nullopt );
}

std::string NetworkClient::ExtractString( const std::string& json, const std::string& key ) const
{
	const std::string searchKey = "\"" + key + "\":\"";
	const size_t keyPos = json.find( searchKey );
	if (keyPos == std::string::npos) return "";

	const size_t start = keyPos + searchKey.size();
	const size_t end = json.find( '"', start );
	if (end == std::string::npos) return "";

	return json.substr( start, end - start );
}

float NetworkClient::ExtractFloat( const std::string& json, const std::string& key ) const
{
	const std::string searchKey = "\"" + key + "\":";
	const size_t keyPos = json.find( searchKey );
	if (keyPos == std::string::npos) return 0.0f;

	const size_t start = keyPos + searchKey.size();
	try { return std::stof( json.substr( start ) ); }
	catch (...) { return 0.0f; }
}

int NetworkClient::ExtractInt( const std::string& json, const std::string& key ) const
{
	const std::string searchKey = "\"" + key + "\":";
	const size_t keyPos = json.find( searchKey );
	if (keyPos == std::string::npos) return 0;

	const size_t start = keyPos + searchKey.size();
	try { return std::stoi( json.substr( start ) ); }
	catch (...) { return 0; }
}

bool NetworkClient::ExtractBool( const std::string& json, const std::string& key ) const
{
	const std::string searchKey = "\"" + key + "\":";
	const size_t keyPos = json.find( searchKey );
	if (keyPos == std::string::npos) return false;

	const size_t start = keyPos + searchKey.size();
	return json.substr( start, 4 ) == "true";
}

std::vector<std::string> NetworkClient::ExtractArray( const std::string& json, const std::string& key ) const
{
	std::vector<std::string> result;
	const std::string searchKey = "\"" + key + "\":[";
	const size_t keyPos = json.find( searchKey );
	if (keyPos == std::string::npos) return result;

	const size_t start = keyPos + searchKey.size();
	const size_t end = json.find( ']', start );
	if (end == std::string::npos) return result;

	const std::string arrStr = json.substr( start, end - start );
	std::istringstream ss( arrStr );
	std::string token;
	while (std::getline( ss, token, ',' ))
	{
		// 前後のダブルクォートと空白を除去する。
		const size_t s = token.find( '"' );
		const size_t e = token.rfind( '"' );
		if (s != std::string::npos && e != s)
		{
			result.push_back( token.substr( s + 1, e - s - 1 ) );
		}
	}
	return result;
}

std::vector<std::string> NetworkClient::ExtractObjectArray( const std::string& json, const std::string& key ) const
{
	std::vector<std::string> result;
	const std::string searchKey = "\"" + key + "\":[";
	const size_t keyPos = json.find( searchKey );
	if (keyPos == std::string::npos) return result;

	size_t pos = keyPos + searchKey.size();

	// '{' と '}' の対応を数えて各オブジェクトを切り出す。
	while (pos < json.size())
	{
		const size_t objStart = json.find( '{', pos );
		if (objStart == std::string::npos) break;

		int depth = 0;
		size_t objEnd = objStart;
		for (size_t i = objStart; i < json.size(); ++i)
		{
			if (json[i] == '{') ++depth;
			if (json[i] == '}') --depth;
			if (depth == 0) { objEnd = i; break; }
		}

		result.push_back( json.substr( objStart, objEnd - objStart + 1 ) );
		pos = objEnd + 1;

		// ']' が来たら配列終端。
		const size_t nextBrace = json.find( '{', pos );
		const size_t arrayClose = json.find( ']', pos );
		if (arrayClose != std::string::npos &&
			( nextBrace == std::string::npos || arrayClose < nextBrace )) break;
	}
	return result;
}

void NetworkClient::SendEnemyInit( const std::vector<EnemyInitEntry>& enemies )
{
	std::string json = "{\"enemies\":[";
	for (size_t i = 0; i < enemies.size(); ++i)
	{
		const auto& e = enemies[i];
		json += "{\"enemyId\":" + std::to_string(e.enemyId)
			+ ",\"enemyType\":" + std::to_string(e.enemyType)
			+ ",\"x\":" + FloatToJsonString(e.x)
			+ ",\"y\":" + FloatToJsonString(e.y)
			+ ",\"hp\":" + std::to_string(e.hp) + "}";
		if (i + 1 < enemies.size()) json += ",";
	}
	json += "]}";
	Send( PacketType::EnemyInit, json );
}

void NetworkClient::SendEnemyPositions( const std::vector<EnemyPositionEntry>& enemies )
{
	auto boolStr = []( bool b ) { return b ? "true" : "false"; };

	std::string json = "{\"enemies\":[";
	for (size_t i = 0; i < enemies.size(); ++i)
	{
		const auto& e = enemies[i];
		json += "{\"enemyId\":" + std::to_string( e.enemyId )
			+ ",\"x\":" + std::to_string( e.x )
			+ ",\"y\":" + std::to_string( e.y )
			+ ",\"isFacingLeft\":" + boolStr( e.isFacingLeft )
			+",\"isAlerting\":" + boolStr( e.isAlerting ) + "}";
		if (i + 1 < enemies.size()) json += ",";
	}
	json += "]}";
	Send( PacketType::EnemyPositions, json );
}

EnemyInitData NetworkClient::ParseEnemyInit( const std::string& json ) const
{
	EnemyInitData data;
	for (const auto& obj : ExtractObjectArray( json, "enemies" ))
	{
		EnemyInitEntry e;
		e.enemyId = ExtractInt( obj, "enemyId" );
		e.enemyType = ExtractInt( obj, "enemyType" );
		e.x = ExtractFloat( obj, "x" );
		e.y = ExtractFloat( obj, "y" );
		e.hp = ExtractInt( obj, "hp" );
		data.enemies.push_back( e );
	}
	return data;
}

void NetworkClient::SendLeaveRoom()
{
	Send( PacketType::LeaveRoom, "" );
}
