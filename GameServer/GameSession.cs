using System.Collections.Concurrent;
using System.Net;

namespace GameServer;

// 部屋に参加している1プレイヤーの接続情報と状態。
public class PlayerSession
{
	public int PlayerId { get; }
	public string PlayerName { get; }
	public IPEndPoint EndPoint { get; }

	// サーバーが権威的に管理するゲーム内状態。
	public float X { get; set; }
	public float Y { get; set; }
	public int Hp { get; set; } = 5;
	public bool IsFacingLeft { get; set; }
	public bool IsGrounded { get; set; }
	public bool IsGravityUp { get; set; }
	public bool IsBouncing { get; set; }
	public bool IsMoving { get; set; }
	public bool IsGoalReached { get; set; }
	public PlayerInputPayload? LatestInput { get; set; }

	public DateTime LastSeen { get; set; } = DateTime.UtcNow;

	public PlayerSession(int playerId, string playerName, IPEndPoint endPoint)
	{
		PlayerId = playerId;
		PlayerName = playerName;
		EndPoint = endPoint;
	}
}

// サーバーが管理する敵1体の状態。
public class EnemyState
{
	public int EnemyId { get; }
	public int EnemyType { get; set; }
	public float X { get; set; }
	public float Y { get; set; }
	public int Hp { get; set; } = 3;
	public bool IsDead => Hp <= 0;
	public bool IsFacingLeft { get; set; }
	public bool IsAlerting { get; set; }

	public EnemyState(int enemyId, int enemyType, float x, float y)
	{
		EnemyId = enemyId;
		EnemyType = enemyType;
		X = x;
		Y = y;
	}
}

// 1つのゲームセッション（部屋）を管理するクラス。
// プレイヤーの入退室・状態更新・ゲーム開始判定を担う。
public class GameSession
{
	public string RoomId { get; }
	public bool IsStarted { get; private set; }
	private uint m_frame;

	// スレッドセーフなプレイヤーリスト。
	private readonly ConcurrentDictionary<int, PlayerSession> m_players = new();
	private readonly List<EnemyState> m_enemies = new();
	private readonly object m_lock = new();

	// マップ生成に使うseed。全クライアントで同じマップを再現するために共有する。
	public uint MapSeed { get; }

	public GameSession(string roomId, uint mapSeed)
	{
		RoomId = roomId;
		MapSeed = mapSeed;
	}

	// プレイヤーを追加する。定員（4人）を超える場合は false を返す。
	public bool TryAddPlayer(PlayerSession player)
	{
		if (m_players.Count >= 4) return false;
		return m_players.TryAdd(player.PlayerId, player);
	}

	public bool RemovePlayer(int playerId) =>
		m_players.TryRemove(playerId, out _);


	public IEnumerable<PlayerSession> GetPlayers() =>
		m_players.Values;

	public int PlayerCount => m_players.Count;

	// ゲーム開始時に敵の初期状態を登録する。
	public void SetEnemies(IEnumerable<EnemyState> enemies)
	{
		lock (m_lock)
		{
			m_enemies.Clear();
			m_enemies.AddRange(enemies);
		}
	}
	// ホストから受け取った毎フレームの敵座標を反映する。
	public void ApplyEnemyPositions(EnemyPositionsPayload payload)
	{
		lock (m_lock)
		{
			foreach (var entry in payload.Enemies)
			{
				var enemy = m_enemies.FirstOrDefault(e => e.EnemyId == entry.EnemyId);
				if (enemy == null || enemy.IsDead) continue;
				enemy.X = entry.X;
				enemy.Y = entry.Y;
				enemy.IsFacingLeft = entry.IsFacingLeft;
				enemy.IsAlerting = entry.IsAlerting;
			}
		}
	}

	private const int kMaxEnemies = 500;

	// ホストから受け取った敵の初期配置を登録する。
	public void InitEnemies(EnemyInitPayload payload)
	{
		lock (m_lock)
		{
			m_enemies.Clear();
			foreach (var entry in payload.Enemies.Take(kMaxEnemies))
			{
				m_enemies.Add(new EnemyState(
					entry.EnemyId, entry.EnemyType, entry.X, entry.Y
				)
				{ Hp = entry.Hp });
			}
		}
	}

	// 敵の初期配置ペイロードを返す。ゲーム開始時に全員へ送信するために使う。
	public EnemyInitPayload GetEnemyInitPayload()
	{
		lock (m_lock)
		{
			var list = m_enemies.Select(e => new EnemyInitEntry(
				e.EnemyId, e.EnemyType, e.X, e.Y, e.Hp
			)).ToList();
			return new EnemyInitPayload(list);
		}
	}
	public void StartGame() => IsStarted = true;

	// 受信した入力を対応プレイヤーに反映する。
	public void ApplyInput(PlayerInputPayload input)
	{
		if (m_players.TryGetValue(input.PlayerId, out var player))
		{
			player.LatestInput = input;
		}
	}

	// 敵へのダメージを適用する。
	// 対象の敵が存在しない・既に死亡している場合は何もしない。
	public void ApplyEnemyDamage(int enemyId, int damage)
	{
		lock (m_lock)
		{
			var enemy = m_enemies.FirstOrDefault(e => e.EnemyId == enemyId);
			if (enemy == null || enemy.IsDead) return;
			enemy.Hp -= damage;
		}
	}

	// 1フレーム分のゲーム状態を更新する（簡易シミュレーション）。
	// 本格的な物理演算はC++側と同等のロジックが必要になるため、
	// ここでは入力に応じた座標移動のみを行う。
	public GameStatePayload Tick()
	{
		m_frame++;

		lock (m_lock)
		{
			foreach (var player in m_players.Values)
			{
				var input = player.LatestInput;
				if (input == null) continue;

				player.X = input.X;
				player.Y = input.Y;
				player.IsFacingLeft = input.IsFacingLeft;
				player.IsGrounded = input.IsGrounded;
				player.IsGravityUp = input.IsGravityUp;
				player.IsBouncing = input.IsBouncing;
				player.IsMoving = input.IsMoving;
				player.IsGoalReached = input.IsGoalReached;
			}
		}

		var playerStates = m_players.Values.Select(p => new PlayerStatePayload(
							p.PlayerId, p.PlayerName, p.X, p.Y, p.Hp,
							p.IsFacingLeft, p.IsGrounded, p.IsGravityUp, p.IsBouncing,p.IsMoving, p.IsGoalReached
							)).ToList();

		var enemyStates = m_enemies.Select(e => new EnemyStatePayload(
			e.EnemyId, e.X, e.Y, e.Hp, e.IsDead ,e.IsFacingLeft, e.IsAlerting
		)).ToList();

		return new GameStatePayload(m_frame, playerStates, enemyStates);
	}

	// 部屋状態のスナップショットを返す。入室待機中に全員へ通知するために使う。
	public RoomStatePayload GetRoomState(int playerId) => new(
		RoomId,
		m_players.Values.Select(p => p.PlayerName).ToList(),
		IsStarted,
		MapSeed,
		playerId
	);
}

// 全部屋を横断して管理するクラス。
// 部屋IDの発行・部屋の検索・削除を担う。
// 変更後
public class RoomManager
{
	private readonly ConcurrentDictionary<string, GameSession> m_rooms = new();
	private readonly Random m_random = new();
	private readonly RoomIdConfig m_roomIdConfig = new();

	private const string kRoomIdConfigPath = "roomIdConfig.json";

	public RoomManager()
	{
		m_roomIdConfig.LoadFromFile(kRoomIdConfigPath);
	}

	// UdpServer が SendRoomConfig で参照するために公開する。
	public RoomIdConfig GetRoomIdConfig() => m_roomIdConfig;

	private const int kMaxRooms = 100;

	public GameSession? CreateRoom()
	{
		if (m_rooms.Count >= kMaxRooms) return null;
		var roomId = GenerateRoomId();
		var mapSeed = (uint)m_random.Next();
		var session = new GameSession(roomId, mapSeed);
		m_rooms[roomId] = session;
		Console.WriteLine($"[RoomManager] 部屋を作成しました: {roomId}");
		return session;
	}

	public GameSession? FindRoom(string roomId) =>
		m_rooms.TryGetValue(roomId, out var session) ? session : null;

	public void RemoveRoom(string roomId)
	{
		m_rooms.TryRemove(roomId, out _);
		Console.WriteLine($"[RoomManager] 部屋を削除しました: {roomId}");
	}

	private string GenerateRoomId()
	{
		string id;
		do
		{
			id = new string(Enumerable.Range(0, m_roomIdConfig.Length)
				.Select(_ => m_roomIdConfig.Chars[m_random.Next(m_roomIdConfig.Chars.Length)])
				.ToArray());
		} while (m_rooms.ContainsKey(id));
		return id;
	}
}
