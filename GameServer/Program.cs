using GameServer;

var cts = new CancellationTokenSource();

#if DEBUG
if (!File.Exists("roomIdConfig.json"))
	Console.WriteLine("[Server] 警告: roomIdConfig.json が見つかりません。ハードコード値を使用します。");
#endif

var server = new UdpServer();

Console.CancelKeyPress += (_, e) =>
{
	e.Cancel = true;
	Console.WriteLine("[Server] シャットダウン中...");
	cts.Cancel();
};

Console.WriteLine("[Server] Ctrl+C で停止します。");
await server.RunAsync(cts.Token);
