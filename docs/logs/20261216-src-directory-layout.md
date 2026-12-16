# 振り返り: refactor/directory-layout(2026-12-16、PR #4)

## 依頼内容

| 項目 | 内容 |
|---|---|
| 背景 | リポジトリ直下に約 100 個の `.cpp` / `.h` が並び、どこに何があるか分かりにくい |
| 目的 | 役割ごとに `src/` 配下へ整理し、全体の索引を用意する |
| 方針 | ファイルの中身は変えず移動だけにする(git の履歴を追えるようにする) |

## 対応内容

```
変更前: 直下に *.cpp / *.h ─▶ include はファイル名のみ
変更後: src/{core,input,scene,camera,object,game,ui,platform}/ ─▶ include パスにフォルダを追加
```

| 変更 | 内容 |
|---|---|
| 移動 | 約 100 ファイルを 8 フォルダへ(`src/platform/` は SDL2 + OpenGL の実装) |
| `CMakeLists.txt` | `GLOB` を `src/` 配下の `GLOB_RECURSE` に変更。`src/` 各フォルダとルートを include パスに追加(ルートは `dx9_compat/` と `third_party/` 用) |
| `BossBattle.vcxproj` / `.filters` | ファイルの参照先と `AdditionalIncludeDirectories` を新しい配置に更新(Windows 側) |
| `README.md` | ファイル構成の表を `src/` 配下の説明に更新 |
| `.claude/FILE_INDEX.md` | どこに何があるかの索引を新規追加 |

## 自作 `time.h` の改名

- 自作の `time.h` は標準の `<time.h>` を上書きするため、専用の `src/ui/timer/` に隔離し、include パスに加えない対応にしていた。
- 隔離をやめ、`src/ui/timer.h` / `timer.cpp` に改名した。標準の `<time.h>` と衝突せず、include パスの特別扱いが不要になった。
- `game.cpp` / `ranking.cpp` の include を `"timer.h"` に変更した。

## コミット

| commit | 内容 |
|---|---|
| `5c6cb05` | ディレクトリを整理 |
| `9edebbc` | 自作タイマーのファイル名を修正し、全体の索引を追加 |

## 未確認・既知の制約

- Windows(Visual Studio)での実ビルドは未確認。`.vcxproj` の更新は差分上の確認のみ。
