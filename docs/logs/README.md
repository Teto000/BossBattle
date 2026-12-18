# 振り返りログ 索引

新しいログを足したら、ここに1行追記する。ファイル名は `日付-内容を表す英語スラッグ.md`(ブランチ名の `feature-` は付けない)。

| 日付 | タイトル | PR | 要約 | ログ |
|---|---|---|---|---|
| 2026-12-15 | DirectX9 互換ヘッダーの導入 | #1 | `d3dx9.h` の互換版を `dx9_compat/` に用意し、`D3DXVECTOR3` を自前定義に置き換え。DirectX SDK なしでビルドできる土台 | [20261215-dx9-compat-header.md](20261215-dx9-compat-header.md) |
| 2026-12-15 | mac ネイティブ版(SDL2 + OpenGL) | #2 | 互換ヘッダーの先を SDL2 + OpenGL 3.3 で実装し、mac で動作。DirectX 側の不足は互換側に追加 | [20261215-mac-native-sdl2-opengl.md](20261215-mac-native-sdl2-opengl.md) |
| 2026-12-16 | Web(ブラウザ)対応(Emscripten + WebGL2) | #3 | 蓄積式ループと「クリックして開始」で音の自動再生制限を回避。Web 固有処理は `#ifdef __EMSCRIPTEN__` と `web/shell.html` に集約 | [20261216-web-emscripten-webgl2.md](20261216-web-emscripten-webgl2.md) |
| 2026-12-16 | `src/` 配下へのディレクトリ整理 | #4 | 直下の約 100 ファイルを役割別の 8 フォルダへ移動(中身は変更なし)。自作 `time.h` を `timer.h` に改名し、ファイル索引を追加 | [20261216-src-directory-layout.md](20261216-src-directory-layout.md) |
| 2026-12-16 | 空の球の修正 | #6 | 頂点を (n+1)×(n+1) にし、UV と巻き順を直して内側から継ぎ目なく表示。`OBJTYPE_SKY` を追加 | [20261216-sky-sphere-fix.md](20261216-sky-sphere-fix.md) |
| 2026-12-16 | プレイヤー攻撃モーション3種の改良 | #7 | `player.txt` の通常攻撃1・2・回転切りに溜め・加速・減速・硬直を付け、1段→2段→回転で威力が上がって見えるよう総フレーム数と COLLISION も調整。攻撃終了時は待機へ10フレーム補間。Web 版の Makefile(`make web` / `serve` / `run`)も追加 | [20261216-player-attack-motion.md](20261216-player-attack-motion.md) |
| 2026-12-16 | 未使用コードの削除 | #8 | 未使用の関数・インライン・メンバー変数・enum・コメントアウトコード・`data/mqo/*.mqo` を削除。数値がずれる enum や表と対応する値は残した | [20261216-remove-unused-code.md](20261216-remove-unused-code.md) |
| 2026-12-17 | リニューアル計画の追加 | #9 | 改修の前提・順番・方式を `docs/renewal-plan.md` にまとめ、`CLAUDE.md` から参照 | [20261217-renewal-plan.md](20261217-renewal-plan.md) |
| 2026-12-17 | ソースの UTF-8 化 | #10 | CP932 の106ファイルを UTF-8 へ変換し、`.vcxproj` に `/utf-8` を追加 | [20261217-utf8-source.md](20261217-utf8-source.md) |
| 2026-12-17 | Author 表記と担当範囲の整理 | #11 | AI の表記を処理を変更したファイルに限定し、README に担当範囲を追加 | [20261217-author-readme.md](20261217-author-readme.md) |
| 2026-12-17 | 軌跡の境界外参照と攻撃判定の修正 | #12 | `COrbit::Update` の範囲外読み込みを直し、攻撃判定を `IsAttacking()` に整理 | [20261217-fix-orbit-attack-check.md](20261217-fix-orbit-attack-check.md) |
| 2026-12-17 | 移動と攻撃の接続、ヒットストップ | #13 | 攻撃に踏み込みと走りの勢いを付け、後半は回避で打ち切れるようにした。剣の命中でプレイヤー・敵・軌跡を数フレーム停止し、画面を軽く揺らす | [20261217-attack-flow-hitstop.md](20261217-attack-flow-hitstop.md) |
| 2026-12-17 | モデルとステージの刷新、README の整理 | #14 | Muse の設定画をもとに `.x` 11個をスクリプトで生成。発光と環境光を追加し、地面メッシュを削除。README を AI の役割と改修内容の構成にした | [20261217-renew-models.md](20261217-renew-models.md) |
