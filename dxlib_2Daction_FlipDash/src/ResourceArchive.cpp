#include "ResourceArchive.h"
#include "DxLib.h"

// 鍵は公開リポジトリに載せないため、DxArchiveKey.h は git に入れない
// tools/MakeRelease.ps1 が初回に作る。無いときは鍵を設定せず、フォルダから読む
#if __has_include( "DxArchiveKey.h" )
#include "DxArchiveKey.h"
#define FLIPDASH_HAS_DX_ARCHIVE_KEY
#endif

void ResourceArchive::Setup()
{
	SetUseDXArchiveFlag( TRUE );	// Image.dxa があれば、Image フォルダより先にそちらから読む
#ifdef FLIPDASH_HAS_DX_ARCHIVE_KEY
	SetDXArchiveKeyString( DxArchiveKey::kKey );
#endif
}
