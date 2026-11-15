# フリップダッシュの配布用 zip（dist\FlipDash.zip）を作る
# 画像は PNG のまま入れず、鍵付きの DX アーカイブ（Image.dxa）にまとめて入れる
#
# 使い方（リポジトリの一番上のフォルダで）
#   pwsh tools\MakeRelease.ps1
#   pwsh tools\MakeRelease.ps1 -IncludeServerConfig   # resource\server_config.json も入れる
param(
	[string]$DxaEncode = "",
	[switch]$IncludeServerConfig
)

$ErrorActionPreference = 'Stop'

$root        = Split-Path $PSScriptRoot -Parent
$project     = Join-Path $root 'dxlib_2Daction_FlipDash'
$resource    = Join-Path $project 'resource'
$keyHeader   = Join-Path $project 'src\DxArchiveKey.h'
$vcxproj     = Join-Path $project 'dxlib_2Daction_FlipDash.vcxproj'
$builtExe    = Join-Path $root 'x64\Release\フリップダッシュ.exe'
$distRoot    = Join-Path $root 'dist'
$outDir      = Join-Path $distRoot 'FlipDash'
$zipPath     = Join-Path $distRoot 'FlipDash.zip'
$playerReadMe = Join-Path $PSScriptRoot 'ReleaseReadMe.txt'
$keyLength   = 32	# DxaEncode の -K に渡せるのは半角 63 文字まで

if ($DxaEncode -eq '') {
	$DxaEncode = Join-Path $project 'DxLib_VC\Tool\DXArchive\DxaEncode.exe'
}
if (-not (Test-Path $DxaEncode)) {
	throw "DxaEncode.exe が見つかりません: $DxaEncode`nDX ライブラリの配布パッケージの DxLib_VC\Tool\DXArchive\DxaEncode.exe を、この場所に置いてください"
}

# 鍵のヘッダーが無ければ、ランダムな鍵で作る
if (-not (Test-Path $keyHeader)) {
	$chars = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789'
	$bytes = [byte[]]::new($keyLength)
	[System.Security.Cryptography.RandomNumberGenerator]::Fill($bytes)
	$newKey = -join ($bytes | ForEach-Object { $chars[$_ % $chars.Length] })
	$header = @(
		'#pragma once'
		'#include <tchar.h>'
		''
		'// Image.dxa の鍵。公開しないため git に入れない'
		'namespace DxArchiveKey'
		'{'
		"`tconstexpr const TCHAR* kKey = _T( `"$newKey`" );"
		'}'
		''
	) -join "`r`n"
	[System.IO.File]::WriteAllText($keyHeader, $header, [System.Text.UTF8Encoding]::new($true))
	Write-Host "鍵のヘッダーを作りました: $keyHeader"
}
$match = Select-String -Path $keyHeader -Pattern '_T\(\s*"([^"]+)"\s*\)'
if (-not $match) {
	throw "鍵を読み取れません: $keyHeader"
}
$key = $match.Matches[0].Groups[1].Value

# 鍵を埋め込んだ Release 版をビルドする
# C# のサーバーは配らないので、ゲーム本体のプロジェクトだけをビルドする
# 鍵のヘッダーを後から作っても差分ビルドでは拾われないため、毎回作り直す
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$msbuild = & $vswhere -latest -prerelease -requires Microsoft.Component.MSBuild -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
& $msbuild $vcxproj /t:Rebuild /p:Configuration=Release /p:Platform=x64 "/p:SolutionDir=$root\\" /m /v:minimal /nologo
if ($LASTEXITCODE -ne 0) {
	throw 'ビルドに失敗しました'
}

# 配布用のフォルダを作る
if (Test-Path $distRoot) {
	Remove-Item $distRoot -Recurse -Force
}
$outResource = Join-Path $outDir 'resource'
New-Item -ItemType Directory -Path $outResource -Force | Out-Null

Copy-Item $builtExe $outDir
Copy-Item (Join-Path $resource 'Sound') $outResource -Recurse
Copy-Item $playerReadMe (Join-Path $outDir 'ReadMe.txt')
if ($IncludeServerConfig) {
	Copy-Item (Join-Path $resource 'server_config.json') $outResource
}

& $DxaEncode "-K:$key" -NS (Join-Path $resource 'Image') (Join-Path $outResource 'Image.dxa')
if (-not (Test-Path (Join-Path $outResource 'Image.dxa'))) {
	throw 'Image.dxa を作れませんでした'
}

Compress-Archive -Path $outDir -DestinationPath $zipPath
Write-Host "できました: $zipPath"
