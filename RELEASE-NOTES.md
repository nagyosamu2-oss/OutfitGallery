# Outfit Gallery 2.6.0 — 2026-12-08

## 2.5.0からの更新内容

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

## Changes since 2.5.0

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

## 更新 / Updating

Skyrim終了後に更新し、既存のINI・写真・衣装・設定・FollowerAutoAssignments.json・Translation.jsonを保持してください。旧版や検証版のDLLより本版を優先してください。ニューゲームや衣装再登録は不要です。

Exit Skyrim before updating. Preserve your INI, photos, presets, settings, FollowerAutoAssignments.json and Translation.json. Give this DLL priority over older/trial builds. No new game or outfit re-registration is required.

## カメラMODとの併用

**Improved Alternate Conversation Camera：** MCMのSmoothCam互換モードが有効だと、会話後にGalleryを開けなくなる場合があります（エラー4）。**IACC側のSmoothCam互換モードをOFFにして、Skyrimを再起動**してください。発生後にOFFにするだけでは制御が解放されない場合があります。IACC本体・SmoothCamのアンインストールは不要です。

**FreeFlyCam：** 一部環境でGalleryのカメラ操作と競合し、マウス移動で画面が揺れる・メニューを操作しにくい報告があります。FreeFlyCamを一時無効にして再起動し比較してください。1件の環境で解消確認済みで、全環境の競合を断定するものではありません。F8のメイン画面はImGuiのため、Skyrim Souls REへ追加する専用のネイティブメニュー名はありません。

## 詳細ログ

Galleryのオプション、または **SKSE Menu Framework → Outfit Gallery → Photo presets** から詳細ログをONにできます。症状を再現し、再起動前に同じ回のOutfitGallery.log・skse64.log、SmoothCam使用中ならSmoothCam.logを保存してください。ログ場所ボタンも利用できます。診断は原因調査用で、自動修復機能ではありません。入力した文章そのものは記録しません。

## Camera compatibility

**Improved Alternate Conversation Camera:** With its SmoothCam compatibility mode enabled, Gallery may stop opening after a conversation (error 4). Disable **SmoothCam compatibility mode in IACC’s MCM**, then **restart Skyrim**. Turning it off after the issue occurs may not release the camera until restarting. Both IACC and SmoothCam can remain installed.

**FreeFlyCam:** In some setups, FreeFlyCam camera input can conflict with Gallery and cause shaking or prevent mouse interaction. Temporarily disable FreeFlyCam and restart Skyrim to compare. This was confirmed in one reported setup; it does not establish a conflict with every camera mod. Gallery’s F8 screen is an ImGui window, with no dedicated native Skyrim menu name for a `bOutfitGallery` whitelist entry.

## Detailed diagnostic logs

Enable **Record detailed diagnostic log** in Gallery’s Options or **SKSE Menu Framework → Outfit Gallery → Photo presets**. Reproduce the issue, then preserve the full **OutfitGallery.log** and **skse64.log** from the same run before restarting; include SmoothCam.log when installed. The Show log location button is beside the option. Logging samples camera/input state; it does not automatically fix or identify every conflict. Individual typed text is not recorded.
