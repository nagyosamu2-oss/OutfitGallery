# Outfit Gallery 2.3.1-organizer-trash-test1

DLL識別2.3.1.6。確認済みの戦闘中武器タブ・衣装連動武器変更/復帰の修正を含みます。
追加: 整理画面で写真を上部のごみ箱ボタン、またはごみ箱タブへドラッグすると、
選択中の表示写真をごみ箱へ移動します。「保存して終了」で確定、キャンセルで取り消し。
完全削除ではなく、従来のごみ箱への移動です。ゲーム内追加機能確認はこれからです。

確認事項:
1. 写真1枚を上部のごみ箱ボタンへドラッグして移動できること。
2. 複数選択した写真をごみ箱タブへドロップし、選択分が移動すること。
3. ごみ箱に乗せただけでは移動せず、放した時だけ移動すること。
4. キャンセルで取り消せること。保存後はごみ箱から復元できること。
5. カテゴリへの登録、写真の並べ替え、タブの並べ替えが従来どおり動くこと。

ドラッグ元は従来どおり表示中の選択写真です。非表示の選択写真は対象外。
ごみ箱内ではドロップによる再削除や自動復元はしません。
装備・写真ファイルを直接消す処理は追加していません。

---
# Outfit Gallery 2.3.1-combat-test2

DLL識別番号: 2.3.1.5。combat-test1の武器タブ修正を引き継ぎ、通常画面で
全身衣装を手動選択した時の関連武器変更・元の武器への復帰も戦闘中に対応。
ゲーム内確認はこれからです。

確認手順:
1. 自分の弓・矢を装備 → 戦闘開始 → 武器付き衣装A → 武器付き衣装B → 武器なし衣装。
   最後に最初の弓へ戻ること。衣装に伴う武器復帰設定はオンにしてください。
2. その途中で自分で別の武器へ持ち替えた場合、古い弓へ勝手に戻さないこと。
3. 盾付き衣装への切替、元の武器が素手だった場合、戦闘外での同じ操作。
4. 武器タブの戦闘中切替・同じセット再選択の解除も従来どおり動くこと。

攻撃・怯み・抜き差し中などは操作が見送られます。安定してから再選択してください。
画面を閉じた後の実装備と、撮影画面内のモデル表示は分けて確認してください。
元の武器は所持している同じ個体へ戻します。失った元武器を再生成しません。
武器登録・お任せ試着の戦闘制限、自動着替え、重ね着等は今回変更していません。
モデル更新・個体識別・生成品保護の既存処理も維持しています。
公開版・旧テスト版は保存済み。異常時は旧DLLとこの版で保存する前のセーブへ戻してください。

---
# Outfit Gallery 2.3.1-combat-test1

公開版2.3.0-r3を基に、武器タブでの手動持ち替えに残っていた戦闘外制限を修正したテスト版です。
DLL識別番号: 2.3.1.4。まだゲーム内では未確認です。

- 戦闘中も武器セット写真から武器・盾を装備でき、同じセットの再選択で外せます。
- 攻撃中・抜き差し中・怯みなどの不安定な状態では、その操作を見送ります。落ち着いてから再選択してください。
- 元からの戦闘中ギャラリー利用設定に従います。
- 既存の個体識別、生成・保護ルール、モデル更新の戦闘中ガードは維持しています。

確認事項:
1. 戦闘中、攻撃していない時に剣→弓→剣と写真から切り替え、画面を閉じて実際の装備を確認。
2. 同じ写真の再選択で武器・盾が外れること。
3. 未所持の登録品の生成、盾付きセット、戦闘外での切替を確認。
4. 攻撃中などに操作が見送られた場合、攻撃終了後の再選択で切り替わること。

撮影画面内の表示と、画面を閉じた後の実装備は分けて確認してください。
異常時は公開版DLLに戻し、この版で保存する前のセーブとログで確認してください。

---
# Outfit Gallery 2.3.0 (r3)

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
