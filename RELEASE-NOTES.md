# Outfit Gallery 2.5.0 — 2026-12-06

## 2.4.0からの更新内容

- 撮影照明を追加。カメラプリセット右の電球ボタンから開き、「機能ON」「メインライト」「フェイスライト」を個別に切り替えられます。メインライトの8方向・色・強さ・位置、フェイスライトの色・強さ・範囲・高さを調整できます。
- フェイスライト設定はドラッグで移動できる小窓に表示。照明パネルを閉じても点灯を維持し、ギャラリー終了・ロード時には消灯します。プレイヤー／フォロワーと停止中の調整に対応。Screenshot Lighting Assistantの別途導入は不要です。
- 通常着替えの再クリック解除後に、Outfit Galleryが生成した対象品の回収が実行されない場合がある問題を修正。元から所持していた装備の保護は維持します。
- SmoothCam併用環境の一部でギャラリーを開けない場合に、連携APIの再取得を試みるよう改善しました。
- メインギャラリーの衣装名検索で、英字ASCIIの大文字・小文字を区別しないようにしました。
- 配布ZIPの説明書・変更履歴・ライセンスをDocs/OutfitGallery/へ整理しました。
- 付呪装備の保存失敗時に、対象装備と失敗理由を記録する診断を追加。付呪の対応範囲や制限を変更する修正ではありません。

## Changes since 2.4.0

- Added photo lighting, opened with the bulb button beside the camera presets. Lighting enabled, Main light and Face light have independent controls. Adjust the main light's eight directions, colour, strength and position, and the face light's colour, strength, range and height.
- Face-light settings use a movable window. Closing the lighting panel keeps the lights on; closing Gallery or loading a save turns them off. Supports the player, followers and adjustments while paused. No separate Screenshot Lighting Assistant installation is required.
- Fixed a case where generated-item cleanup did not run after clicking a normal outfit again to remove it. Pre-owned equipment remains protected.
- Improved recovery when the SmoothCam integration API was unavailable and Gallery could not open in some setups.
- Main Gallery outfit-name search now ignores English ASCII letter case.
- Moved runtime documentation, changelogs and licence notices to Docs/OutfitGallery/.
- Added item and failure-reason diagnostics when saving an enchantment fails. This does not change enchantment support or its validation limits.

## 更新 / Updating

Skyrim終了後に更新し、既存のINI・写真・衣装・設定を保持してください。検証版や旧版のDLLより本版を優先してください。新規ゲームや衣装の再登録は不要です。

Exit Skyrim before updating. Keep your existing INI, photos, outfits and settings. Give this DLL priority over older or trial builds. No new game or outfit re-registration is required.
