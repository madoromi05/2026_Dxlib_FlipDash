using System.Net;
using System.Net.Sockets;
using System.Text;
using System.Text.Json;

// ========================================================
// テストクライアント
// サーバーとの疎通・部屋作成・入室・入力送信を対話的に確認する。
// 使い方:
//   1. GameServer を先に起動する
//   2. このプログラムを起動し、メニューの指示に従う
//   接続先は引数（ホスト [ポート]）か、作業フォルダの server_config.json で決める
//   どちらも無ければ 127.0.0.1:11000 につなぐ
// ========================================================

var server = ServerAddress.Resolve(args);
var udpClient = new UdpClient();
udpClient.Connect(server.Host, server.Port);

var cts = new CancellationTokenSource();
string? roomId = null;
string? myName = null;
string? myId = null;

// 受信ループをバックグラウンドで動かす。
_ = Task.Run(() => ReceiveLoop(udpClient, cts.Token));

Console.WriteLine("=== テストクライアント ===");
Console.WriteLine($"接続先: {server.Host}:{server.Port}");
Console.WriteLine();

while (true)
{
	Console.WriteLine("--- メニュー ---");
	Console.WriteLine("1: Ping送信");
	Console.WriteLine("2: 部屋を作成する（ホスト）");
	Console.WriteLine("3: 部屋に参加する（ゲスト）");
	Console.WriteLine("4: ゲーム開始");
	Console.WriteLine("5: 入力を送信（右移動）");
	Console.WriteLine("6: 入力を送信（左移動）");
	Console.WriteLine("q: 終了");
	Console.Write("> ");

	var input = Console.ReadLine();
	switch (input)
	{
		case "1":
			Send(PacketType.Ping, "");
			Console.WriteLine("[Client] Ping を送信しました。");
			break;

		case "2":
			Console.Write("プレイヤー名: ");
			myName = Console.ReadLine() ?? "Player1";
			myId = Guid.NewGuid().ToString("N")[..8];
			Send(PacketType.CreateRoom, Serialize(new { playerName = myName }));
			Console.WriteLine("[Client] CreateRoom を送信しました。");
			break;

		case "3":
			Console.Write("部屋ID: ");
			roomId = Console.ReadLine() ?? "";
			Console.Write("プレイヤー名: ");
			myName = Console.ReadLine() ?? "Player2";
			myId = Guid.NewGuid().ToString("N")[..8];
			Send(PacketType.JoinRoom, Serialize(new { roomId, playerName = myName }));
			Console.WriteLine($"[Client] JoinRoom を送信しました。(部屋: {roomId})");
			break;

		case "4":
			if (roomId == null) { Console.WriteLine("[Client] 先に部屋を作成または参加してください。"); break; }
			Send(PacketType.StartGame, $"\"{roomId}\"");
			Console.WriteLine("[Client] StartGame を送信しました。");
			break;

		case "5":
			SendInput(myId ?? "", isRight: true);
			break;

		case "6":
			SendInput(myId ?? "", isLeft: true);
			break;

		case "q":
			cts.Cancel();
			return;

		default:
			Console.WriteLine("[Client] 不明なコマンドです。");
			break;
	}
	Console.WriteLine();
}

// --- 送信ユーティリティ ---

void Send(PacketType type, string payload)
{
	var payloadBytes = Encoding.UTF8.GetBytes(payload);
	var buffer = new byte[1 + payloadBytes.Length];
	buffer[0] = (byte)type;
	payloadBytes.CopyTo(buffer, 1);
	udpClient.Send(buffer, buffer.Length);
}

void SendInput(
	string id,
	bool isRight = false,
	bool isLeft = false,
	bool isJump = false)
{
	var payload = Serialize(new
	{
		playerId = id,
		isRightPressed = isRight,
		isLeftPressed = isLeft,
		isJumpTriggered = isJump,
		isGravityUpTriggered = false,
		isGravityDownTriggered = false
	});
	Send(PacketType.PlayerInput, payload);
	Console.WriteLine($"[Client] PlayerInput を送信しました。right={isRight} left={isLeft}");
}

string Serialize(object obj) =>
	JsonSerializer.Serialize(obj, new JsonSerializerOptions
	{
		PropertyNamingPolicy = JsonNamingPolicy.CamelCase
	});

// --- 受信ループ ---

void ReceiveLoop(UdpClient client, CancellationToken token)
{
	while (!token.IsCancellationRequested)
	{
		try
		{
			var remote = new IPEndPoint(IPAddress.Any, 0);
			var data = client.Receive(ref remote);
			if (data.Length < 1) continue;

			var type = (PacketType)data[0];
			var payload = data.Length > 1 ? Encoding.UTF8.GetString(data, 1, data.Length - 1) : "";

			switch (type)
			{
				case PacketType.Pong:
					Console.WriteLine("\n[Client] ← Pong 受信！疎通確認OK");
					break;

				case PacketType.RoomState:
					var roomState = JsonSerializer.Deserialize<RoomStateDto>(payload,
						new JsonSerializerOptions { PropertyNamingPolicy = JsonNamingPolicy.CamelCase });
					if (roomState != null)
					{
						roomId = roomState.RoomId;
						Console.WriteLine($"\n[Client] ← RoomState 受信");
						Console.WriteLine($"  部屋ID   : {roomState.RoomId}");
						Console.WriteLine($"  参加人数 : {roomState.PlayerNames.Count}/4");
						Console.WriteLine($"  メンバー : {string.Join(", ", roomState.PlayerNames)}");
						Console.WriteLine($"  開始済み : {roomState.IsGameStarted}");
					}
					break;

				case PacketType.GameState:
					var gameState = JsonSerializer.Deserialize<GameStateDto>(payload,
						new JsonSerializerOptions { PropertyNamingPolicy = JsonNamingPolicy.CamelCase });
					if (gameState != null)
					{
						Console.WriteLine($"\n[Client] ← GameState Frame={gameState.Frame} Players={gameState.Players.Count}");
						foreach (var p in gameState.Players)
						{
							Console.WriteLine($"  {p.PlayerName}: X={p.X:F1} Y={p.Y:F1} HP={p.Hp}");
						}
					}
					break;

				case PacketType.Error:
					var err = JsonSerializer.Deserialize<ErrorDto>(payload,
						new JsonSerializerOptions { PropertyNamingPolicy = JsonNamingPolicy.CamelCase });
					Console.WriteLine($"\n[Client] ← Error: {err?.Message}");
					break;

				default:
					Console.WriteLine($"\n[Client] ← 不明なパケット: {type}");
					break;
			}
			Console.Write("> ");
		}
		catch (SocketException) { break; }
		catch (Exception ex)
		{
			Console.WriteLine($"\n[Client] 受信エラー: {ex.Message}");
		}
	}
}

// --- 受信用DTO ---
record RoomStateDto(string RoomId, List<string> PlayerNames, bool IsGameStarted);
record GameStateDto(uint Frame, List<PlayerDto> Players, List<EnemyDto> Enemies);
record PlayerDto(string PlayerId, string PlayerName, float X, float Y, int Hp, bool IsFacingLeft, bool IsGrounded);
record EnemyDto(int EnemyId, float X, float Y, int Hp, bool IsDead);
record ErrorDto(string Message);

// PacketType の定義（サーバーと同じ値にすること）
enum PacketType : byte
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
}
