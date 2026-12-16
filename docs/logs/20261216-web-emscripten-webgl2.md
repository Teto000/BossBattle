# 振り返り: feature/web-emscripten(2026-12-16、PR #3)

## 依頼内容

| 項目 | 内容 |
|---|---|
| 目的 | mac ネイティブ版に続き、ブラウザ(Emscripten / WebGL2)でも動かす |
| 方針 | Web 固有の処理は `#ifdef __EMSCRIPTEN__` と `web/shell.html` に閉じる。`main.cpp` は変更しない(案 C: Web 用ループは `platform_main.cpp` に持つ) |
| 対象外 | ランキングの永続化、GitHub Pages での公開、BGM の遅延ロード、パッド |

## 対応内容

```
Emscripten ─▶ SDL2 port + WebGL2(GL ES 3.0)─▶ 蓄積式ループ(1/60 秒固定、1 回の描画で最大 3 更新)
data/ ─▶ --preload-file(.data 約 58MB)─▶ shell.html の「クリックして開始」(音の自動再生制限の回避)
```

| 段階 | 内容 | commit |
|---|---|---|
| 6a | `START.png` を `Start.png` に改名(大文字小文字を区別する環境向け) | `d3eee17` |
| 6a | CMake の Emscripten 分岐、GL ES 切替(`GLSL_HEADER`)、Web 用ループ | `fb9daf6` |
| 6a | `MeshField` のインデックス書き込みが確保を 2 本超える問題を修正(`mesh.cpp:155`) | `6a4b32e` |
| 6b | `web/shell.html`(開始ボタン、進捗、スクロール防止)、音バッファ 2048 | `2961c0c` |
| 6b | `ranking.cpp` のパスの `\\` を `/` に変更(2 箇所) | `e0c1fcf` |
| 6c | `README.md` を新規作成 | `fb74f7c` |
| 門番の指摘 | 開始前はキー抑止をしない(キーボードだけで開始できるように)ほか、README・コメントの修正 | `ef3c4db` |

- 生成物: `.data` 57,889,695 B、`.wasm` 658,237 B、`.js` 176,256 B、`.html` 2,130 B。
- ビルド: `emcmake cmake -S . -B build/web -DCMAKE_BUILD_TYPE=Release && cmake --build build/web`。emsdk は Python 3.10 以上が必要で、`EMSDK_PYTHON` で指定する。

## 経緯・つまずき

```
emsdk 導入 ─▶ Python 3.9 で失敗 ─▶ brew で python@3.12 を導入(ユーザー承認)
Web 初回起動 ─▶ memory access out of bounds ─▶ 原因: mesh.cpp が 336 本を 334 本の確保へ書込
            ─▶ 修正(ユーザー承認)─▶ ASan で追加のヒープ破壊なし
```

| 論点 | 内容 |
|---|---|
| `mesh.cpp` の修正 | 縮退インデックスが最終行にも入っていた。`if (X == m_nNumDivision && Z < m_nNumDivision - 1)` に変更し、確保 334 本・書き込み 334 本にそろえた。描画結果はネイティブで修正の前後に一致 |
| `ranking.cpp` | ネイティブでも `data/TEXT/Ranking.txt` を読み書きするようになる。mac でリザルトまで遊ぶと追跡ファイルが書き換わる(Windows 版と同じ挙動) |
| 検証方法 | ヘッドレス Chrome(`--headless=new --use-angle=swiftshader`)と CDP。通常ブラウザの窓は開かず、`emrun` は使わない |
| 門番の往復 | 1 回(【要対応】0。【推奨】3・【任意】2 を修正) |

## 配布方法の整理(公開はしていない)

| 候補 | 評価 |
|---|---|
| GitHub Pages | 1 ファイル 100MB 制限に対し `.data` は約 58MB で載る |
| Cloudflare Pages | 1 ファイル 25MiB 制限のため載らない |
| Netlify / Vercel / itch.io | 制限は要確認 |

- 制限値はネットワーク確認をしておらず、公開前に現行ドキュメントでの確認が必要。
- 音源・素材のライセンスが不明のため、公開前に確認が必要。

## 未確認・既知の制約

- Windows(MSVC v140)の実ビルド。`BossBattle.vcxproj` に `platform_*.cpp` は無く、Windows では動作しない見込み。
- リザルトまでの遷移、120/144Hz でのゲーム速度、背景タブでの挙動。
- 開始ボタンで Enter を長押ししたとき、キーリピートがタイトルを飛ばす可能性(推測)。
- 初回ダウンロードが約 58MB(BGM が約 52MB)。
- フォグ・パッド未実装。`COrbit::Update` の境界外参照は未修正。

## 後続の作業候補

1. コード修正パート: `COrbit::Update` の境界外参照、`CModel` / `CObjectX` の未初期化メンバー、`CSound::CheckChunk` の無限ループ、`CSound::Init` の戻り値、`CInput` の null `this`。
2. Windows(v140)の実ビルドと動作確認。
3. 公開方法の決定(ホスティング、素材のライセンス確認、必要なら BGM の遅延ロード・ファイル圧縮)。
4. `docs/mac-d3d9-mapping.md` のフォグの記載を実装に合わせる。

## 記録の保存先

- 依頼書・検証記録・門番の報告は、作業の区切りで削除済み。経緯は git の履歴と PR #3 に残っている。
