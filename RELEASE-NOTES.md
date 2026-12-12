# Outfit Gallery 2.6.5 — 2026-12-12

## 日本語

- Motion Matching Locomotion使用時、納刀状態でGalleryを開けない問題に対応しました。TDMの移動制御状態を確認して調整し、抜刀せずに撮影を開始できます。
- ポーズプリセットを追加。導入済みポーズmodの対応ポーズを、現在の姿勢と見本写真から登録し、画像クリックで再生できます。ポーズ名はマウスオーバーで確認できます。
- ポーズmodの選択、すべての対応候補からのランダム再生、前後への順送りに対応。登録前にポーズを探す用途にも使えます。
- ポーズ画面は照明と同じ領域に展開し、画像サイズ・通常／縦長の表示設定を独立して保存します。タブの追加・名前変更、画像ドラッグによる並べ替え・タブ移動、ゴミ箱からの復元に対応しました。ゴミ箱の右クリックから対象を確認して一括削除できます。
- 背景ライトに6枠、撮影背景に9枠の名前付きプリセットを追加。数字を右クリックして現在値の保存・名前変更、左クリックで呼び出します。撮影背景には背景ライトの値・色もセット保存でき、呼び出すと保存対象が自動的にONになります。登録した設定はゲーム再起動後も保持します。
- ポーズの操作説明はパネル起動時に表示し、操作開始後は非表示にしました。右上の「？」からいつでも確認できます。
- Cinematic DoFとの任意のプレビュー対象連携を維持しています。

## English

- Fixed Gallery failing to open with weapons sheathed when using Motion Matching Locomotion. Movement-control handoff respects TDM's directional movement state; drawing a weapon is no longer needed for this case.
- Added photo-based pose presets. Register a supported pose currently supplied by an installed pose mod, then click its photo to replay it. Hover a photo to see its name.
- Browse compatible pose sources, play a random pose from all sources or the selected source, and step backwards/forwards through candidates before registering favourites.
- The embedded pose panel has independent image-size and normal/portrait settings, editable tabs, drag ordering and tab moves, recoverable Trash and a reviewed Empty Trash command on the Trash context menu.
- Added six named backdrop-light presets and nine backdrop presets. Right-click a numbered slot to save current settings or rename it; left-click to recall. Backdrop presets can include light values/colour and automatically enable the stored components. Saved presets persist across game restarts.
- Pose instructions appear on opening the panel and hide after interaction. The header question-mark button opens help on demand.
- Preserved optional Cinematic DoF preview focus integration.

## ポーズの対応範囲 / Pose requirements

元のポーズmodと、そのアニメーションが登録された生成済みのビヘイビアが必要です。FNIS形式の単独・小物なしポーズが対象です。Poser Hotkeys Plus自体はGalleryからの再生に必須ではありません。アニメーションファイルは配布・コピーしません。OAR/DARの差し替え待機、武器構えなど複数クリップの合成、小物付き・ペアポーズ、アニメーション途中の姿勢の保存には対応していません。ランダム候補は導入済みの対応リストに依存します。

The original pose mod and generated behaviour registering its animations must remain installed. Supports single-actor, no-prop poses registered in FNIS-format lists. Poser Hotkeys Plus itself is not required for Gallery playback. No animation assets are bundled or copied. Arbitrary OAR/DAR replacement idles, multi-clip weapon stances, prop/paired poses and snapshots of an animation's intermediate frame are not supported. Browse candidates depend on installed compatible lists.

## 更新 / Updating

Skyrimを終了し、通常のフルZIPをMOD管理ツールで更新してください。Update専用ZIPはありません。既存の写真・装備・設定は削除不要です。既定INIを個別編集している場合は保持してください。Optionsで設定したキーはHotkeys.jsonが優先されます。MO2のOverwriteや出力MODにある個人データは配布物に含まれません。旧試作DLLが本版を上書きしないよう確認してください。

Exit Skyrim and update using the full runtime ZIP in your mod manager. There is no separate Update ZIP. Keep existing photos, outfits and settings, and preserve any manually customized INI. Options bindings in Hotkeys.json take priority. Personal data in MO2 Overwrite/output mods is not bundled. Ensure older trial DLLs do not override this release.

## 検証 / Validation

試作10で画像移動・移動後の再生・ゴミ箱一括削除を実機確認済みです。先行試作で納刀時のMotion Matching Locomotion対応、ポーズ保存／再生／切替、背景・ライトプリセット保存と再起動保持・一括反映も確認されています。公開版は版表記を変更して再ビルドし、自動テスト115項目を実行します。正式版ラベルのDLL自体のゲーム起動や全環境での網羅的確認を意味しません。

User-confirmed trials cover photo ordering/replay, Empty Trash, sheathed Motion Matching Locomotion entry, pose capture/playback/switching and persistent combined scene presets. The release rebuild changes version labels only and runs 115 selected tests. This does not claim an independent game launch of the release-labelled DLL or exhaustive runtime/modlist coverage.
