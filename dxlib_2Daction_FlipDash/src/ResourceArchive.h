#pragma once

// 画像を、フォルダの代わりに鍵付きの DX アーカイブ（Image.dxa）から読めるようにする
// 配布版は画像を PNG のまま入れず、Image.dxa だけを入れるために使う
namespace ResourceArchive
{
	void Setup();	// DxLib_Init より前に呼ぶ
}
