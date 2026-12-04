#pragma once
#include <filesystem>

// 画像・音・設定を読む resource フォルダを探す係
// main が DxLib_Init より前に呼び、見つかったフォルダを作業フォルダにする
// 中のファイルをどう読むか（DX アーカイブ）は ResourceArchive が持つ
namespace ResourceDirectory
{
	// exe の隣の resource を先に探し、無ければ作業フォルダの resource を探す
	// どちらにも無ければ空のパスを返す
	std::filesystem::path Find();
}
