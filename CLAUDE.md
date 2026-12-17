# BossBattle

DirectX 9 製の 3D ボスバトルゲーム。mac(SDL2 + OpenGL)と Web(Emscripten)でも動かす。ビルドと起動は `docs/build.md`、ファイルの場所は `.claude/FILE_INDEX.md` を参照する。

## リニューアルの方針

改修の作業の前に `docs/renewal-plan.md` を読む。決定や変更があれば、同じファイルに反映する。

- 大掛かりな改修や動きが変わる変更は `/hunt` で行う
- `feature/player-combo-attacks` はマージせず、派生もしない(参考用)

## ブランチのルール

- `renewal-develop` には直接コミット・push しない。必ず `feature/内容` 形式の作業ブランチを切り、`renewal-develop` へは PR でマージする

## 作業終了時のルール

作業の区切り(PR にまとめる単位)で、次の2つを行う。

1. `docs/logs/` に振り返りログを追加する
   - ファイル名は `日付-内容を表す英語スラッグ.md`(例: `20261216-web-emscripten-webgl2.md`)。ブランチ名の `feature-` は付けない
   - 先頭行は `# 振り返り: ブランチ名(日付、PR #n)`。構成は既存のログ(依頼内容 / 対応内容 / コミット / 未確認・既知の制約)に合わせる
   - PR 番号は PR を作る前に決める。`gh pr list --state all --limit 1 --json number` と `gh issue list --state all --limit 1 --json number` の大きい方 +1 を書く。PR 作成後に番号を直すだけのコミットは作らない(ずれたときだけ直す)

2. `docs/logs/README.md` の索引表に1行追記する(日付・日本語タイトル・PR・要約・ログへのリンク)

- ファイルの追加・移動・改名をしたときは、`.claude/FILE_INDEX.md` も更新する
