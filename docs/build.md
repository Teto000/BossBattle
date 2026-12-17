# ビルドと起動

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
