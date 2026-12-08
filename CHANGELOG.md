# Changelog

## 2.6.0 — 2026-12-08

- 着替え編集に装備のモデル画像一覧を追加。文字一覧と切替でき、列数・画像サイズ・名前表示を調整できます。装着中はチェック、ロック中は鍵で表示します。
- 画像キャッシュと近隣の先読みを追加し、スクロールで戻った際の再表示を改善しました。画像統計は設定ポップアップへ整理しました。
- 着替え編集に装備名検索と全プラグイン横断検索を追加。英字の大文字・小文字を区別せず、カンマ・読点区切りの複数語検索に対応します。
- フォロワーの着替え編集に対応。対象だけに試着し、通常着替え／重ね着で確定・写真登録できます。キャンセルでは開始状態へ戻します。
- フォロワー自動着替えの条件別割り当てを最大256人分保存し、同じフォロワーの新しいセーブへ引き継げるようにしました。自動着替えONは最大2人のまま、OFFでも割り当てを保持し、登録一覧からON/OFFと保存設定の削除ができます。
- ゲームパッド操作を改善。「モデル画像」の切替後は装備一覧へ移動。Aで一覧へ入り、0.6秒長押しで装着＋ロック切替。R1で現在装備パネルを開閉し、閉じると元の項目へ戻ります。Bでもパネルを閉じ、表示チェックを解除します。
- 明示的に外した開始時の装備は、編集セッション中の比較で自動復帰しないよう改善。開始状態へ戻す・元に戻す／やり直す・元装備の直接ONに対応します。
- 画像一覧のスクロール・枠の揺れ、モデル窓の背景と枠の重なり、お気に入りのパッド移動と重複ツールチップを調整しました。
- 「同じ装備セット」で3BBBのSMP補助アイテムが大量に候補へ出る問題を改善しました。装着中や明示的なプラグイン参照は維持します。
- 装備タイプ情報が欠ける一部の盾について、共通条件で武器セット登録・切替へ対応しました。
- フォロワーON/OFFと自動着替え登録人数の表示を整理し、登録名が消える問題を修正しました。
- 着替え編集の外部翻訳対象漏れを修正。最新の翻訳テンプレートと翻訳手順を同梱しました。
- 詳細ログへカメラ所有者・マウス入力・フォーカスの診断を追加。Galleryを開く前にSKSE Menu Framework側から有効化できます。通常はOFFで、再起動するとOFFへ戻ります。

- Added model-image equipment browsing to the outfit editor, with text/image switching, adjustable columns, image size and name display, plus worn checkmarks and lock icons.
- Added thumbnail caching and nearby preloading to improve revisiting scrolled items. Image statistics are available in the display-settings popup.
- Added equipment-name search, including all-plugin search, ASCII case-insensitive matching and comma-separated search terms.
- Added follower outfit editing: preview on the selected follower, confirm equipment or transmog, and register photos. Cancelling restores the opening state.
- Save automatic-outfit assignments for up to 256 followers and recover them in a new save. At most two followers can be ON; OFF retains assignments. The registered-follower list provides ON/OFF controls and saved-settings deletion. Disabled followers do not run automatic outfit evaluation.
- Improved gamepad navigation. Toggling Model images moves focus directly into the equipment list. Press A to enter the equipment list; hold A for 0.6 seconds to equip and toggle a lock. R1 opens/closes the equipment panel and returns to its opening item. B also closes the panel and clears its display checkbox.
- Explicitly removed opening equipment no longer returns automatically during the editing session. Reset, Undo/Redo and explicitly enabling the original item remain available.
- Improved scrolling, thumbnail layout stability, model-preview backgrounds/borders, and direct gamepad navigation in Favorite plugins; removed duplicate plugin-name tooltips.
- Reduced unrelated 3BBB SMP helper candidates in Same outfit sources while retaining equipped items and direct plugin browsing.
- Added common handling for certain equipped shields with missing equip-type metadata, allowing weapon-set registration and switching when unambiguous.
- Clarified follower targeting and registered-follower counts, and fixed lost names in the automatic-outfit registration list.
- Fixed missing outfit-editor strings in the external translation surface and included the current translation template and instructions.
- Expanded optional detailed logging with camera ownership, input and focus diagnostics. Enable it from SKSE Menu Framework before opening Gallery if needed. It defaults to OFF and turns OFF after restarting Skyrim.


## 2.5.0 — 2026-12-06

- 撮影照明を追加。カメラプリセット右の電球ボタンから開き、「機能ON」「メインライト」「フェイスライト」を個別に切り替えられます。メインライトの8方向・色・強さ・位置、フェイスライトの色・強さ・範囲・高さを調整できます。
- フェイスライト設定はドラッグで移動できる小窓に表示。照明パネルを閉じても点灯を維持し、ギャラリー終了・ロード時には消灯します。プレイヤー／フォロワーと停止中の調整に対応。Screenshot Lighting Assistantの別途導入は不要です。
- 通常着替えの再クリック解除後に、Outfit Galleryが生成した対象品の回収が実行されない場合がある問題を修正。元から所持していた装備の保護は維持します。
- SmoothCam併用環境の一部でギャラリーを開けない場合に、連携APIの再取得を試みるよう改善しました。
- メインギャラリーの衣装名検索で、英字ASCIIの大文字・小文字を区別しないようにしました。
- 配布ZIPの説明書・変更履歴・ライセンスをDocs/OutfitGallery/へ整理しました。
- 付呪装備の保存失敗時に、対象装備と失敗理由を記録する診断を追加。付呪の対応範囲や制限を変更する修正ではありません。

- Added photo lighting, opened with the bulb button beside the camera presets. Lighting enabled, Main light and Face light have independent controls. Adjust the main light's eight directions, colour, strength and position, and the face light's colour, strength, range and height.
- Face-light settings use a movable window. Closing the lighting panel keeps the lights on; closing Gallery or loading a save turns them off. Supports the player, followers and adjustments while paused. No separate Screenshot Lighting Assistant installation is required.
- Fixed a case where generated-item cleanup did not run after clicking a normal outfit again to remove it. Pre-owned equipment remains protected.
- Improved recovery when the SmoothCam integration API was unavailable and Gallery could not open in some setups.
- Main Gallery outfit-name search now ignores English ASCII letter case.
- Moved runtime documentation, changelogs and licence notices to Docs/OutfitGallery/.
- Added item and failure-reason diagnostics when saving an enchantment fails. This does not change enchantment support or its validation limits.


## 2.4.0 — 2026-12-04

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

## Previous release history

- 同じ片手剣・短剣などを左右に登録した二刀流セットの復元を改善しました。登録した2本を特定できない場合、不足装備の追加がONなら左右とも別個体の武器を生成し、左右それぞれの保存した強化値を再現します（保存強化の再現設定に従います）。通常入手した私物を生成品として扱わず、生成した個体を識別して回収します。
- Improved recovery of same-base dual-wield sets, including swords and daggers. If the registered pair cannot be identified and missing-equipment generation is enabled, two distinct new instances are generated. Each hand uses its saved smithing value under the existing reproduction option. Existing possessions are not claimed as generated items; verified generated instances are reclaimed individually.

- メインの「登録キー設定」と自動着替えのキー設定を、現在のキー・変更・サブキーを見分けやすいコンパクトな並びへ整理しました。詳細説明は［？］から確認できます。従来のShift／Ctrl／Altとの組み合わせも引き継ぎ、再登録は不要です。
- Streamlined Gallery Capture keys and automatic-outfit shortcut settings with current-key buttons, separate optional subkeys and [?] help. Existing Shift/Ctrl/Alt combinations are preserved without rebinding.

- ランチャー設定の機能説明を短くし、詳しい操作を［？］へまとめました。作成済みの武器タブを表示し、クリック／LB・RB（L・R）で左の写真一覧を絞り込めます。右のランチャーページ・配置は独立しています。
- 召喚武器を装備中に、ランチャーから別の武器・魔法へ切り替えられない問題を修正しました。発動済み召喚武器そのものの新規登録は対象外で、元の魔法を唱える前に登録します。
- Launcher settings now show a concise overview and a [?] help popup. Existing weapon-category tabs filter the left catalog by click or LB/RB (L/R), independently of the right launcher page and placed photos.
- Fixed switching away from a held bound weapon through weapon-set selection or the launcher. Registration of a temporary summoned weapon remains unsupported; register its original spell before casting.

## 2.3.3 — 2026-11-30


- Weapon sets now record left/right hand spells. Register weapon set excludes shouts/powers; the adjacent Register weapons + shout button includes the selected voice ability explicitly.
- Unlearned or unavailable spells/shouts/powers are skipped while usable parts apply. One notification lists skipped names. If nothing is usable, current equipment is retained.
- Added Unequip spells outside the weapon set and fixed hand-specific clearing when switching from two spells to a one-handed weapon. This shared manual-selection setting is in Launcher options.
- Added launcher pages with create, rename, delete and last-page memory. Multiple pages show a heading and arrows; gamepad LB/RB cycles pages. One page keeps the simple in-game appearance.
- Added keyboard/gamepad subkeys for Gallery activation, automatic-outfit toggling and Launcher activation. A button can serve as a standalone hold and as a combination prefix.
- Optional spell/voice badges use standard user-installed SVG and PNG Icon Injector assets in the gallery, organizer and launcher. Artwork is not bundled. All other features remain usable without that optional mod.
- Added automatic random outfits from normal gallery tabs, for both normal equipment and transmog. Assign a dice card to a condition; random assignments apply clothing only and exclude linked weapon sets.
- Added random headgear inclusion to random try-on. Fill empty slots, Mix colors, Randomize head equipment and Include weapons preferences persist across restarts.
- Improved registered-ammo, spell and voice names in popups, subkey layout/labels, and background-opacity handling. Bound-weapon guidance now explains registering before casting.
- B closes an expanded outfit group before closing Gallery, including shared hold/subkey bindings and delayed duplicate input. A behavior is unchanged.



## 2.3.2 — 2026-11-28

- Added a photo-based Weapon Launcher for registered weapon sets. Game time pauses while it is open, including during combat.
- Choose Launcher from the Weapons tab to add and arrange photos. Right-click a placed photo, or drag it back to the left list, to remove its launcher registration.
- Independent settings cover keyboard/gamepad activation, gamepad hold duration, close after selection, Normal/Portrait layout, columns, background opacity, window position/size and weapon-name popups.
- Added a launcher-specific option for adding missing weapons and shields, independent of the normal gallery setting.
- Added separate ammunition top-up options for the normal gallery and launcher. Both default OFF. Registered arrows/bolts are topped up to 20 carried, adding only the deficit. Added ammunition stays in inventory and is not reclaimed.
- Start / Menu now cycles through weapon tabs in display order.
- Moved the main missing-equipment and ammunition settings directly below Capture keys and improved help text and Japanese localization.
- Fixed generated weapon identity failures caused by reuse of reserved IDs. Detailed identity diagnostics now follow the detailed logging setting.



## 2.3.1 — 2026-11-27

- Fix weapon/shield set switching from the Weapons tab during combat, including unequipping by selecting the same equipped set again.
- Fix linked weapon changes and restoration of original weapons during combat when manually selecting a full outfit in the normal gallery. Restoration follows the existing setting.
- Drag photos onto the Trash button or Trash tab in the organizer to move them to Trash. Multiple selection is supported. Save and close commits the changes; Cancel discards them. This does not permanently delete photos.

Weapon changes can be skipped during attacks, stagger or drawing/sheathing. Select again once equipment is stable. Combat restrictions for weapon registration and random try-on are unchanged.



## 2.3.0 r3 — 2026-11-25

- Fix assignment order for newly captured outfits/weapons to match the main gallery.
- Match the linked-weapon marker's background to variation-count badges for visibility.
- Retain the user-confirmed ordering and badge trials without further functional changes.


## 2.3.0 r2 — 2026-11-25

- Move assignment display-mode buttons to the upper right of each pane.
- Add optional automatic source-plugin candidate sorting alongside Find outfits.
- Retain the user-confirmed UI trial functionality with release-only labels/docs.


## 2.3.0 — 2026-11-25

See RELEASE-NOTES.md for the full Japanese/English update notes.

- Photo-based weapons/shields, outfit assignment and original-weapon restoration.
- Weapon/shield smithing reproduction for newly generated missing items, duplicate identity and cleanup improvements.
- Independent assignment pane display controls, custom weapon tabs and organizer tab editing/ordering.
- Weapons-present filtering/restricted random draws, mixed color variants and bathing integration.
- Keep transmog during normal outfit changes, tail/missing-item UI fixes and bounded performance work.
- Retain the final user-confirmed trial behavior; release-only version/documentation changes.

Earlier releases remain documented in the previous release archives. The source archive additionally retains the development notes under development-history. Trial instructions in that history are not current release instructions.
