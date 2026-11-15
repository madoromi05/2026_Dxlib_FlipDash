using System.Text.Json;

namespace GameServer;

// room_id_config.json を読み込み、部屋IDの文字セットと長さを提供するクラス。
// C++クライアントと同じJSONを参照することで文字セットの一致を保証する。
public class RoomIdConfig
{
	private const string kDefaultChars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
	private const int kDefaultLength = 6;

	public string Chars { get; private set; } = kDefaultChars;
	public int Length { get; private set; } = kDefaultLength;

	public void LoadFromFile(string filePath)
	{
		Chars = kDefaultChars;
		Length = kDefaultLength;

#if DEBUG
		if (!File.Exists(filePath)) return;

		var json = File.ReadAllText(filePath);
		var options = new JsonSerializerOptions { PropertyNamingPolicy = JsonNamingPolicy.CamelCase };
		var data = JsonSerializer.Deserialize<RoomIdConfigData>(json, options);
		if (data == null) return;

		if (!string.IsNullOrEmpty(data.Chars))
			Chars = data.Chars;
		if (data.Length > 0)
			Length = data.Length;
#endif
	}
	private record RoomIdConfigData(string Chars, int Length);
}
