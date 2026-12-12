# Outfit Gallery 2.6.6 — 2026-12-12

## 日本語

- 英語表示で撮影背景の「Photo effects」が次の段へ回るレイアウトを改善しました。
- 幅が足りない場合は「Show backdrop floor」を「Show floor」、「Custom colour」を「Custom」へ短縮し、その行の横間隔を少し詰めます。十分な幅では従来のラベルを表示します。非常に狭い場合の折り返しは維持します。
- 設定・ポーズ・背景ライト・Motion Matching Locomotion対応・Cinematic DoF連携の動作は2.6.5と同じです。

## English

- Improved the studio backdrop row so Photo effects stays on the same row at the reported English UI size.
- When space is limited, Show backdrop floor becomes Show floor, Custom colour becomes Custom, and horizontal spacing is reduced for that row. Full labels remain when there is enough space; very narrow layouts can still wrap.
- Preserves 2.6.5 pose features, saved settings, backdrop lighting, Motion Matching Locomotion compatibility and optional Cinematic DoF integration.

## 更新 / Updating

Skyrimを終了し、通常のフルZIPをMOD管理ツールで更新してください。既存の写真・装備・ポーズ・設定は保持してください。別Update ZIPはありません。個別編集したINIは保持し、古い試作DLLが本版を上書きしないようにしてください。

Exit Skyrim and install the full runtime ZIP with your mod manager. Keep existing photos, outfits, poses and settings, and preserve a manually customized INI. There is no separate Update ZIP. Ensure older trial DLLs do not override this release.

## 検証 / Validation

修正試作の英語レイアウトは実ゲームの画像で確認済みです。通常幅と拡大文字の実ImGui検証を含む115項目の選択テストが通過しました。製品コードは確認済み試作から版表記だけを変更して再ビルドします。正式版ラベルDLLの独立したゲーム起動や全環境での動作確認を意味しません。

The corrected trial layout was confirmed by the user's in-game screenshot. All 115 selected tests passed, including actual ImGui layout checks at normal and enlarged font sizes. The release changes only version labels in production code. An independent game launch of the release-labelled DLL or exhaustive runtime/modlist coverage is not claimed.
