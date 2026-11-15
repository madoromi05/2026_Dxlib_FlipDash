# フリップダッシュ

## ゲーム概要

重力を上下にひっくり返しながら進む、2D アクションゲームです。
床と天井を行き来して敵を踏みつけ、遊ぶたびに形が変わるステージのゴールを目指します。

- **重力反転**：空中でも重力の向きを切り替えられ、天井に向かって「落ちる」ことができます。
- **踏みつけ**：落ちながら敵に触れると踏みつけて倒せます。着地せずに続けて踏むほど、与えるダメージが上がります。
- **体力**：ハート 5 つ分。0 になると、体力が全回復してスタート地点に戻ります。

| 項目 | 内容 |
|---|---|
| 言語・ライブラリ | C++20 / DX ライブラリ（ゲーム本体）、C# / .NET 9（マルチプレイ用サーバー） |
| 形態 | 個人制作 |
| 動く環境 | Windows 10 / 11（64 ビット） |

## 操作説明

| 操作 | キー |
|---|---|
| 左右に移動 | ← → |
| ジャンプ | Space |
| 重力を上向きにする | ↑ |
| 重力を下向きに戻す | ↓ |
| メニューの選択・決定 | ↑ ↓ / マウス ・ Enter / Space / 左クリック |

## ゲームの始め方

1. このリポジトリの **Releases** から `FlipDash.zip` をダウンロードします。
2. zip を右クリックし、「すべて展開」で展開します。
3. 展開した `FlipDash` フォルダの `フリップダッシュ.exe` をダブルクリックします。
4. タイトルで「SINGLE PLAY」を選ぶと始まります。終わるときは「EXIT」を選ぶか、ウィンドウを閉じます。

- 「Windows によって PC が保護されました」と出たときは、「詳細情報」→「実行」で起動できます。
- 起動しないときは、[Microsoft Visual C++ 再頒布可能パッケージ（x64）](https://learn.microsoft.com/ja-jp/cpp/windows/latest-supported-vc-redist)を入れてください。

## マルチプレイについて

**配布している zip では、マルチプレイはできません。**「MULTI PLAY」から部屋を作ろうとすると、「接続エラー」と出ます。

最大 4 人で遊べるマルチプレイと、そのためのサーバー（`GameServer`）は自作していますが、サーバーは公開していません。
誰でもつなげる形でサーバーを公開するには、届いたデータの送り主を確かめるなどの対策が必要です。
その対策がまだ十分ではなく、悪用される恐れがあるため、公開を見送っています。

## ライセンス表記

このソフトウェアは DX ライブラリを使用しています。

DX Library Copyright (C) 2001-2025 Takumi Yamada.

DX ライブラリの PNG 読み込み機能を使用しているため、以下を表記します。

libpng Copyright (C) 2004, 2006-2012 Glenn Randers-Pehrson.
zlib Copyright (C) 1995-2012 Jean-loup Gailly and Mark Adler.

### 素材
- 効果音・BGM：プログラムで生成した自作の音です。
- プレイヤーの画像：[Free Shinobi Sprites Pixel Art](https://craftpix.net/freebies/free-shinobi-sprites-pixel-art/)（CraftPix.net）
- タイル・背景の画像：[Free Green Zone Tileset Pixel Art](https://craftpix.net/freebies/free-green-zone-tileset-pixel-art/)（CraftPix.net）

CraftPix.net の素材は、[ライセンス](https://craftpix.net/file-licenses/)に従って使用しています。
このライセンスは、画像ファイルをそのまま配ることを禁止しているため、画像はこのリポジトリに含めていません。
配布している zip では、画像を鍵付きのアーカイブにまとめ、ゲームの中でだけ使える形で入れています。
