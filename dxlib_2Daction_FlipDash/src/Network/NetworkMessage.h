#pragma once
#include <string>
#include <vector>

// C#サーバーの PacketType と値を一致させること。
// サーバー側を変更した場合は必ずこちらも更新する。
enum class PacketType : uint8_t
{
	Ping = 0,
	Pong = 1,
	CreateRoom = 2,
	JoinRoom = 3,
	RoomState = 4,
	PlayerInput = 5,
	GameState = 6,
	Error = 7,
	StartGame = 8,
	RoomConfig = 9,
	EnemyDamage = 10,
	EnemyInit = 11,
	EnemyPositions = 12,
	LeaveRoom = 13,
};

// サーバーから受信した部屋ID生成の設定。
struct RoomConfigData
{
	std::string chars;		// 許可文字セット
	int         length = 0; // 部屋IDの文字数
};

// サーバーから受信した部屋状態。
struct RoomStateData
{
	std::string              roomId;
	std::vector<std::string> playerNames;
	bool                     isGameStarted = false;
	uint32_t                 mapSeed = 0;
	int				         myPlayerId = -1;
};

// サーバーから受信したプレイヤー状態。
struct PlayerStateData
{
	int playerId = -1;
	std::string playerName;
	float       x = 0.0f;
	float       y = 0.0f;
	int         hp = 0;
	bool        isFacingLeft = false;
	bool        isGrounded = false;
	bool        isGravityUp = false;
	bool        isBouncing = false;
	bool        isMoving = false;
	bool        isGoalReached = false;
};

// サーバーから受信した敵状態。
struct EnemyStateData
{
	int   enemyId	= 0;
	float x			= 0.0f;
	float y			= 0.0f;
	int   hp		= 0;
	bool  isDead	= false;
	bool  isFacingLeft = false;
	bool  isAlerting = false;
};

// 敵1体の初期配置情報。
struct EnemyInitEntry
{
	int   enemyId = 0;
	int   enemyType = 0; // 0=Slime, 1=Ghost
	float x = 0.0f;
	float y = 0.0f;
	int   hp = 0;
};

// サーバーから受信した敵の初期配置一覧。
struct EnemyInitData
{
	std::vector<EnemyInitEntry> enemies;
};

// 毎フレームの敵座標エントリ。ホストがサーバーへ送信する。
struct EnemyPositionEntry
{
	int   enemyId = 0;
	float x = 0.0f;
	float y = 0.0f;
	bool  isFacingLeft = false;
	bool  isAlerting = false;
};

// サーバーから受信したゲーム全体の状態。
struct GameStateData
{
	uint32_t                   frame = 0;
	std::vector<PlayerStateData> players;
	std::vector<EnemyStateData>  enemies;
};
