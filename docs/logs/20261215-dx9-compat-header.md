# 振り返り: feature/replace-directx9(2026-12-15)

## 依頼内容

| 項目 | 内容 |
|---|---|
| 背景 | DirectX9 製のプロジェクトを、mac や Web 上で動かせるようにしたい。就活用の改修で、最新 Windows に DirectX SDK を入れずに動作確認できることが重要 |
| 依頼 | DirectX9 固有要素の互換ファイルを専用フォルダにまとめ、DirectX9 固有の機能はすべてそこから参照する形にする。第1弾は `d3dx9.h` の互換版を用意し、`D3DXVECTOR3` を置き換える |
| 方針の決定 | 実 d3dx9 に分岐せず、Windows の既存ビルド設定ごと互換ファイルに置き換える |
| 範囲 | 案A(`D3DXVECTOR3` のみ)に確定。他の型・関数は反映状況を見て順次置き換え、そろってからビルドする |
| 統合 | `feature/mac-native-sdl` とは統合しない。実装方法の参考に読むだけにする |
| Web 表示 | 理想だが詳細は未決。今回は扱わない |

## 対応内容

```
変更前: 24ファイル ─ <d3dx9.h> ─▶ DirectX SDK (June 2010)
変更後: 24ファイル ─ "dx9_compat/d3dx9.h" ─▶ 自前 D3DXVECTOR3(_WIN32 分岐なし)
```

| 変更 | 内容 |
|---|---|
| 新規 | `dx9_compat/d3dx9.h`(`FLOAT` と `D3DXVECTOR3` の自前定義) |
| 置換 | 24ファイル(.h 20 / .cpp 4)の `#include <d3dx9.h>` を互換ヘッダに変更 |
| 削除 | `main.h` の `#pragma comment(lib,"d3dx9.lib")` |
| 変更 | `BossBattle.vcxproj` の Win32 Debug/Release から DirectX SDK の `IncludePath` / `LibraryPath` を4行削除し、`ClInclude` を1行追加 |

- 実装した演算は、コンストラクタ(引数なしは未初期化)、`+= -= *= /=`、単項 `+` / `-`、`+ - * /`、`float * vec`、`==` / `!=` です。
- ソースは Shift-JIS(cp932)のため、`sed` で include 行だけを置換し、再エンコードしていません。

## コミット

| commit | 内容 |
|---|---|
| `401c8d4` | d3dx9.hを互換ヘッダに置換しD3DXVECTOR3を自前定義(27ファイル) |
| `09595ca` | d3dx9.hの先頭コメントを既存ヘッダの書式に統一(門番の指摘【任意】への対応) |

- push はしていません(上流ブランチなし)。
- `docs/` は未追跡で、コミットに含めていません。

## 経緯

```
受付(依頼書作成) ─▶ ユーザー修正(Windows 設定ごと置換) ─▶ 依頼書を改訂
  ─▶ 範囲を案Aに確定 ─▶ 狩人が実装(401c8d4)
  ─▶ 門番(base: renewal-develop) ─▶ 【任意】を自動差し戻し ─▶ 修正(09595ca) ─▶ 再確認でマージ可
```

- 受付は、実 d3dx9 を外すと `D3DXVECTOR3` 以外が未定義になり、Windows ビルドが通らなくなる点を指摘しました。案A/B/C を比較し、ユーザーが案Aで確定しました。
- 門番の往復は1回でした。

## 未解決の論点(案C: 今回は手を付けない)

| 論点 | 内容 |
|---|---|
| `D3DXVECTOR3` → `D3DVECTOR` の代入 | `light.cpp` の52, 74, 96行目 `m_Light[n].Direction = m_vecDir;` が型不一致になる。実 d3dx9 では `D3DXVECTOR3 : public D3DVECTOR` だった |
| `d3d9.h` の include | 変更前は `<d3dx9.h>` が間接的に include していた。いまはリポジトリ内のどこにも無く、`LPDIRECT3DDEVICE9` や `D3DLIGHT9` などの D3D9 本体の型が未宣言になる |

- 解決案は、A: 互換ヘッダで `<d3d9.h>` を include し `: public D3DVECTOR` にする、B: `main.h` 等で `<d3d9.h>` を include し `light.cpp` を成分ごとの代入にする、の2つです。
- ユーザーは案C(今回は対応せず、D3D9 本体を扱う後続の依頼で決める)を選びました。
- 後続の依頼(COLOR・MATRIX・関数群)では解消しないため、D3D9 本体の互換化の依頼で必ず扱います。

## 後続の作業候補

1. `D3DXVECTOR2/4`・`D3DXCOLOR`・`D3DXMATRIX`・`D3DXPLANE` と数学関数(約15種)を互換化する。
2. メッシュ(`D3DXLoadMeshFromX` ほか)、テクスチャ、フォントを互換化する。
3. D3D9 本体の扱いを決める(上の未解決の論点を含む)。
4. `input_keyboard.h` / `input_joypad.h` の `#pragma comment`(`dxguid` / `dinput8` / `xinput`)を整理する。
5. `.gitattributes` で cp932 を明記する。
6. `BossBattle.vcxproj.filters` に `dx9_compat/d3dx9.h` を追加する(動作には影響しない)。
7. Web 表示の方式を決める。

## 未確認(ユーザーの実機確認)

- Windows 実機ビルドで、`D3DXVECTOR3` 起因のエラーと `d3dx9.h` 未検出のエラーが出ないか。ただし他の D3DX 型が未定義のため、現時点ではビルドは通らない想定です。
- DirectX SDK のパスを外したあと、`d3d9.h` / `dinput.h` / `xinput.h` が Windows SDK から解決できるか。
- v140 ツールセットが使えるか。
- 新しいコメント行が、Windows 上で cp932 として正しく表示されるか。

## 記録の保存先

- 依頼書: `~/.claude/docs/work/BossBattle/replace-directx9/01-d3dx9-vector3-compat.md`
- 門番の報告: `~/.claude/docs/work/BossBattle/replace-directx9/guard-20261215-1104.md`

---

# 追記: 残りのジャンルの互換化(/goal による一括対応)

## 依頼内容

| 項目 | 内容 |
|---|---|
| 依頼 | DirectX9 を想定している処理のうち、互換ファイルが無いものをジャンルごとに `/hunt` で実装し、適宜コミットする |
| 優先 | 動作確認は後回しにし、置き換えの完了を優先する |
| 完了後 | `/guard renewal-develop` を実行し、問題なければ止まる |

## 対応内容

```
d3dx9.h ─▶ d3d9.h ─▶ win32.h      (依存の向き。dinput.h / xinput.h / xaudio2.h も win32.h を参照)
```

| ジャンル | 互換ファイル | commit | 挙動(スタブ) |
|---|---|---|---|
| D3DX メッシュ・テクスチャ・フォント | `d3dx9.h` に追記 | `d839233` | 読み込み関数は失敗を返し、出力ポインタは `nullptr` |
| D3D9 本体 | `d3d9.h`(新規) | `037eb06` | 全メソッド成功扱い。`Lock` は実メモリを返す。`D3DXVECTOR3` / `D3DXMATRIX` を `D3DVECTOR` / `D3DMATRIX` の継承にして、前回保留した型不一致を解消 |
| Win32 基本型・API | `win32.h`(新規) | `bf53c22`、`f2ac08f` | ウィンドウは作らず、`PeekMessage` は毎回 `WM_QUIT`。ファイル I/O は `fopen` ベースの実読み込み。非 Windows では `DWORD` / `LONG` / `HRESULT` を32bit |
| 入力 | `dinput.h`、`xinput.h`(新規) | `276623d` | キー未押下、パッド未接続(キーボード操作側に入る) |
| サウンド | `xaudio2.h`(新規) | `b7fbc70` | 無音。`GetState` は常に再生中でない |
| ビルド指定 | なし | `76b65ae` | `main.h` の `#pragma comment`(`d3d9.lib` / `winmm.lib`)を削除 |
| 門番指摘の反映 | なし | `9b5ae44`、`e0d82eb` | `D3DXFailed` の削除、コメントの現状合わせ、スタブであることの明示、見出しの空行 |

## 経緯

```
調査 ─▶ 5ジャンルを順に: 受付(依頼書) ─▶ 狩人(実装・commit)
     ─▶ main.h の pragma 削除 ─▶ /guard renewal-develop ─▶ 自動修正2回 ─▶ マージ可
```

- 依頼書は `~/.claude/docs/work/BossBattle/replace-directx9/03〜07`、門番の報告は `guard-20261215-1406.md` です。
- 推奨案で進めた判断: スタブは成功扱い、型幅は非 Windows で32bit、`XInputGetState` は接続なし、`GetState` は常に0。

## 未解決・判断待ち

| 論点 | 内容 |
|---|---|
| `dinput.h` の `inline const` 変数 | 解決済み: 門番の推奨案Aで `inline` を外して `const` に変更(commit `6895551`)。`-std=c++11` / `c++17` の syntax-check と2 TU のリンクは通過。v140 の実ビルドは未確認 |
| スタブへの `TODO:` | 解決済み: ユーザー指示で付与(commit `c10b8b0`、10か所、コメント行のみ) |

## 既知の制約・未確認

- 非 Windows ではメッセージループが即終了するため、`Update` / `Draw` は走らず、見た目の確認はできません。`macOS` には `main()` もなく、リンクと実行は未確認です。
- `sound.cpp` の wave ファイル名が cp932、実ファイル名が UTF-8 のため、`fopen` が失敗して `Init` が途中終了する可能性があります。
- 変更前から存在し、今回とは無関係なエラー: `camera.cpp`(一時オブジェクトのアドレス取得)、`bullet.h:41`、`player.cpp:1095` 付近(引数名 `and`)、`ranking.cpp` / `game.cpp` の `CTime`(自作 `time.h` のガード名が macOS SDK と衝突)。
- Windows 実機ビルド(v140、Unicode 構成、`WinMain` のリンケージ)、実 D3DX との数値一致は未確認です。

## 後続の作業候補(更新)

1. v140 で `dinput.h` が通ることを、Windows 実機で確認する(`inline` 変数は解消済み)。
2. メッセージループを回す方式と、`main()` エントリを決める(Web 表示の方式と合わせて)。
3. 実描画・実入力・実音声の実装方式を決める(スタブには `TODO:` を付与済み。決まったら該当 TODO を実装する)。
4. `sound.cpp` のファイル名(cp932 / UTF-8)と、`PlaySound` の null 参照を整理する。
5. `_CrtSetDbgFlag` を `0` にするマクロで、Windows Debug のリーク検出が無効になっている点を見直す。

---

# 解決: PR 作成

- 2026-12-15 に `mc-t-sato` へ Write 権限が付与され、`renewal-develop` と `feature/replace-directx9` を push。PR #1(`feature/replace-directx9` → `renewal-develop`)を作成し、ユーザーがマージした(`5a41bf5`)。
- 続きは `20261215-mac-native-sdl2-opengl.md`(段階 1〜5)と `20261216-web-emscripten-webgl2.md`(段階 6)。
