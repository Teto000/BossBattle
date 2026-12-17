# ファイル索引(どこに何があるか)

各行は `.h` / `.cpp` の組。include は `"hp.h"` のようにファイル名だけで書く(`src/` 直下の各フォルダが include パスに入っている)。
`dx9_compat/` と `third_party/` は `"dx9_compat/d3d9.h"` のようにリポジトリ直下からのパスで書く。

## ルート

| パス | 役割 |
|---|---|
| `src/` | ゲーム本体とプラットフォーム層(下表) |
| `dx9_compat/` | DirectX 9・DirectInput・XAudio2・XInput・Win32 の互換ヘッダー |
| `third_party/` | 外部ライブラリ(`stb_image.h`) |
| `docs/renewal-plan.md` | リニューアルの前提・順番・方式 |
| `docs/build.md` | ビルドと起動の手順・起動オプション・キー操作 |
| `docs/design/` | モデルの設定画(プレイヤー・敵・闘技場。Muse で生成) |
| `tools/gen_models.py` | `data/MODEL/` の `.x` を生成して寸法を検査する。モデルを直すときはここを編集して実行する |
| `data/` | モデル・モーション・テクスチャ・音源・ランキング(実行時にリポジトリ直下から相対で読む) |
| `web/shell.html` | Web 版のページ(進捗表示・開始ボタン) |
| `CMakeLists.txt` | mac / Web のビルド定義(`src/` を再帰で収集) |
| `Makefile` | Web 版のビルド・配信の短縮コマンド(`make web` / `make serve` / `make run`) |
| `BossBattle.sln` / `.vcxproj` / `.filters` | Windows(Visual Studio)用。ファイルを足したら `.vcxproj` と `.filters` にも書く |

## src/core — 起動・基盤

| ファイル | 役割 |
|---|---|
| `main` | Windows のエントリーポイント(WinMain)・メインループ |
| `application` | アプリ全体の初期化・更新・描画・終了 |
| `renderer` | 描画デバイスの管理 |
| `texture` | テクスチャの読み込みと管理 |
| `sound` | BGM・SE の再生 |
| `light` | ライト |
| `debug_proc` | デバッグ文字の表示 |
| `utility` | 便利関数(汎用処理) |

## src/input — 入力

| ファイル | 役割 |
|---|---|
| `input` | 入力デバイスの基底 |
| `input_keyboard` | キーボード |
| `input_joypad` | ジョイパッド |

## src/scene — 画面(モード)

| ファイル | 役割 |
|---|---|
| `mode` | 画面遷移の管理 |
| `title` | タイトル画面 |
| `tutorial`(`tutoral.cpp`) | チュートリアル画面。`.cpp` のファイル名だけ綴りが違う |
| `game` | ゲーム画面 |
| `result` | リザルト画面 |
| `ranking` | ランキング |
| `fade` | 画面のフェード |

## src/camera — カメラ

| ファイル | 役割 |
|---|---|
| `camera` | ゲーム中のカメラ |
| `title_camera` | タイトル画面のカメラ |

## src/object — 描画オブジェクトの基底・部品

| ファイル | 役割 |
|---|---|
| `object` | 全オブジェクトの基底(更新・描画の一括管理) |
| `object2D` / `polygon` | 2D オブジェクト・2D ポリゴン |
| `object3d` / `line` | 3D オブジェクト・ライン |
| `objectX` / `model` / `motion` | X ファイルのモデル・階層モデル・モーション |
| `sky` / `orbit` | 空・攻撃の軌跡 |
| `billboard` | ビルボード |

## src/game — ゲームの登場物

| ファイル | 役割 |
|---|---|
| `player` | プレイヤー |
| `enemy` | ボス(敵) |
| `bullet` | 弾 |
| `item` | アイテム |
| `stage` | ステージ |
| `bg` | 背景 |

## src/ui — 画面表示の部品

| ファイル | 役割 |
|---|---|
| `hp` / `gauge` / `fream` | HP 表示・ゲージ・ゲージの枠 |
| `number` / `num_board` | 数値表示(2D・ビルボード) |
| `combo` / `damage` | コンボ表示・ダメージ表示 |
| `message` | メッセージ |
| `timer` | タイマー(クラス名は `CTime`) |

## src/platform — mac・Web 用の実装(`.cpp` のみ)

| ファイル | 役割 |
|---|---|
| `platform_main` | 起動処理・ウィンドウ・入力・音声・Web 用ループ |
| `platform_gl` | OpenGL(Web では WebGL2)による描画 |
| `platform_image` | 画像の読み込み(stb_image) |
