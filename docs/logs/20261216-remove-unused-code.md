# 振り返り: feature/remove-unused-code(2026-12-16、PR #?)

## 依頼内容

| 項目 | 内容 |
|---|---|
| 背景 | 呼び出しのない関数・マクロ・コメントアウトコードなどが残っていた |
| 目的 | 動作を変えずに未使用コードを削除する |
| 追加指示 | `data/mqo/*.mqo`・未使用の enum 値・未使用のメンバー変数も削除してよい(履歴から戻せる) |

## 対応内容

```
削除前に単語一致で使用0件を確認 ─▶ 宣言と実体を削除 ─▶ 再検索で0件・mac / Web ビルド・--dump-frame 比較
```

| 種類 | 内容 |
|---|---|
| 未使用メソッド | 22個(宣言と実体)。`CObject2D` / `CObject3D` / `CInputJoypad` など |
| 未使用インライン | 14個(player.h・enemy.h・motion.h・model.h など) |
| マクロ | `MAX_OBJECT` |
| コメントアウトコード | timer / renderer / utility / camera / stage / item / enemy / mesh / motion / meshfield / orbit / title |
| メンバー変数 | `m_TargetPos`・`m_fRot`・`m_fScal`・`m_viewport`・`m_nDigit` など、読まれず初期化のみのもの |
| enum | `CApplication::GAMEMODE`(使うメンバー `m_gameMode` ごと)、`CModel::MODELTYPE`(`m_type` ごと) |
| `data/mqo/*.mqo` | 3ファイル。`CMakeLists.txt` の除外指定と `README.md` の記述も削除 |

## 残したもの

| 対象 | 理由 |
|---|---|
| `MODE_FADE`・`OBJTYPE_STYLESHIFT` | 使われていないが、削除すると後続の値(`MODE_MAX`・`OBJTYPE_SKY` など)の数値がずれる |
| `OBJTYPE_FADE`・`GAUGETYPE_NONE` | 先頭値(=0) |
| `JOYKEY_*`(START・BACK など) | `(JOYKEY)nCntKey` のループでキャストして使うため、数値の並びを保つ |
| `TEXTURE_*`・`MESSAGE_*`・`BGTYPE_*` など | 配列・パス表と添字で対応している |
| `m_pBullet`・`m_pDamage`・`m_pItem`・`m_pMessage`・`m_pRanking` | 読まれないが `Create()` の戻り値の代入のため、消すと呼び出し側の書き換えが要り、差分が削除だけでなくなる |
| `CMesh::CollisionMesh()` | 本体が全てコメントアウトされていたため、コメントだけ削除。空の関数と呼び出しは残した |

## コミット

| commit | 内容 |
|---|---|
| `730c1a5` | 未使用の関数・メンバー変数・enum・コメントアウトコード・mqo を削除する |

## 未確認・既知の制約

- Windows(Visual Studio)でのビルドと、入力系(ジョイパッド・キーボード)の実プレイは未確認。呼び出し0件の検索で代替した。
- `--dump-frame`(game・title、300フレーム)は削除前後で完全に一致した。
