#include "ResourceDirectory.h"
#include <Windows.h>
#include <string>

namespace
{
	constexpr const wchar_t* kFolderName = L"resource";
	constexpr DWORD kMaxPathLength = 32767;	// Windows の長いパスの上限の文字数。MAX_PATH だと深いフォルダに置いたときに切れる

	std::filesystem::path GetExeDirectory()	// 取れなければ空のパスを返す
	{
		std::wstring exePath( kMaxPathLength, L'\0' );
		const DWORD length = GetModuleFileNameW( nullptr, exePath.data(), kMaxPathLength );
		if (length == 0 || length >= kMaxPathLength) { return {}; }
		exePath.resize( length );
		return std::filesystem::path( exePath ).parent_path();
	}
}

std::filesystem::path ResourceDirectory::Find()
{
	std::error_code error;	// 見つからないのは失敗ではないので、例外を投げさせない
	const std::filesystem::path exeDirectory = GetExeDirectory();
	const std::filesystem::path workingDirectory = std::filesystem::current_path( error );
	const std::filesystem::path candidates[] = {
		exeDirectory / kFolderName,		// 配布した zip を展開した形。どこから起動しても exe の隣を読む
		workingDirectory / kFolderName,	// Visual Studio から起動したとき。作業フォルダがプロジェクトのフォルダになる
	};
	for (const std::filesystem::path& candidate : candidates)
	{
		if (std::filesystem::is_directory( candidate, error )) { return candidate; }
	}
	return {};
}
