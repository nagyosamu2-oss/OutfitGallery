# Outfit Gallery 2.4.0 — 2026-12-04

## 2.3.3からの更新内容

- 「着替え編集」を追加しました。現在の衣装から、装備プラグイン・登録済み全身セット・頭装備・小物を組み合わせて試着できます。通常着替えでは実装備、重ね着では見た目として確定し、キャンセルで編集前へ戻せます。
- 装備一覧で候補に留まると、その装備のワールドモデルを小窓で確認できます。ライブプレビューの右スティック回転、パッド／右ドラッグそれぞれのY軸反転、プラグインのお気に入り、「同じ装備セット」のウィッグ候補設定も追加しました。
- 編集中もキャラクター／ライブプレビューを操作し、現在の組み合わせを撮影・登録できます。撮影時は左側に写真カードの見え方を短時間表示します。
- 装備候補を基本・部位・スロット・名前順で並べ替えられます。「同じ装備セット」は現在の組み合わせの定義元・上書きプラグインから候補を集めます。
- 「オートプレビュー」を追加しました。初期OFFで、候補に約0.3秒留まると仮試着、クリック／Aで確定します。画面左側のメニュー枠外では元の確定状態へ戻り、右のキャラクター／ライブプレビューでは仮試着を保って操作できます。
- 現在の装備ON/OFFと選択履歴を追加しました。パネルを開いている間は項目の並びを固定し、チェックだけを更新します。閉じて開き直すと最新の構成・履歴へ更新します。
- 装備のロックを追加しました。装着中の部品を右クリック／装備一覧でパッド左でロックし、同スロットの装備への置き換えを防げます。右欄での明示的なOFFは可能です。
- 左の候補を再選択して解除すると、途中で選んだ装備を順に戻すのではなく、編集開始時の組み合わせを基準に比較できます。右の「現在の装備」のOFFは、その装備だけを外します。
- 頭装備・小物の画像選択は、左側の上下範囲外に約0.3秒留まると閉じます。右のプレビュー操作は維持し、右クリック／Bでも戻れます。サムネイルサイズはメイン画面と共通です。
- 写真の装着中表示とカーソル枠を見やすくしました。頭装備・小物の装着中は青、カーソルが重なる場合は黄色を優先します。編集画面の枠位置と履歴欄のクリックも修正しました。
- 編集用のゲームパッド操作と、下部の「？」から開く簡潔なヘルプを追加しました。初回案内にはプレビューのぼかし設定例を表示します。
- 手動の衣装・見た目編集で一部の装備を過剰に除外していた事前判定、スロット無し装備を装着中に編集を開始できない問題、切り替え時の表示更新を改善しました。装備MODの対応モデルを追加する変更ではありません。
- 任意設定「ボディ装備（スロット32）がない間は重ね着を一時停止」を追加しました。初期OFFで、ONでは実装備の胴が外れている間、重ね着・自動着替え・服装維持を一時停止します。試着中の一時表示は対象外です。
- 自毛物理の追加連携について、確認済みFSMP 4.1.1 AVXバイナリとの照合付きで1.5.97経路を追加しました。1.5.97の実機動作、他のFSMPバイナリは未確認です。
- リンク武器付きの通常全身セットを再クリックして解除した場合も、既存の元武器への復帰設定に従って戻します。途中の手動持ち替えを優先し、元から持っていた武器・弾薬は削除しません。

## Changes since 2.3.3

- Added an outfit editor: combine parts from equipment plugins, saved full outfits, headgear and accessories. Confirm as actual equipment in normal mode or as appearance in transmog mode; cancel restores the opening state.
- Pausing on an equipment candidate shows its world model in a small preview. Added right-stick rotation of the live character preview, separate gamepad/right-drag Y inversion, favorite plugins and wig-candidate filtering for Same outfit set.
- Keep using the character/live-preview controls while editing, and capture/register the current combination without finishing the edit. A brief photo-card preview appears on the left after an editor capture.
- Sort equipment by default, body part, slot or name. Same outfit set collects candidates from the defining and overriding plugins used by the current combination.
- Added Hover preview, OFF by default: pause on a candidate for about 0.3 seconds to try it temporarily; click/A confirms. Moving outside the left menu restores the confirmed look, while moving to the character/live preview keeps the temporary look for camera adjustments.
- Added current-equipment checkboxes and selection history. Rows stay in place while the panel is open; only checkmarks change. Reopening refreshes the sections and order.
- Added equipment locks: right-click a worn part, or press Left within the equipment list, to prevent same-slot replacement. Explicitly unchecking it in the right panel is still allowed.
- Repeating a selection in the left catalog compares against the opening combination instead of stepping back through intermediate choices. Unchecking current equipment on the right removes that part directly.
- Headgear/accessory photo pickers close after about 0.3 seconds outside the upper/lower bounds of the left area, while allowing right-side preview controls. Right-click/B also goes back. Thumbnail sizing shares the main Gallery preference.
- Improved photo feedback: worn headgear/accessories use blue, with yellow taking priority under the cursor. Fixed editor frame alignment and history-panel clicks.
- Added editor gamepad controls and concise footer [?] help, plus an illustrated first-use blur-setting guide.
- Improved overly restrictive manual equipment/appearance checks, starting edits while wearing slotless functional items, and model refreshes during changes. This does not add missing race/sex models to equipment mods.
- Added optional Pause transmog while body equipment (slot 32) is absent. It defaults OFF; when enabled, it suspends transmog, automatic outfits and outfit maintenance while actual body equipment is missing. Temporary try-on looks are excluded.
- Added a Skyrim 1.5.97 path for the native-hair physics bridge, guarded by exact checks against measured FSMP 4.1.1 AVX binaries. Gameplay on 1.5.97 and other FSMP binaries remains unverified.
- Repeating a linked normal full-outfit selection to remove it now also uses the existing original-weapon return setting. Manual hand changes take priority. Pre-owned weapons and ammunition are not deleted.

## 更新について / Updating

Skyrimを終了して更新してください。既存の写真・プリセット・Library.json・設定・対になる.ess/.skseは保持します。カスタマイズ済みINIも保持してください。新規ゲームや既存衣装の再登録は不要です。
今回の色変更試作は含めず、「この組み合わせを着用」は従来の白文字です。「？」の色は維持しています。
元から持っていた装備は削除しません。生成品の回収は既存の識別・保護条件に従います。弾薬補充は既存の任意設定（初期OFF）で不足分を20本まで追加し、追加弾薬は回収しません。

Exit Skyrim before updating. Preserve captures, presets, Library.json, settings, your customized INI and paired .ess/.skse saves. No new game or re-registration is required.
The experimental gold apply-button text is excluded; its normal white text is retained. Footer [?] coloring is retained.
Existing possessions are not deleted. Generated-item cleanup retains its identification/protection rules. Optional ammo top-up remains OFF by default, adds only the deficit up to 20, and does not reclaim added ammunition.
