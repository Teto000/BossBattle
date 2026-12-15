# 音源ファイルについて

Windows(cp932)・macOS(UTF-8)・Web のどれでも同じ名前で開けるように、音源のファイル名を ASCII に改めた。元の配布ファイル名を記録する(出典・ライセンスは不明のため、元の配布ファイル名のみ記録)。

| 新ファイル名 | 元のファイル名 | SOUND_LABEL | 用途・主な呼び出し箇所 | ループ | 形式 |
|---|---|---|---|---|---|
| BGM/bgm_title.wav | 基地出撃５分前.wav(「５」は全角) | SOUND_LABEL_TITLE | タイトル BGM(title.cpp)。チュートリアル中も継続 | あり | 48000Hz |
| BGM/bgm_game.wav | The_End_of_Destruction.wav | SOUND_LABEL_GAME | ゲーム BGM(game.cpp) | あり | 44100Hz |
| BGM/bgm_result.wav | 勝利のテーマ.wav | SOUND_LABEL_RESULT | リザルト BGM(result.cpp) | あり | 44100Hz |
| SE/se_decide.wav | 刀がぶつかる音_2.wav | SOUND_LABEL_SE_BUTTOM | 決定音(タイトル・チュートリアル・リザルト) | なし | 44100Hz |
| SE/se_slash.wav | 風切り音（軽）-_1_.wav(括弧は全角) | SOUND_LABEL_SE_SLASH | 斬撃(player.cpp) | なし | 44100Hz |
| SE/se_hit.wav | ロボットを殴る1.wav | SOUND_LABEL_SE_HIT | 攻撃命中(player.cpp / bullet.cpp) | なし | 48000Hz |
| SE/se_critical.wav | ロボットを強く殴る1.wav | SOUND_LABEL_SE_CRITICAL | クリティカル(player.cpp) | なし | 48000Hz |
| SE/se_break.wav | 決定ボタンを押す16.wav | SOUND_LABEL_SE_BREAK | 敵のブレイク音(enemy.cpp) | なし | 44100Hz |
| SE/se_explosion.wav | 爆発2.wav | SOUND_LABEL_SE_EXPLOSION | 敵の爆発音(enemy.cpp) | なし | 44100Hz |

全ファイル Microsoft PCM / 16bit / stereo。ファイル名と用途が噛み合わない元の名前(se_decide の元は「刀がぶつかる音」など)は原作のまま。
