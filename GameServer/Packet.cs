using System.Text;
using System.Text.Json;

namespace GameServer;

// クライアント→サーバー、サーバー→クライアント間で送受信するパケットの種別。
public enum PacketType : byte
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
}

// ネットワーク上で送受信するパケットのヘッダー＋ペイロード構造体。
// 先頭1バイトがPacketType、残りがJSONペイロード。
public readonly struct Packet
{
	public PacketType Type { get; init; }
	public string Payload { get; init; }

	public Packet(PacketType type, string payload = "")
	{
		Type = type;
		Payload = payload;
	}

	// バイト列にシリアライズする。
	// フォーマット: [1byte: PacketType][残り: UTF-8 JSON文字列]
	public byte[] Serialize()
	{
		var payloadBytes = Encoding.UTF8.GetBytes(Payload);
		var buffer = new byte[1 + payloadBytes.Length];
		buffer[0] = (byte)Type;
		payloadBytes.CopyTo(buffer, 1);
		return buffer;
	}

	// バイト列からデシリアライズする。
	public static Packet Deserialize(byte[] data, int length)
	{
		if (length < 1) throw new ArgumentException("パケットが短すぎます。");
		var type = (PacketType)data[0];
		var payload = length > 1 ? Encoding.UTF8.GetString(data, 1, length - 1) : "";
		return new Packet(type, payload);
	}
}

// ペイロード用DTO

public record CreateRoomPayload(string PlayerName);

public record JoinRoomPayload(string RoomId, string PlayerName);

// サーバー→全員へ通知する部屋の現在状態。
public record RoomStatePayload(
	string RoomId,
	List<string> PlayerNames,
	bool IsGameStarted,
    uint MapSeed,
    int PlayerId
);

// クライアント→サーバーへ送る1フレーム分の入力。
public record PlayerInputPayload(
	int PlayerId,
	bool IsRightPressed,
	bool IsLeftPressed,
	bool IsJumpTriggered,
	bool IsGravityUpTriggered,
	bool IsGravityDownTriggered,
	float X,
	float Y,
	bool IsFacingLeft,
	bool IsGrounded,
	bool IsGravityUp,
	bool IsBouncing,
	bool IsMoving,
	bool IsGoalReached 
);

// サーバー→全員へブロードキャストするゲーム全体の状態。
public record GameStatePayload(
	uint Frame,
	List<PlayerStatePayload> Players,
	List<EnemyStatePayload> Enemies
);

public record PlayerStatePayload(
	int PlayerId,
	string PlayerName,
	float X,
	float Y,
	int Hp,
	bool IsFacingLeft,
	bool IsGrounded,
	bool IsGravityUp,
	bool IsBouncing,
	bool IsMoving,
	bool IsGoalReached
);

public record EnemyStatePayload(
	int EnemyId,
	float X,
	float Y,
	int Hp,
	bool IsDead,
	bool IsFacingLeft,
	bool IsAlerting
);

public record ErrorPayload(string Message);

// クライアント→サーバーへ送る敵へのダメージ通知。
public record EnemyDamagePayload(int EnemyId, int Damage);
// ペイロードをJSON文字列に変換するユーティリティ。
public static class PayloadSerializer
{
	private static readonly JsonSerializerOptions s_options = new()
	{
		PropertyNamingPolicy = JsonNamingPolicy.CamelCase
	};

	public static string Serialize<T>(T payload) =>
		JsonSerializer.Serialize(payload, s_options);

	public static T? Deserialize<T>(string json) =>
		JsonSerializer.Deserialize<T>(json, s_options);
}

public record RoomConfigPayload(string Chars, int Length);

public record EnemyInitPayload(List<EnemyInitEntry> Enemies);

// 敵1体の初期配置情報。種別・座標・HPをまとめる。
public record EnemyInitEntry(int EnemyId, int EnemyType, float X, float Y, int Hp);

// 毎フレームの敵座標一覧。ホストのみ送信する。
public record EnemyPositionsPayload(List<EnemyPositionEntry> Enemies);

public record EnemyPositionEntry(int EnemyId, float X, float Y, bool IsFacingLeft, bool IsAlerting);
