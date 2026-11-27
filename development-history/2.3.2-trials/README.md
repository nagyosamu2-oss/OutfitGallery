# Outfit Gallery 2.3.2-weapon-identity-test2

内部バージョン2.3.2.12。ゲーム内確認済みの識別番号衝突修正を維持し、識別確認の途中経過ログを既存の詳細ログ設定へ移しました。失敗通知と通常の結果記録は維持します。TEST-IDENTITY2.ja.mdを参照してください。以下は前試験版の説明です。

# Outfit Gallery 2.3.2-weapon-identity-test1

内部バージョン2.3.2.11。生成武器に予約済み識別番号が再利用される問題への修正試験版。未強化の武器・盾も、既存の生成処理で識別番号を事前確保します。ゲーム内確認は未実施です。TEST-IDENTITY1.ja.mdを参照してください。以下は前試験版の説明です。

# Outfit Gallery 2.3.2-launcher-test9

内部バージョン2.3.2.10。武器生成の識別失敗を調べる診断版です。問題の解消を確認した版ではありません。通常・ランチャー共通の失敗理由ログと日本語通知を追加し、保護条件は維持しています。TEST-LAUNCHER9.ja.mdを参照してください。以下は前試験版の説明です。

# Outfit Gallery 2.3.2-launcher-test8

内部バージョン2.3.2.9。メインの不足装備・弾薬設定を登録キー設定直下へ移動。弾薬説明が別の説明に上書きされる問題を修正しました。補充や回収の動作変更はありません。以下は前試験版の説明です。

# Outfit Gallery 2.3.2-launcher-test7

内部バージョン2.3.2.8。通常・ランチャー両方の弾薬補充設定に、追加した弾薬は回収されず持ち物に残る旨のポップアップを追加。弾薬補充や回収の動作変更はありません。以下は前試験版の説明です。

# Outfit Gallery 2.3.2-launcher-test6

Metadata 2.3.2.7. Drag placed launcher photos back to the left catalog to remove their registration. Start cycles weapon tabs in display order. Includes the confirmed independent ammunition settings. See TEST-LAUNCHER6.ja.md. Previous trial notes follow.

# Outfit Gallery 2.3.2-ammo-test1

Metadata 2.3.2.6. Independent ammunition top-up preferences, both OFF by default. Registered arrows/bolts are topped up to 20 carried, adding only the deficit. See TEST-AMMO1.ja.md and BUILD-CHECKS-AMMO1.txt. The prior launcher-test5 notes follow.

# Outfit Gallery 2.3.2-launcher-test5

DLL識別2.3.2.5。ユーザー動作確認済みの試作4を基に、ランチャー専用の不足装備追加設定と、日本語表示漏れを修正しました。

## ランチャー専用の不足装備追加

「ランチャー」→折り畳みの「設定」に「不足装備の追加（ランチャー専用）」を追加しました。

- 初期オン。今までのランチャーと同じく、既存の生成条件に従って不足する登録武器・盾を追加します。
- オフなら不足品を生成しません。所持品だけでセットを適用できない場合は、変更を見送って通知します。
- 通常のギャラリーの「不足している装備を追加して復元」とは独立しています。片方を変更しても、もう片方の設定は変わりません。
- 設定は `WeaponLauncher.json` に保存します。旧設定に項目がない場合はオンで引き継ぎます。
- 矢は従来どおり所持品から使用します。個体識別・鍛冶強化の再現・生成品の保護など、既存の条件は変更していません。

## 日本語表示

武器タブ等で表示される
`Weapon is unavailable, ambiguous or generation is blocked: 武器名`
を、日本語設定では
`武器を使用できません（未所持・個体不明・追加不可）：武器名`
と表示します。武器名そのものは変更しません。英語設定・外部翻訳・未翻訳時のフォールバックも維持します。

## 確認事項

1. 通常の追加設定オフ、ランチャー専用オンで、不足武器をランチャーから追加できること。
2. 通常の追加設定オン、ランチャー専用オフで、ランチャーが不足品を追加しないこと。
3. ランチャー専用設定が再起動後も残ること。
4. 通常の追加設定をオフにして未所持武器を武器タブから選択すると、日本語の注意文と元の武器名が表示されること。

武器名ポップアップ、マウスの枠追従、クリック、長押し入力、時間停止・復帰は試作4から変更していません。
今回の新しい設定と表示は、ゲーム内ではこれから確認する段階です。公開用2.3.1と以前の試作配布物はそのまま保管しています。

---
# Outfit Gallery 2.3.2-launcher-test4

DLL識別2.3.2.4。試作3を基に、武器名表示とマウスの選択枠を調整しました。

- ポップアップは右手の武器名、左手の武器・盾名の順で、名前だけを改行して表示します。セットタイトル、「右手・左手」の見出し、空き手の「なし」は表示しません。
- 折り畳みの「設定」に「武器名ポップアップを表示」を追加。初期オンで、マウス・パッド共通です。オフなら両方の武器名ポップアップを出しません。
- マウスを重ねた写真へ、選択枠をそのフレームから移します。重ねるだけでは装備を変えません。クリックした時だけ選択します。
- パッド操作へ戻ると、これまでどおりパッドの選択写真を枠で示します。

設定はそのまま引き継ぎ、新項目が旧設定にない場合はオンになります。変更したオン／オフは再起動後も保存されます。
入力の長押し・短押し、時間停止、枠外クリックで閉じる動作、武器適用処理は試作3から変更していません。

確認事項:
1. マウスとパッド両方で、名前だけが右手→左手の順に表示されること。片手だけなら1行になること。
2. 「武器名ポップアップを表示」をオフにすると両入力で出なくなり、再起動後も設定が残ること。
3. マウスを別の写真へ動かすと、左上に残らず枠が追従すること。ホバーだけでは武器が変わらないこと。
4. マウスとパッドの切替、クリック選択、Bで閉じる、時間停止からの復帰も従来どおり動くこと。

今回のゲーム内変更はこれから確認する段階です。公開用2.3.1と以前の試作配布物はそのまま保管しています。

---
# Outfit Gallery 2.3.2-launcher-test3

DLL識別2.3.2.3。試作2を基に、入力とゲーム中の見た目・内容表示を調整しました。
設定JSONはそのまま引き継げます。ゲーム内の新しい動作はこれから確認する段階です。

## 今回の変更

- ゲーム中のマウスクリック・ホイールをUIへ渡すよう修正。これまでは、UIへ変換される前にこちらのコールバックが取り除いていました。ゲームへの入力遮断は既存SMFウインドウ側が担当します。
- ランチャーが閉じている間、起動ボタンの長押し成立前の入力は通常処理へ通します。短押しの押す・離すを遮りません。長押しが成立した時点と起動直後のリリースだけを取得します。
- ゲーム中のランチャーはタイトルバー・×をなくし、枠だけに変更。枠外の左クリックでも閉じます。A＝決定、B＝閉じるは維持しています。
- マウスオーバーで、セット名に加え「右手：武器名」「左手：武器・盾名」を縦表示。未登録の手は「なし」と表示します。
- パッド操作中は選択写真の下に同じ内容を表示します。下に収まらない場合は上へ出します。マウスを動かすとマウスオーバー表示へ切り替わります。

設定画面の右プレビューには、位置調整でつかめるタイトルバーを残しています。ゲーム中に表示するランチャーにはタイトルバーは出ません。
長押し0秒は即時の起動操作です。通常のB短押しと分けたい場合は、0秒より長く設定してください。

## 確認してほしいこと

1. ランチャーを閉じた状態で、B短押しのゲーム・他MODの通常操作が使えること。
2. B長押しで起動し、指を離しただけで閉じないこと。A決定・B終了も従来どおり使えること。
3. マウスで写真をクリックして切り替えられること。枠外クリックで閉じ、ゲーム時間・操作が戻ること。
4. タイトルバーと×が出ず、写真と枠だけの表示になること。
5. マウスとパッドそれぞれで右手・左手の内容が読めること。パッドの表示が写真に追従すること。
6. 設定画面の登録・並べ替え・左一覧サイズ・折り畳み、時間停止・復帰が従来どおり動くこと。

長押し成立前に通常処理へ渡った入力を、後から取り消したり再送したりする処理は追加していません。他MODとの実際の長押し競合はゲーム側で確認してください。
写真・衣装ファイルや既存の武器適用・生成・回収・個体識別処理は変更していません。

---
# Outfit Gallery 2.3.2-launcher-test2

DLL識別2.3.2.2。試作1での「動作軽快・今のところ不具合なし」の確認を基に、設定・登録操作を調整しました。
公開用2.3.1と試作1の配布物は保管しています。この版のゲーム内確認はこれからです。

## 今回の変更

- 右側の専用ドロップ枠を外しました。右ウインドウの写真の間や空白にもドロップできます。既存の写真上ならその位置へ挿入、空白なら末尾へ追加します。
- 写真は最大128件で、4件制限はありません。実際の編集画面を使うテストで、5件目から10件目の空白へのドラッグ追加を確認しています。
- 左の「左一覧の列数（写真サイズ）」で左写真だけの大きさを調整できます。初期5列、2～10列。右ランチャーの列数とは独立しています。
- 「設定」をクリックして設定項目を折り畳めます。左一覧の列数と折り畳み状態も保存します。
- A・B・十字キーの起動ボタン登録を許可しました。試作1ではUI操作用として固定予約しており、重複と無関係に「設定値が不正」としていました。
- 常時有効なギャラリー起動・自動切替キーとの重複だけを拒否します。ギャラリーを開いている間だけ使う撮影登録キーは、ランチャー起動にも再利用できます。

## パッド操作

起動にA・B・十字キーを使い、長押し時間を0秒より長く設定した場合:

- 長押し: ランチャーを開く／閉じる。
- 開いた後の短押し: Aは決定、Bは閉じる、十字キーは移動。
- 起動直後に指を離す操作は、決定や終了として扱いません。

長押し0秒なら割り当てたボタンは即時の起動／終了操作になります。そのボタンと同じ決定・移動操作が必要な場合は、長押し時間を設定するかマウス・キーボードを併用してください。
キーボードのEnter・Esc・矢印は引き続き操作用です。他MODやゲーム本体の全キーマップを自動判定する機能はないため、実際に未使用のボタンを選んでください。

## 確認してほしいこと

1. 写真を5件以上、右の空白や写真の間へドラッグして登録できること。クリック追加・並べ替え・右クリック解除も確認。
2. 左一覧の列数だけを変えた時、右のサイズ設定が変わらないこと。「設定」を畳んで一覧を広く使えること。
3. A・B・十字キーを起動へ割り当てられること。長押し起動→指を離すだけで勝手に選択や終了をしないこと。
4. 開いた後の短押し操作、時間停止と終了時の再開が従来どおり動くこと。
5. 再起動後も写真・キー・左右の列数・折り畳み状態が残ること。

試作1の `WeaponLauncher.json` はそのまま読めます。リセットは不要です。
試作1へ戻す場合、A/B/十字キーは旧版で未対応のため、先に旧版対応ボタンへ戻すか設定JSONを退避してください。

---
# Outfit Gallery 2.3.2-launcher-test1

DLL識別: 2.3.2.1。公開2.3.1から分けた、武器専用ランチャーの最初の試作です。
実際のゲーム内の入力・時間停止・表示はこれから確認する段階です。

## 設定と使用

1. 通常のギャラリーを開き、「武器」→「衣装に割り当て」の右の「ランチャー」を押します。
2. 左の写真を右へドラッグ、またはクリックして追加します。右側の写真はドラッグで並べ替え、右クリックから登録解除できます。解除はランチャーの登録だけです。
3. 専用の起動キーを設定します。初期状態ではキーボード・パッドとも未割り当てです。既存のOutfit Galleryの設定と重なるキーは拒否します。他MODやゲーム側では未使用のキーを選んでください。
4. 「通常／縦長」「列数」「背景の不透明度」「武器選択後に閉じる」を設定。右ウインドウをマウスで移動・サイズ変更すると、その位置と大きさも保存します。
5. パッドの長押し時間は初期0.8秒、0秒なら短押し起動です。A/B/十字キーと、キーボードのEnter/Esc/矢印は選択操作用のため起動キーに使えません。
6. 「戻る」で設定を終えて、ギャラリーを閉じます。設定したキーでランチャーを呼び出します。
7. ランチャー中は時間停止。マウスでクリック、または十字キー／矢印で選びA／Enterで決定。B／Esc／右上の×／起動キーで閉じます。

「武器選択後に閉じる」は初期オン。オフなら選択後も開いて停止したままです。同じ装備中セットを再選択すると、通常の武器タブと同じく武器・盾を外します。

攻撃・抜き差し中に開いた場合は、その動作も止まります。そこで選択した武器は閉じた後、動作が安定してから適用します。5秒待っても実行できない場合は見送り、通知します。
開く前から他の処理が時間停止していた場合、その停止状態を勝手に解除しません。
設定・写真参照は `Data/SKSE/Plugins/OutfitGallery/WeaponLauncher.json` に保存します。時間停止や適用待ちをセーブへ保存する処理はありません。

## 最初に確認したいこと

- 安全な場所で、開くと時間が止まり、閉じると元へ戻ること。カメラや衣装は切り替わらないこと。
- 武器2～3組を登録し、切替・同じ写真の再選択解除ができること。盾・弓でも確認。
- 「武器選択後に閉じる」のオン／オフ、マウスとパッドそれぞれの閉じる操作。
- 位置・サイズ・登録写真・表示設定・起動キーがゲーム再起動後も残ること。
- 戦闘中にも停止できること。攻撃中に開いた場合は、閉じてから選択武器へ変わること。
- 通常ギャラリー、登録キー、自動着替え、パッドの普段の操作が従来どおり動くこと。

既存の武器適用・生成・個体識別・保護・失敗時復元処理を使います。武器を追加生成する条件も既存処理に従います。
今回のZIPはDLLのみ差し替える試作用で、既存INIやランチャー設定JSONを同梱しません。公開2.3.1の配布物はそのまま保管しています。

---
# Outfit Gallery 2.3.1

## Changes in 2.3.1

- Fix weapon/shield set switching from the Weapons tab during combat, including unequipping by selecting the same equipped set again.
- Fix linked weapon changes and restoration of original weapons during combat when manually selecting a full outfit in the normal gallery. Restoration follows the existing setting.
- Drag photos onto the Trash button or Trash tab in the organizer to move them to Trash. Multiple selection is supported. Save and close commits the changes; Cancel discards them. This does not permanently delete photos.

Weapon changes can be skipped during attacks, stagger or drawing/sheathing. Select again once equipment is stable. Combat restrictions for weapon registration and random try-on are unchanged.


A photo-based Skyrim Special Edition SKSE plugin for outfits, armor appearances, weapon sets, organization, random try-on and conditional automatic outfits.

## Requirements

Windows x64, the SKSE version matching your executable, Address Library, and SKSE Menu Framework 3 with its dependencies. Japanese requires a suitable framework font. Disable the framework's Blur Background option for a clear preview. SmoothCam, True Directional Movement and FSMP are optional. VR is not supported.

Accepted targets: Steam 1.5.97 / 1.6.353 / 1.6.640 / 1.6.1130 / 1.6.1170 / 1.7.104; GOG 1.6.1179. The new features were mainly verified in gameplay on 1.6.1170. Acceptance does not mean these changes were tested on every runtime or modlist; GOG remains untested. See [VALIDATION.md](VALIDATION.md).

## Install or update

Exit Skyrim and install the runtime ZIP with your mod manager. It includes `SKSE/Plugins/OutfitGallery.dll` and a default INI. No ESP or Papyrus scripts are required. Give this DLL priority over older/trial copies and the standalone 1.7.104 Transmog Fix. Preserve your customized INI.

Keep generated data under `Data/SKSE/Plugins/OutfitGallery/`: captures, presets, Library.json and settings. With MO2, check the existing mod folder, Overwrite and output mods. No new game or re-registration of existing outfits is required. Register/update an improved item if you want to save a smithing value that was not previously recorded.

Back up paired `.ess` and `.skse` saves together. To downgrade, restore matching pre-update presets, library, settings and saves as well as the older DLL. Older versions may not understand new weapon-smithing or category data.

## Basic controls

F8 opens/closes Gallery. The default controller alternative is holding Back/View for about 0.8 seconds. Inside Gallery, F9 registers an outfit, F10 headgear and F11 accessories. Change bindings in Options; Hotkeys.json overrides INI bindings.

Click a photo to apply it; right-click for equipment management, names and categories. Controller A applies, R3 opens a photo menu and B goes back. Drag in the character view to adjust position/angle, use the wheel for distance, and left-double-click to pause/resume for photography.

## Outfits, transmog and followers

Normal outfits change actual equipment. Transmog changes visible armor while preserving actual equipment and its stats, for the player and targeted followers. Keep transmog when changing equipment defaults OFF. Enable it to retain the visual look during normal changes; Restore actual appearance clears it.

Models must support the actor's race and sex. Shield slot39 and zero-biped-slot visual overrides are unsupported. Weapon sets change actual equipment; they do not provide weapon transmog.

When follower targeting is enabled, aim at a currently following humanoid before opening Gallery; look away to target yourself. The Target followers count refers to maintained outfits, not all nearby NPCs. Fixed outfit maintenance and conditional automatic outfits are separate options, both OFF for a new follower. Conditional automatic outfits support up to two registered followers. Other follower managers may compete with maintenance.

## Weapon sets

Weapon sets are player-only. Equip the desired right/left weapons and shield, open the Weapons tab, and choose Register weapon set. Sets can also record ammunition, but ammunition must already be owned and is not generated.

Selecting a weapon photo changes weapons/shield without changing clothing. Selecting the same equipped set again in the normal Weapons tab unequips it after individual/configuration matching. A different individual of the same base weapon still switches to the registered individual.

When owning duplicates, equip the desired individual before registration. Ambiguous identity stops selection instead of guessing by name or quality; explicitly equip and re-register the desired item.

### Assign to outfits

Choose Registered weapons in an outfit's context/equipment menu, or open Assign to outfits from the Weapons tab.

- Left: outfits. Right: weapon sets. Select a weapon then an outfit, or drag the weapon photo onto an outfit.
- The X on an outfit's weapon badge removes only the link, preserving the weapon set and inventory.
- This editor does not equip items. Links save immediately; Back does not undo them.
- Normal/Portrait buttons sit at each pane's upper right. Each pane has independent Photos/columns and display modes. Columns range 2–8 and default to 5. These settings are separate from the main gallery.
- Older layouts inherit their previous main-gallery appearances once, then save both modes independently.
- Both lists use the main gallery's underlying order: new photos outside saved ordering appear first, while saved manual positions are preserved. Explicit candidate/registered-first preferences still take priority when enabled.
- A lower-left sword badge marks outfits with linked weapons. Its black background matches the variation-count badge's size and opacity, with a larger white sword for visibility.
- Registered weapons first and Show preset names control browsing.
- Find outfits raises outfits containing armor from the selected weapon's original plugin. Large packs may include unrelated series; this is a candidate sort, not automatic matching.
- Auto sort by selected weapon defaults OFF. Enabling it searches the current selection; selecting another weapon refreshes candidates. The manual Find outfits button remains available, including for an explicit refresh.
- Turning auto OFF clears candidate priority. Reset search order also disables auto mode. Saved photo order and assignments remain unchanged; the preference is saved with display settings.

### Return to original weapons

Return to original weapons for outfits without linked weapons defaults ON. For example: original bow → linked sword outfit → unlinked outfit → original bow. Consecutive linked outfits retain the first baseline.

If current hands differ from the last applied configuration, manual changes take priority. Missing originals are not generated for restoration. This applies only to player manual normal full-outfit changes, not headgear, accessories, partial changes, transmog or automatic outfits.

## Smithing, enchantments and generated items

Owned equipment retains its real properties. Identifiable registered weapons keep their smithing, enchantments and remaining charge. Switching does not overwrite them with saved values.

Missing-item generation uses the existing Add missing base items and reproduction settings:

| Set | Properties reproduced on newly generated items |
|---|---|
| Armor/clothing/jewelry | Supported saved smithing and custom enchantments |
| Weapons/shields in weapon sets | Saved smithing only |
| Ammunition | Not generated; owned ammunition only |

Armor custom-enchantment reproduction supports validated constant-effect/self-target recipes, up to 32 effects. Per-effect conditions and temporary enchantments are unsupported. Original equipment/effect provider mods remain required.

Custom weapon enchantments, remaining charge, poison and arbitrary instance data are not reproduced. Built-in enchantments remain base-item properties. Saved smithing applies only to newly generated items; an owned unimproved item is not upgraded to match a saved recipe.

Cleanup only removes individually tracked gallery-generated items, never all inventory items sharing a base type. Names, charge or poison alone do not protect generated weapons/shields. Favorites, additional smithing after generation and added custom enchantments are protected, alongside existing quest/worn/identity safeguards. Smithing already reproduced at generation is the baseline, not an additional improvement. Generated shields may remain immediately after weapon switching and be reclaimed at outfit-change cleanup opportunities.

Missing equipment is shown in equipment management. Other entries remain editable when a provider mod is absent, while saved references are retained for its return.

## Organize and random try-on

The organizer supports multiple selection, photo ordering, categories, trash and variation groups. Click a tab to browse; drop photos to register membership. Right-click tabs to create/edit categories. Drag custom tabs within their outfit/accessory/weapon type groups; built-in tabs remain fixed. Save and close commits organizer changes; Cancel discards them.

Users can create weapon categories. The main Weapons tab has independent Normal/Portrait and column settings, defaulting to Normal/four columns for new settings. The organizer can also prioritize outfits with linked weapons.

Random try-on can mix colors/numbers independently per part using Mix colors. This is independent of filling empty slots and resets OFF when the game restarts. Equipment with weapons restricts Draw and try on to that candidate pool; Include weapons is a separate setting. Wear set equips a displayed trial without saving a gallery entry.

## Automatic outfits and bathing

Assign outfits to location, combat, sleeping, swimming and other conditions. Apply linked weapon sets defaults OFF. When enabled, an unlinked automatic outfit keeps current weapons. Combat-base weapons apply once per combat; weapon-specific combat outfits do not repeatedly overwrite hands. Transmog and bathing/sleeping/swimming/work conditions preserve current weapons.

Cold region and Cold exposure use `ccQDRSSE001-SurvivalMode.esl` data without requiring Survival Mode to be ON. Assign either slot. Cold region uses region classification; Cold exposure also considers night, rain and snow.

Bathing in Skyrim - Renewed integration pauses ordinary automatic outfits/transmog during bathing and restores them afterwards. The verified bathing-mod version is 2.7.11. The Bathing appearance slot can show nudity, swimwear or towels, while actual undressing/dressing remains controlled by the bathing mod. Recovery delay ranges 0–5 seconds, default 1.5 seconds.

## Hair and appearance integrations

Includes fixes for duplicated tails on combined skirt/tail pieces and transmog hair visibility. Other appearance mods may compete for the same actor; unrecognized unsafe hook combinations disable transmog with a reason rather than forcing the hook.

The additional native-hair physics bridge is limited to player characters on Skyrim 1.6.1170 with the measured FSMP 4.1.1 AE AVX binary. Other CPU variants/versions are not covered. It activates only after binary/code checks and does not rewrite global FSMP configuration.

Optional recommendation: [Hair Colour Sync NG](https://www.nexusmods.com/skyrimspecialedition/mods/156414). If wigs do not match native hair color, it can help with compatible hair-tint materials. Check its page for the appropriate game-version file and requirements; do not combine it with the original Hair Colour Sync. This release does not add built-in hair-color synchronization.

## Diagnostics and license

Leave Record detailed diagnostic log OFF for normal use. When enabled, it records equipment, cleanup and phase timing to OutfitGallery.log; it resets OFF on restart. This release caches link metadata, reduces normal diagnostic work, and coalesces redundant clothing/shield model refreshes. It does not promise a large speedup for every outfit or claim measured superiority over other mods.

An older external report of generated-item retention on 2.2.4 remains a separate unresolved investigation; this release does not claim to fix it.

GPL-3.0. The matching source ZIP, LICENSE, THIRD_PARTY.md and LICENSES are provided. Third-party mod DLLs, outfits, fonts and game assets are not bundled.
