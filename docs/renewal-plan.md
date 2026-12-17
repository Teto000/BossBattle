# リニューアル計画

学生時代に作った本作の改修計画。

## 前提(決定済み)

| 項目 | 内容 |
|---|---|
| 道具 | Claude Code と Muse(画像生成) |
| 文字コード | ソースを Shift-JIS(CP932)から UTF-8 へ変換する |
| 音源 | 圧縮する(方式は下の「提案中」) |
| 担当範囲 | README にまとめ、AI の Author 表記の方法も見直す |
| `feature/player-combo-attacks` | マージしない。参考用 |

## 順番(提案中)

| 区切り | 内容 |
|---|---|
| 1 | UTF-8 変換、Author と README の整理 |
| 2 | GitHub Pages で公開、続けて音源圧縮 |
| 3 | 移動と攻撃の接続、ヒットストップ。`COrbit::Update` の境界外参照と `player.cpp` の攻撃判定の条件式も直す |
| 4 | 敵の当たり判定の地面表示、新技1〜2個 |
| 5 | 演出(BREAK・COMBO・斬撃・衝撃・弾)、UI、タイトル・リザルト |
| 6 | カメラ、派生攻撃、スタン・吹っ飛ばし、チュートリアル |

- 世界観(ロボット・闘技場)の方向性は、区切り5の前提になるため先に Muse で決める。
- UI は `PlayerHP` のような文字での役割表示をやめ、世界観に合う見た目にする。
- Muse は UI の枠・タイトル・背景と素材に使い、斬撃や破砕の動きはコードで作る。

## 方式(提案中)

| 項目 | 案 |
|---|---|
| 公開 | GitHub Actions で Web ビルドし、`master` へのマージで GitHub Pages へ配置する |
| 音源 | BGM を OGG にして `stb_vorbis` で展開する。SE は WAV のまま |
| UTF-8 | 単独の PR で一括変換し、`.vcxproj` に `/utf-8` を追加する |
| Author | AI の新規作成は `Author : Claude Code`、処理を変更した既存ファイルは `Modified : Claude Code(内容)` を併記、include パス・改名・コメントだけのファイルは AI の表記を削除する |
| README | 「自作部分」「AI で改修した部分」「自分が判断したこと」を分ける。他の作者名(katsuki mizuki、Koduna Hirohito)との関係も書く |
