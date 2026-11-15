フリップダッシュ
================

重力を上下にひっくり返しながら進む、2D アクションゲームです。
天井と床を行き来して敵を踏みつけ、毎回形が変わるステージのゴールを目指します。

遊び方
------
「フリップダッシュ.exe」をダブルクリックすると始まります。
起動しないときは、Microsoft Visual C++ 再頒布可能パッケージ（x64）を入れてください。
https://learn.microsoft.com/ja-jp/cpp/windows/latest-supported-vc-redist

操作方法
--------
左右に移動        ← →
ジャンプ          Space
重力を上向きにする  ↑
重力を下向きに戻す  ↓

メニューでは ↑ ↓ かマウスで選び、Enter / Space / 左クリックで決定します。

マルチプレイ
------------
公開しているサーバーは無いため、このままではマルチプレイはできません。
「MULTI PLAY」を選んでも、サーバーにつながらず「接続エラー」と出ます。
1 人用の「SINGLE PLAY」で遊んでください。

自分でサーバーを動かせば、マルチプレイを試せます。
サーバーの動かし方は、GitHub のリポジトリの README を見てください。
別の PC のサーバーにつなぐときは、resource\server_config.json に接続先を書きます。

素材
----
効果音・BGM は、プログラムで生成した自作の音です。
画像には CraftPix.net の素材を使っています。
  Free Shinobi Sprites Pixel Art     https://craftpix.net/freebies/free-shinobi-sprites-pixel-art/
  Free Green Zone Tileset Pixel Art  https://craftpix.net/freebies/free-green-zone-tileset-pixel-art/
画像はライセンスに従い、ゲームの中でだけ使える形（resource\Image.dxa）で入れています。

ライセンス表記
--------------
このソフトウェアは DX ライブラリを使用しています。
DX Library Copyright (C) 2001-2025 Takumi Yamada.

libpng Copyright (C) 2004, 2006-2012 Glenn Randers-Pehrson.
zlib Copyright (C) 1995-2012 Jean-loup Gailly and Mark Adler.
