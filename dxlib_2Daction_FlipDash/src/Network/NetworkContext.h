#pragma once
#include "NetworkClient.h"
#include <memory>
#include <string>
#include <fstream>

// シーン間で共有するネットワーク接続情報をまとめた構造体。
// SceneChanger が保持し、各シーンに参照として渡す。
// シングルプレイ時は client が nullptr のまま使用する。
struct NetworkContext
{
	std::unique_ptr<NetworkClient> client;
	std::string                    roomId;
	int			                   playerId = -1;
	uint32_t                       mapSeed = 0;
	bool                           isHost = true;
	bool IsMultiplayer() const { return client != nullptr; }

	// サーバー情報をjsonからロード
	bool LoadServerConfig( const std::string& filePath )
	{
		serverHost = kDefaultHost;	// 設定ファイルが無いときは自分の PC のサーバーにつなぐ
		serverPort = kDefaultPort;

		std::ifstream file(filePath);
		if (file.is_open())
		{
			std::string line;
			while (std::getline(file, line))
			{
				auto Extract = [&](const std::string& key) -> std::string
					{
						const auto keyPos = line.find(key);
						if (keyPos == std::string::npos) return {};
						const auto colon = line.find(':', keyPos);
						if (colon == std::string::npos) return {};
						const auto start = line.find_first_not_of(" \t\"", colon + 1);
						if (start == std::string::npos) return {};
						const auto end = line.find_last_not_of(" \t\",\r\n");
						return line.substr(start, end - start + 1);
					};

				if (line.find("host") != std::string::npos)
					serverHost = Extract("host");
				if (line.find("port") != std::string::npos)
				{
					const std::string val = Extract("port");
					if (!val.empty()) serverPort = std::stoi(val);
				}
			}
		}

		return !serverHost.empty() && serverPort != 0;
	}

	std::string serverHost;
	int         serverPort = 0;

private:
	static constexpr const char* kDefaultHost = "127.0.0.1";
	static constexpr int         kDefaultPort = 11000;	// GameServer の待ち受けポートと同じ値
};
