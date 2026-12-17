# BossBattle

DirectX 9 で作られた 3D ボスバトルゲームです。DirectX SDK なしで mac(ネイティブ)と Web(ブラウザ)でも動かせるよう、互換ヘッダーと SDL2 + OpenGL のフックを追加しています。

```
ゲームコード(*.cpp)
      ▼  #include
dx9_compat/(DirectX・Win32 の互換ヘッダー。フックの呼び出し口だけを持つ)
      ▼  フック
platform_*.cpp(SDL2 + OpenGL でフックを実装)
      ▼
mac: OpenGL 3.3 core / Web: WebGL2(OpenGL ES 3.0)
```

## 担当範囲

学生時代に作ったゲームを、Claude Code を使って改修しています。

### 学生時代に作った部分

- ゲーム本体(プレイヤー・敵・攻撃・当たり判定・UI・画面遷移・カメラなど)

- テクスチャ読み込み(`texture`)とパッド入力(`input_joypad`)は、友人が作ったコードをベースにしています

### AI(Claude Code)で改修した部分

| 内容 | 主な場所 |
|---|---|
| DirectX SDK なしでビルドするための互換ヘッダー | `dx9_compat/` |
| mac / Web 対応(SDL2 + OpenGL / WebGL2) | `src/platform/`、`web/`、`CMakeLists.txt`、`Makefile` |
| 不具合の修正(空の球、境界外書き込み、初期化漏れ) | `sky`、`object` |
| プレイヤーの攻撃モーションの改良 | `data/MOTION/player.txt`、`player` |
| 攻撃の踏み込みと走りの勢い、回避での打ち切り、命中時のヒットストップと画面揺れ | `player`、`game`、`enemy`、`orbit`、`camera` |
| プレイヤー・敵・ステージのモデルの作り直し(Muse の設定画をもとに生成) | `tools/gen_models.py`、`data/MODEL/` |
| 目とコアの発光、ステージの影と地面メッシュの削除 | `model`、`objectX`、`game`、`title` |
| 整理(ディレクトリ構成、未使用コードの削除、UTF-8 化) | 全体 |

### 自分が判断したこと

- DirectX の不足は、ゲームコードを直さず互換ヘッダー側に足す

- Web 固有の処理は `#ifdef __EMSCRIPTEN__` と `web/shell.html` にまとめる

- 整理の作業では、ゲームの動作を変えない

ソース先頭の `Author` は作成者、`Modified` は処理を変更した人です。include パス・改名・コメントなどの機械的な変更は記載していません。経緯は `docs/logs/` にあります。

## mac ネイティブ

前提: CMake 3.16 以上、SDL2(CMake から `find_package(SDL2 CONFIG)` で見つかること)。

```sh
cmake -S . -B build && cmake --build build
./build/BossBattle      # リポジトリ直下から実行する(data/ を相対パスで読むため)
```

### 起動オプション(確認用)

| オプション | 内容 |
|---|---|
| `--frames N` | N フレーム描画して終了する(窓は隠れる) |
| `--dump-frame <path>` | 最終フレームを PPM で書き出す(窓は隠れる) |
| `--dump-audio <path>` | 毎フレーム分のミックス結果を WAV に書き出す(`--frames` が必要。音声デバイスは開かない) |
| `--press-key <KEY>@<開始>[-<終了>]` | 指定フレームでキーを押す(例: `--press-key RETURN@10`)。使えるキーは W A S D Q E Y B U I O P SPACE RETURN LSHIFT 1 2 3 F4 |
| `--start-mode game` | 60 フレーム後にゲーム画面へ強制遷移する |
| `--hidden` | 窓を隠す |

例: `./build/BossBattle --frames 300 --start-mode game --dump-frame out.ppm`

Web 版では、これらのオプションは使えません。

### キー操作

| キー | 動作 |
|---|---|
| RETURN | タイトルからチュートリアルへ / ゲーム終了後にリザルトへ |
| 任意のキー | チュートリアルのページ送り / リザルトからタイトルへ |
| W / A / S / D | 移動(カメラの向き基準) |
| U | 通常攻撃 |
| I | 回転攻撃 |
| O | 弾の発射 |
| P | 回避(攻撃の後半は、攻撃を打ち切って回避できる) |
| LSHIFT | 攻撃の強化(コンボ数が必要) |
| SPACE | ロックオンの切替 |
| Q / E | カメラの左・右回転 |
| Y / B | カメラの上・下回転 |
| ESC | 終了(mac のみ) |

## Web(Emscripten)

前提: [emsdk](https://github.com/emscripten-core/emsdk)。emsdk の動作に Python 3.10 以上が必要です。古い Python が既定の環境では `EMSDK_PYTHON` で指定します。

```sh
git clone https://github.com/emscripten-core/emsdk.git ~/emsdk
cd ~/emsdk && ./emsdk install latest && ./emsdk activate latest

# 以降は、ビルドするシェルごとに実行する
export EMSDK_PYTHON=/opt/homebrew/bin/python3.12   # Python 3.10 以上のパス(環境に合わせる)
source ~/emsdk/emsdk_env.sh

cd <このリポジトリ>
emcmake cmake -S . -B build/web -DCMAKE_BUILD_TYPE=Release
cmake --build build/web
```

初回は SDL2 の Emscripten port(`--use-port=sdl2`)を取得するため、ネットワークが必要です。

ローカルで確認する場合:

```sh
cd build/web && python3 -m http.server 8080
# ブラウザで http://localhost:8080/BossBattle.html を開く
```

生成物(`build/web/`、Release、動作確認時点の実測):

| ファイル | サイズ(バイト) | 内容 |
|---|---|---|
| BossBattle.html | 2,170 | ページ(`web/shell.html` から生成) |
| BossBattle.js | 176,190 | ローダー |
| BossBattle.wasm | 657,119 | 本体 |
| BossBattle.data | 60,711,008 | `data/` の 46 ファイル(`.DS_Store`・`data/README.md`・`data/MODEL/` の `backup_*` と `*texture_test` は除く) |

- 初回のダウンロードは約 61MB です(うち BGM が約 52MB)。サウンドは起動時にすべて読み込むため、起動前に全データが必要です。
- 読み込み後に表示される「クリックして開始」を押すとゲームが始まります。ブラウザはユーザー操作の前に音を鳴らせない(自動再生制限)ため、クリックの中でゲームを起動しています。
- `?autostart` を URL に付けるとボタンなしで開始します(自動確認用)。
- 操作は mac 版と同じです。ESC では終了しません。
- ビルド出力が `build/` 配下なのは、`.gitignore` の `[Bb]uild/` に合わせるためです。

## Windows(Visual Studio)

従来どおり `BossBattle.sln` / `BossBattle.vcxproj` でビルドします(プラットフォームツールセットは v140)。DirectX SDK は不要です(`dx9_compat/` の互換ヘッダーを使うため)。

Windows での実ビルドは未確認です(mac と Web のみ確認しています)。互換ヘッダーの描画・入力・音はフックが未実装のため、Windows では動作しない見込みです(未確認)。

## ディレクトリ構成

| パス | 内容 |
|---|---|
| `src/core/` | 起動・アプリ本体・描画・音・テクスチャ・デバッグ表示・汎用処理 |
| `src/input/` | キーボード・パッドの入力 |
| `src/scene/` | モード管理・タイトル・チュートリアル・ゲーム・リザルト・ランキング・フェード |
| `src/camera/` | カメラ |
| `src/object/` | 描画オブジェクトの基底・空・モデル・モーションなど |
| `src/game/` | プレイヤー・敵・弾・アイテム・ステージ・背景 |
| `src/ui/` | HP・ゲージ・数字・コンボ・ダメージ・メッセージ・タイマー |
| `dx9_compat/` | DirectX 9・DirectInput・XAudio2・XInput・Win32 の互換ヘッダー(SDL・GL・stb は含まない) |
| `src/platform/platform_main.cpp` | 起動処理・ウィンドウ・入力・音声・Web 用ループ |
| `src/platform/platform_gl.cpp` | OpenGL(Web では WebGL2)による描画の実装 |
| `src/platform/platform_image.cpp` | 画像の読み込み(stb_image) |
| `web/shell.html` | Web 用のページ(進捗表示・開始ボタン) |
| `third_party/` | 外部ライブラリ(`stb_image.h`)。出典は `third_party/README.md` |
| `data/` | モデル・モーション・テクスチャ・音源・ランキング。音源の元ファイル名は `data/README.md` |
| `CMakeLists.txt` | mac / Web 用のビルド定義 |
| `tools/gen_models.py` | `data/MODEL/` の `.x` を生成する(`python3 tools/gen_models.py`) |
| `docs/design/` | モデルの設定画(Muse で生成) |

## 既知の制約

| 項目 | 内容 |
|---|---|
| ゲームパッド | 未実装(`XInputGetState` は未接続を返す)。キーボードのみ |
| フォグ | 未実装 |
| ランキング(Web) | 保存先がブラウザ内のメモリ上のため、リロードで初期値に戻る |
| 起動時間(Web) | BGM が約 52MB で、起動前に全ダウンロードする |
| Windows 実機ビルド | 未確認 |

## ライセンス・出典

| 対象 | 内容 |
|---|---|
| `third_party/stb_image.h` | v2.34。MIT / Public Domain の選択制で、本プロジェクトでは MIT を選択(全文はファイル末尾) |
| 音源(`data/BGM/`・`data/SE/`) | 帰属表示が不要なフリー素材を使用。元のファイル名は `data/README.md` に記録 |
| モデル(`data/MODEL/`) | Muse で生成した設定画(`docs/design/`)をもとに Claude Code が生成 |
| テクスチャ・モーション | 帰属表示が不要なフリー素材を使用 |
| このプロジェクト自体 | ライセンスは未設定 |
