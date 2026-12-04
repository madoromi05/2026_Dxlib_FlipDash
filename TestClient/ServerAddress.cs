using System.Text.Json;

// テストクライアントがつなぐサーバーの場所と、それを決める手順を持つ
// 公開リポジトリに接続先を書かないため、起動するときの引数か server_config.json から読む
// どちらも無ければ、同じ PC で動かしたサーバーにつなぐ
record ServerAddress(string Host, int Port)
{
	const string kConfigFileName = "server_config.json";	// ゲームと同じ名前・同じ書き方（host・port）
	const string kDefaultHost = "127.0.0.1";
	const int kDefaultPort = 11000;								// GameServer が待ち受けるポート

	// 引数（ホスト [ポート]）を先に見て、無ければ作業フォルダの server_config.json を読む
	public static ServerAddress Resolve(string[] args)
	{
		if (args.Length >= 1)
		{
			int port = args.Length >= 2 ? int.Parse(args[1]) : kDefaultPort;
			return new ServerAddress(args[0], port);
		}

		if (File.Exists(kConfigFileName))
		{
			var config = JsonSerializer.Deserialize<ConfigFile>(File.ReadAllText(kConfigFileName),
				new JsonSerializerOptions { PropertyNameCaseInsensitive = true });
			return new ServerAddress(config?.Host ?? kDefaultHost, config?.Port ?? kDefaultPort);
		}

		return new ServerAddress(kDefaultHost, kDefaultPort);
	}

	record ConfigFile(string? Host, int? Port);
}
