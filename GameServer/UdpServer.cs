using System.Net;
using System.Net.Sockets;

namespace GameServer;

// UDPパケットの受信・送信とパケットディスパッチを担うサーバークラス。
// 受信ループは別スレッドで動作し、ゲームループは一定間隔でTickを呼ぶ。
public class UdpServer
{
	private readonly UdpClient m_udpClient;
	private readonly RoomManager m_roomManager = new();

	// EndPoint→PlayerSession の逆引きマップ。切断検知に使用する。
	private readonly Dictionary<string, (GameSession Session, PlayerSession Player)> m_endPointMap = new();
	private readonly object m_mapLock = new();

	private const int kTickRateMs = 16; // 20tick/秒
	private const int kServerPort = 11000;
	private int m_nextPlayerId = 0;

	private const int kMaxPacketBytes = 65536;
	private const int kMaxPacketsPerSecond = 100;
	private const int kPlayerTimeoutSeconds = 60;
	private const int kMaxPlayerNameLength = 20;

	private readonly Dictionary<string, (int Count, DateTime WindowStart)> m_rateLimiter = new();
	private readonly object m_rateLock = new();

	public UdpServer()
	{
		m_udpClient = new UdpClient(kServerPort);
		m_roomManager = new RoomManager();
		Console.WriteLine($"[Server] UDPサーバーを起動しました。ポート: {kServerPort}");
	}

	public async Task RunAsync(CancellationToken cancellationToken)
	{
		// 受信ループとゲームループを並行で動かす。
		var receiveTask = ReceiveLoopAsync(cancellationToken);
		var gameLoopTask = GameLoopAsync(cancellationToken);
		var cleanupTask = CleanupLoopAsync(cancellationToken);
		await Task.WhenAll(receiveTask, gameLoopTask, cleanupTask);
	}

	// --- 受信ループ ---

	private async Task ReceiveLoopAsync(CancellationToken cancellationToken)
	{
		while (!cancellationToken.IsCancellationRequested)
		{
			try
			{
				var result = await m_udpClient.ReceiveAsync(cancellationToken);
				HandlePacket(result.Buffer, result.Buffer.Length, result.RemoteEndPoint);
			}
			catch (OperationCanceledException)
			{
				break;
			}
			catch (Exception ex)
			{
				Console.WriteLine($"[Server] 受信エラー: {ex.Message}");
			}
		}
	}

	private void HandlePacket(byte[] data, int length, IPEndPoint sender)
	{
		if (length > kMaxPacketBytes)
		{
			Console.WriteLine($"[Server] パケットサイズ超過: {length} bytes ({sender})");
			return;
		}
		if (IsRateLimited(sender))
		{
			Console.WriteLine($"[Server] レートリミット超過: {sender}");
			return;
		}
		UpdateLastSeen(sender);
		try
		{
			var packet = Packet.Deserialize(data, length);
			switch (packet.Type)
			{
				case PacketType.Ping: OnPing(sender); break;
				case PacketType.CreateRoom: OnCreateRoom(packet.Payload, sender); break;
				case PacketType.JoinRoom: OnJoinRoom(packet.Payload, sender); break;
				case PacketType.PlayerInput: OnPlayerInput(packet.Payload); break;
				case PacketType.StartGame: OnStartGame(packet.Payload, sender); break;
				case PacketType.EnemyDamage:OnEnemyDamage(packet.Payload, sender);break;
				case PacketType.EnemyInit: OnEnemyInit(packet.Payload, sender); break;
				case PacketType.EnemyPositions: OnEnemyPositions(packet.Payload, sender); break;
				case PacketType.LeaveRoom: OnLeaveRoom(sender); break;
				default:
					Console.WriteLine($"[Server] 未知のパケット種別: {packet.Type}");
					break;
			}
		}
		catch (Exception ex)
		{
			Console.WriteLine($"[Server] パケット処理エラー: {ex.Message}");
			SendError(sender, "パケット処理中にエラーが発生しました。");
		}
	}

	// --- パケットハンドラ ---

	private void OnPing(IPEndPoint sender)
	{
		Send(new Packet(PacketType.Pong), sender);
		SendRoomConfig(sender);
	}

	private void OnCreateRoom(string payload, IPEndPoint sender)
	{
		var dto = PayloadSerializer.Deserialize<CreateRoomPayload>(payload);
		if (dto == null) return;
		if (!ValidatePlayerName(dto.PlayerName))
		{
			SendError(sender, "プレイヤー名が無効です（1〜20文字）。");
			return;
		}

		var session = m_roomManager.CreateRoom();
		if (session == null)
		{
			SendError(sender, "サーバーが満室です。しばらくしてから再試行してください。");
			return;
		}
		var playerId = m_nextPlayerId++;
		var player = new PlayerSession(playerId, dto.PlayerName, sender);

		session.TryAddPlayer(player);
		RegisterEndPoint(sender, session, player);

		Console.WriteLine($"[Server] 部屋作成: {session.RoomId} / プレイヤー: {dto.PlayerName}");

		// 接続直後にクライアントへ文字セット情報を送る。
		SendRoomConfig(sender);
		BroadcastRoomState(session);
	}

	private void OnJoinRoom(string payload, IPEndPoint sender)
	{
		var dto = PayloadSerializer.Deserialize<JoinRoomPayload>(payload);
		if (dto == null) return;
		if (!ValidatePlayerName(dto.PlayerName))
		{
			SendError(sender, "プレイヤー名が無効です（1〜20文字）。");
			return;
		}

		var session = m_roomManager.FindRoom(dto.RoomId);
		if (session == null)
		{
			SendError(sender, $"部屋が見つかりません: {dto.RoomId}");
			return;
		}
		if (session.IsStarted)
		{
			SendError(sender, "既にゲームが開始されています。");
			return;
		}

		var playerId = m_nextPlayerId++;
		var player = new PlayerSession(playerId, dto.PlayerName, sender);

		if (!session.TryAddPlayer(player))
		{
			SendError(sender, "部屋が満員です（最大4人）。");
			return;
		}

		RegisterEndPoint(sender, session, player);
		Console.WriteLine($"[Server] 入室: {dto.PlayerName} → 部屋 {dto.RoomId} ({session.PlayerCount}/4)");

		SendRoomConfig(sender);
		BroadcastRoomState(session);
	}

	private void OnPlayerInput(string payload)
	{
		var input = PayloadSerializer.Deserialize<PlayerInputPayload>(payload);
		if (input == null) return;

		// どの部屋のプレイヤーか特定してから入力を適用する。
		lock (m_mapLock)
		{
			foreach (var (session, _) in m_endPointMap.Values)
			{
				session.ApplyInput(input);
			}
		}
	}

	private void OnStartGame(string payload, IPEndPoint sender)
	{
		var roomId = payload.Trim('"');
		var session = m_roomManager.FindRoom(roomId);
		if (session == null) return;

		session.StartGame();
		Console.WriteLine($"[Server] ゲーム開始: 部屋 {roomId}");
		BroadcastRoomState(session);
	}

	private void OnEnemyInit(string payload, IPEndPoint sender)
	{
		var dto = PayloadSerializer.Deserialize<EnemyInitPayload>(payload);
		if (dto == null) return;

		lock (m_mapLock)
		{
			var key = EndPointKey(sender);
			if (!m_endPointMap.TryGetValue(key, out var entry)) return;

			entry.Session.InitEnemies(dto);
			Console.WriteLine($"[Server.Log] 敵の初期配置を登録しました: {dto.Enemies.Count}体");

			// 受け取った内容をそのまま全員へ転送する。
			var packet = new Packet(PacketType.EnemyInit, payload);
			BroadcastToSession(entry.Session, packet);
		}
	}

	private void OnEnemyPositions(string payload, IPEndPoint sender)
	{
		var dto = PayloadSerializer.Deserialize<EnemyPositionsPayload>(payload);
		if (dto == null) return;

		lock (m_mapLock)
		{
			var key = EndPointKey(sender);
			if (!m_endPointMap.TryGetValue(key, out var entry)) return;
			entry.Session.ApplyEnemyPositions(dto);
		}
	}

	private void OnEnemyDamage(string payload, IPEndPoint sender)
	{
		var dto = PayloadSerializer.Deserialize<EnemyDamagePayload>(payload);
		if (dto == null) return;

		if (dto.Damage <= 0 || dto.Damage > 100) return;
		// 送信元のセッションを特定してダメージを適用する。
		lock (m_mapLock)
		{
			var key = EndPointKey(sender);
			if (!m_endPointMap.TryGetValue(key, out var entry)) return;
			entry.Session.ApplyEnemyDamage(dto.EnemyId, dto.Damage);
		}
	}

	private void OnLeaveRoom(IPEndPoint sender)
	{
		lock (m_mapLock)
		{
			var key = EndPointKey(sender);
			if (m_endPointMap.TryGetValue(key, out var entry))
			{
				entry.Session.RemovePlayer(entry.Player.PlayerId);
				m_endPointMap.Remove(key);
				Console.WriteLine($"[Server] プレイヤー離脱: {entry.Player.PlayerName}");
			}
		}
	}

	private async Task GameLoopAsync(CancellationToken cancellationToken)
	{
		while (!cancellationToken.IsCancellationRequested)
		{
			await Task.Delay(kTickRateMs, cancellationToken);
			TickAllSessions();
		}
	}

	private void TickAllSessions()
	{
		// 現在アクティブなセッションをすべてTickし、状態をブロードキャストする。
		HashSet<GameSession> activeSessions;
		lock (m_mapLock)
		{
			activeSessions = m_endPointMap.Values
				.Select(v => v.Session)
				.Where(s => s.IsStarted)
				.ToHashSet();
		}

		foreach (var session in activeSessions)
		{
			var state = session.Tick();
			var payload = PayloadSerializer.Serialize(state);
			var packet = new Packet(PacketType.GameState, payload);
			BroadcastToSession(session, packet);
		}
	}

	// --- ユーティリティ ---

	private void RegisterEndPoint(IPEndPoint ep, GameSession session, PlayerSession player)
	{
		lock (m_mapLock)
		{
			m_endPointMap[EndPointKey(ep)] = (session, player);
		}
	}

	private static string EndPointKey(IPEndPoint ep) => ep.ToString();

	private void SendRoomConfig(IPEndPoint target)
	{
		var config = m_roomManager.GetRoomIdConfig();
		var payload = PayloadSerializer.Serialize(new RoomConfigPayload(config.Chars, config.Length));
		Send(new Packet(PacketType.RoomConfig, payload), target);
	}

	private void BroadcastRoomState(GameSession session)
	{
		foreach (var player in session.GetPlayers())
		{
			var state = session.GetRoomState(player.PlayerId);
			var payload = PayloadSerializer.Serialize(state);
			var packet = new Packet(PacketType.RoomState, payload);
			SendRaw(packet.Serialize(), player.EndPoint);
		}
	}

	private void BroadcastToSession(GameSession session, Packet packet)
	{
		var data = packet.Serialize();
		foreach (var player in session.GetPlayers())
		{
			SendRaw(data, player.EndPoint);
		}
	}

	private void Send(Packet packet, IPEndPoint target)
	{
		SendRaw(packet.Serialize(), target);
	}

	private void SendRaw(byte[] data, IPEndPoint target)
	{
		try
		{
			m_udpClient.Send(data, data.Length, target);
		}
		catch (Exception ex)
		{
			Console.WriteLine($"[Server] 送信エラー → {target}: {ex.Message}");
		}
	}

	private void SendError(IPEndPoint target, string message)
	{
		var payload = PayloadSerializer.Serialize(new ErrorPayload(message));
		Send(new Packet(PacketType.Error, payload), target);
	}

	private bool IsRateLimited(IPEndPoint sender)
	{
		var key = sender.Address.ToString();
		var now = DateTime.UtcNow;
		lock (m_rateLock)
		{
			if (m_rateLimiter.TryGetValue(key, out var entry))
			{
				if ((now - entry.WindowStart).TotalSeconds >= 1.0)
				{
					m_rateLimiter[key] = (1, now);
					return false;
				}
				if (entry.Count >= kMaxPacketsPerSecond)
					return true;
				m_rateLimiter[key] = (entry.Count + 1, entry.WindowStart);
				return false;
			}
			m_rateLimiter[key] = (1, now);
			return false;
		}
	}

	private void UpdateLastSeen(IPEndPoint sender)
	{
		lock (m_mapLock)
		{
			var key = EndPointKey(sender);
			if (m_endPointMap.TryGetValue(key, out var entry))
				entry.Player.LastSeen = DateTime.UtcNow;
		}
	}

	private async Task CleanupLoopAsync(CancellationToken cancellationToken)
	{
		while (!cancellationToken.IsCancellationRequested)
		{
			try
			{
				await Task.Delay(TimeSpan.FromSeconds(30), cancellationToken);
				CleanupInactivePlayers();
				CleanupRateLimiter();
			}
			catch (OperationCanceledException)
			{
				break;
			}
		}
	}

	private void CleanupInactivePlayers()
	{
		var timeout = TimeSpan.FromSeconds(kPlayerTimeoutSeconds);
		var now = DateTime.UtcNow;
		var toRemove = new List<(string Key, GameSession Session, PlayerSession Player)>();

		lock (m_mapLock)
		{
			foreach (var (key, (session, player)) in m_endPointMap)
			{
				if (now - player.LastSeen > timeout)
					toRemove.Add((key, session, player));
			}
			foreach (var (key, session, player) in toRemove)
			{
				m_endPointMap.Remove(key);
				session.RemovePlayer(player.PlayerId);
				Console.WriteLine($"[Server] タイムアウト: {player.PlayerName} を切断しました。");
				if (session.PlayerCount == 0)
					m_roomManager.RemoveRoom(session.RoomId);
			}
		}
	}

	private void CleanupRateLimiter()
	{
		var cutoff = DateTime.UtcNow.AddMinutes(-1);
		lock (m_rateLock)
		{
			var stale = m_rateLimiter
				.Where(kv => kv.Value.WindowStart < cutoff)
				.Select(kv => kv.Key)
				.ToList();
			foreach (var key in stale)
				m_rateLimiter.Remove(key);
		}
	}

	private static bool ValidatePlayerName(string? name) =>
		!string.IsNullOrWhiteSpace(name) && name.Length <= kMaxPlayerNameLength;
}
