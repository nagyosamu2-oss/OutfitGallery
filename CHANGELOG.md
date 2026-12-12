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


# Outfit Gallery 2.6.4 — 2026-12-11

## 日本語

- 撮影背景に「石壁」を追加。ホワイトランの城壁と石畳を組み合わせ、鎧などに合う背景として使用できます。床は個別に表示を切り替えられます。
- 既存のグレー・黒・白・ピンクに加え、カラーピッカー／RGB入力による背景色のカスタムに対応しました。背景の壁と床を同じ色にできます。
- 「フェイスライト」の右に独立した「背景ライト」を追加。背景オブジェクトを表示せず、ゲーム中の壁などを照らす用途にも使用できます。
- 背景ライトは移動できる小窓で、強さ（最大6.0）・広がり・左右・高さを調整できます。「白・暖色・青・カスタム」、下から／中央を照らす2つのプリセットとリセットを用意しました。カスタム編集は現在のライト色を引き継ぎます。
- 小窓の余白を詰め、背景ライトの入口を照明の列へ整理しました。Gallery終了・ロードや対象変更時には一時的な背景・ライトを撤去します。
- 2.6.3のCinematic DoF Standaloneとの任意連携を維持。プレビュー中の選択人物を公開し、Gallery終了時に一時対象を解除します。連携はCinematic DoF Standalone 1.0.16で導入されました。DoF本体はGalleryの必須条件ではありません。

背景と背景ライトの数値・カスタム色はゲーム起動中に保持し、ゲーム再起動後は既定値へ戻ります。Galleryを開き直す時は両方OFFから開始します。背景のON/OFFはライトのON/OFFに影響しません。

## English

- Added a stone-wall backdrop with Whiterun cobblestone flooring, suitable for armour and Skyrim-themed portraits. The floor can be toggled separately.
- Added custom backdrop colours using a colour picker and RGB input, alongside Grey, Black, White and Pink. The studio wall and floor share the chosen colour.
- Added an independent Backdrop light beside Face light. It also works without a backdrop object, allowing existing walls and scenery to be lit.
- The movable non-modal window provides strength (up to 6.0), spread, horizontal position and height; White, Warm, Blue and Custom colours; two lighting presets and Reset. Custom starts from the current light colour.
- Reduced unused window space and grouped the launcher with the other lighting controls. Temporary backgrounds and lights are removed on Gallery exit, load or target/scene changes.
- Preserved 2.6.3's optional Cinematic DoF Standalone integration: publish the selected preview actor and clear the temporary target on close. This integration was introduced with Cinematic DoF Standalone 1.0.16. DoF is not required to use Gallery.

Backdrop/light values and custom colours are retained during the game process, not across game restarts. New Gallery sessions begin with both OFF. Their ON/OFF switches are independent.

## 更新 / Installation

Skyrimを終了して更新してください。通常の配布ZIPは一式、Update ZIPは個人用INIを上書きしないよう既定INIを省いた更新用です。写真・装備・個人設定を削除する必要はありません。試作版を使っていた場合は、そのDLLが正式版を上書きしないよう優先順位を確認してください。

Exit Skyrim before updating. The main ZIP is a complete installation; the Update ZIP omits the default INI to preserve custom configuration. Existing photos, outfits and personal settings are retained. Ensure older trial DLLs do not override this version.

## 素材 / Assets

石壁・石畳はゲーム内素材を参照し、BethesdaのNIF・DDSの複製は同梱していません。石畳用の平面と単色背景は独自モデルです。テクスチャ置換・環境光・描画設定によって見え方は変わります。

The stone wall and cobblestone textures are referenced from the installed game; Bethesda meshes/textures are not redistributed. The floor plane and studio backdrops are original assets. Replacers and rendering/lighting settings affect appearance.

## 検証 / Validation

実機確認済みstonefloor-test1が基準です。公開版の製品コードはmain.cppの版表記のみ変更。104件の選択自動テスト、DoF公開API・DLL情報・素材とソースの一致・配布ZIPを検証します。正式版ラベルで再ビルドしたDLL自体は実機未起動です。全対応ランタイムや環境での網羅的検証は行っていません。

Based on the user-confirmed stonefloor-test1. Production code differs only in main.cpp version labels. Validation covers 104 selected tests, the DoF export and DLL metadata, source/asset parity and archives. The rebuilt public-labelled DLL has not been independently launched in-game; all supported runtimes/modlists are not exhaustively tested.


# Outfit Gallery 2.6.3 — 2026-12-11

## 日本語

- Cinematic DoF Standalone 1.0.16との任意連携を追加しました。プレビュー中に選択人物をDoFへ伝え、フォロワーやプレイヤーにピントを追従させます。一人称・三人称からの開始時に、通常のプレイヤー追従が原因でプレビュー対象からピントが外れる問題に対応します。
- Gallery終了時に一時対象を解除し、Cinematic DoFの元の設定へ戻します。コンソール操作や追加設定は不要です。
- Cinematic DoFは必須ではありません。未導入・従来版との組み合わせでは従来どおり動作します。装備・写真・INI・DoFのプリセット設定は変更しません。

両MODの連携にはCinematic DoF Standalone 1.0.16が必要です。各MODの旧試験オーバーレイを無効にしてください。UpdateはINIを同梱しません。Fullは新規導入用です。2.6.2公開版を基準にしておりStonewall試験版の変更は含みません。

## English

- Added optional integration with Cinematic DoF Standalone 1.0.16. Publishes the selected preview actor so DoF can follow the player or follower while the Gallery is open, avoiding focus on the usual player target instead of the preview subject.
- Clears the temporary target on close so Cinematic DoF returns to its normal settings. No console selection or extra setup is needed.
- Cinematic DoF remains optional. Without a compatible version, Gallery behaves as before. Equipment, photos, INI settings and DoF presets are unchanged.

Update both mods to use the integration and disable older trial overlays. Update omits the INI; Full is for new installations. Based on public 2.6.2; Stonewall trial changes are not included.

## 検証 / Validation

MSVC/CMake release build; versioned export checked. Optional DLL API tests cover missing provider, target changes, close/reopen and repeated close. User confirmed improved preview focus with the integration trial. Full in-game regression coverage across all supported runtimes is not claimed.


# Outfit Gallery 2.6.2 — 2026-12-11

## 2.6.1からの更新内容

- 撮影エフェクトを追加しました。キラキラ・花びら・星・星2・落ち葉・白い羽・黒い羽・雪の結晶の8種類を選べます。
- 「ゆっくり舞う」「上から舞い落ちる」「風に流れる」「吹き上がる」「対象の周囲を旋回」の動きプリセットと、詳細調整に対応します。雪の「ゆっくり舞う」は低速で下へ舞う設定です。
- 密度・粒の大きさ・広がる範囲・不透明度・明るさ・上下位置、速度・流れ・浮遊感・ゆらぎ・ランダム感・表示時間・旋回方向を調整できます。
- 粒サイズの初期値は1.30倍。「撮影エフェクトを使用」の右に「初期値に戻す」を用意しました。種類とON/OFFを維持して共通設定と選択中の動きプリセットを戻し、カスタムは「ゆっくり舞う」に戻します。
- エフェクトの設定窓は暗い半透明で、開いたまま窓外の操作も可能です。起動ボタンは撮影照明→撮影背景の色ボタン列の右側にあります。
- 保存写真へエフェクトを写せます。Gallery終了・ロード時に撤去し、新しいGalleryセッションではOFFで始まります。調整値はゲーム起動中のみ保持します。

## Changes since 2.6.1

- Added eight photo effects: Sparkles, Petals, Stars, Pop Stars, Autumn leaves, White feathers, Black feathers and Snow crystals.
- Includes Gentle drift, Falling, Wind drift, Updraft and Orbit subject motion presets, plus custom motion controls. Gentle snow uses a slow downward drift.
- Adjust density, particle size/spread/opacity/brightness/height, speed, vertical/horizontal drift, floatiness, sway, randomness, lifetime and orbit direction.
- Default particle size is 1.30x. Reset effect settings beside Enable photo effects preserves the effect type and ON/OFF, resets common controls and reapplies the selected motion preset. Custom returns to Gentle drift.
- The dark translucent, non-modal settings window is opened from Photo lighting → Studio backdrop, at the right of the colour buttons. The backdrop itself can remain OFF.
- Effects are included in saved photos. They are removed on Gallery exit/load and start OFF in each new Gallery session. Adjustments are kept only for the current game process.

## 導入・更新 / Updating

Skyrimを終了し、ZIP全体を更新してください。専用エフェクトのNIF・テクスチャも必要です。既存の衣装、写真、INI、設定、Library.json、FollowerAutoAssignments.json、Translation.jsonなどは保持してください。MO2ではOverwrite・出力MOD・旧MOD内の保存データもご確認ください。ニューゲームや衣装の再登録は不要です。

Exit Skyrim and update the full ZIP, including effect meshes and textures. Keep existing outfits, photos, INI, settings, library, follower assignments and translations, including data in MO2 Overwrite/output mods or older mod folders. No new game or outfit re-registration is needed.

## 操作と補足 / Usage notes

電球→撮影背景を展開→「撮影エフェクト」→「撮影エフェクトを使用」。エフェクトは背景がOFFでも使用できます。窓のXは設定窓だけを閉じます。エフェクトを止めるには使用チェックをOFFにするかGalleryを閉じます。

種類・旋回・表示時間を変えた直後など、粒の出現を待つ必要があります。一時停止中に新しい粒が出ない場合は解除してから撮影してください。待機中の案内を表示します。

Bulb → expand Studio backdrop → Photo effects → Enable photo effects. Effects do not require the backdrop to be ON. The window X closes only its controls; disable the checkbox or close Gallery to stop the effect. After changing effect type, orbit or lifetime, particles may need time to appear. Resume a paused scene before capture if prompted.

Screenshot Lighting Assistant本体は不要です。素材はGallery専用パスで同梱しています。既存の4色背景・照明・着替え編集などは引き継ぎます。素材とコードの出典・ライセンスはTHIRD_PARTY.md、LICENSESと対応ソースをご覧ください。

Screenshot Lighting Assistant is not required. Assets use Gallery-specific paths. Existing backdrop, lighting and outfit features are retained. Credits, licences and matching source details are in THIRD_PARTY.md and LICENSES.


---

# Outfit Gallery 2.6.1 — 2026-12-10

## 2.6.0からの更新内容

- 撮影照明パネルへ、人物の背後に置く4色の撮影背景を追加しました。グレー・黒・白・ピンクから選択でき、床の表示、大きさ、背後の距離、左右、床の高さを調整できます。
- 背景の壁と床は曲面でつながる自作モデルです。背景ON/OFF、Gallery終了や対象・セル変更で撤去します。新しくGalleryを開いたときはOFFです。
- 撮影照明パネルを整理。円形図を小さくし、フェイスライト切替時も強さ・色の位置を固定しました。微調整の説明を右側へ移し、背景の説明は表示チェックのツールチップへまとめました。
- 撮影照明の見出しに帯と閉じるXを追加。背景の設定欄は初期状態で展開します。照明パネルだけを閉じた場合、照明と背景は維持します。
- 照明パネル内で写真を保存した後も、着替え編集と同じ一時画像を約2.5秒表示します。
- 着替え編集の「モデル画像」ON/OFFを保存し、ゲーム再起動後も維持します。着替え編集中は上部ボタンを選択色で表示します。
- 未設定時のモデル画像列数を6列に変更しました。保存済みの列数は維持し、装備名の初期値は従来どおり2行です。

## Changes since 2.6.0

- Added a temporary studio backdrop and floor in Grey, Black, White and Pink. Adjust size, distance behind the subject, horizontal placement and floor height; the flat floor can be hidden separately.
- Original curved wall/floor model, using ordinary game lighting and depth. The backdrop is removed when switched off, when Gallery closes or when the target/scene changes. Each new Gallery session starts with it OFF.
- Compacted the photo-lighting panel: smaller direction ring, stable strength/colour positions when toggling face light, position-pad instructions beside the controls, and backdrop help in the checkbox tooltip.
- Added a header band and X close button. Backdrop controls default expanded. Closing only the lighting panel keeps lights and backdrop active.
- Saves from the lighting panel now show the existing brief captured-photo feedback for about 2.5 seconds.
- Remember the outfit editor's Model images ON/OFF preference across game restarts. Highlight the top Edit outfit button while the editor is open.
- New/unset model-image preferences default to six columns. Existing saved columns are retained; names still default to two lines.

## 更新 / Updating

Skyrimを終了してZIP全体を更新してください。背景のNIFとテクスチャも必要です。既存の衣装、写真、INI、StudioSettings.json、Library.json、FollowerAutoAssignments.json、Translation.jsonなどは保持してください。MO2ではOverwriteや出力MOD、旧MOD内の保存データもご確認ください。ニューゲームや衣装の再登録は不要です。

Exit Skyrim and update the entire ZIP, including backdrop meshes and textures. Keep existing outfits, photos, INI, settings, library, follower assignments and translations. With MO2, preserve user data in Overwrite/output mods or an older mod folder. No new game or outfit re-registration is needed.

## 撮影背景 / Studio backdrop

電球ボタン→撮影照明→撮影背景→「撮影背景を表示」。色や明るさは環境光・天候・露出・描画MODで変わります。壁や元の地面に隠れる場合は配置を調整してください。床に当たり判定はありません。背景の配置・色はセーブやファイルへ保存しません。

Bulb button → Photo lighting → Studio backdrop → Show backdrop. Colours depend on lighting, weather, exposure and rendering mods. Existing walls/ground can occlude it; adjust placement as needed. The floor has no collision. Backdrop placement/colour are session-only.

既存のカメラ互換性・対応ランタイム・操作の詳細はREADMEとCOMPATIBILITY.mdをご参照ください。
See README and COMPATIBILITY.md for existing camera compatibility notes, accepted runtimes and controls.


---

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
