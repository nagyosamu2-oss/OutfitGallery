# Outfit Gallery 2.4.0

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

## Requirements

Windows x64, the SKSE version matching your executable, Address Library, and SKSE Menu Framework 3 with its dependencies. Japanese requires a suitable framework font. Disable the framework's Blur Background option for a clear preview. SmoothCam, True Directional Movement and FSMP are optional. VR is not supported.

Accepted targets: Steam 1.5.97 / 1.6.353 / 1.6.640 / 1.6.1130 / 1.6.1170 / 1.7.104; GOG 1.6.1179. The new features were mainly verified in gameplay on 1.6.1170. Acceptance does not mean these changes were tested on every runtime or modlist; GOG remains untested. See [VALIDATION.md](VALIDATION.md).

## Install or update

Existing 2.3.x photos, outfits and weapon sets are retained. When updating from 2.3.2 or earlier, back up WeaponLauncher.json: launcher pages migrate it to a newer schema that older versions do not read. Restore pre-update settings when downgrading. Existing bindings without subkeys remain readable.


Exit Skyrim and install the runtime ZIP with your mod manager. It includes `SKSE/Plugins/OutfitGallery.dll` and a default INI. No ESP or Papyrus scripts are required. Give this DLL priority over older/trial copies and the standalone 1.7.104 Transmog Fix. Preserve your customized INI.

Keep generated data under `Data/SKSE/Plugins/OutfitGallery/`: captures, presets, Library.json and settings. With MO2, check the existing mod folder, Overwrite and output mods. No new game or re-registration of existing outfits is required. Register/update an improved item if you want to save a smithing value that was not previously recorded.

Back up paired `.ess` and `.skse` saves together. To downgrade, restore matching pre-update presets, library, settings and saves as well as the older DLL. Older versions may not understand new weapon-smithing or category data.

## Basic controls

F8 opens/closes Gallery. The default controller alternative is holding Back/View for about 0.8 seconds. Inside Gallery, F9 registers an outfit, F10 headgear and F11 accessories. Change bindings in Options; Hotkeys.json overrides INI bindings.

Click a photo to apply it; right-click for equipment management, names and categories. Controller A applies, R3 opens a photo menu and B goes back. While an outfit group is expanded, the first B collapses it; release and press again to close Gallery. Drag in the character view to adjust position/angle, use the wheel for distance, and left-double-click to pause/resume for photography.

## Outfit editor

Start from the current combination and combine plugin candidates or saved full outfits, headgear and accessories. Editing uses a temporary appearance. Wear this outfit confirms actual equipment in normal mode; Apply this appearance confirms transmog. Capture/register saves the current combination without finishing the edit. Cancel restores the opening state. Reset to opening outfit and Undo/Redo are available.

Sort candidates by default, body part, slot or name. Selection history records confirmed choices newest first and excludes currently worn parts when the panel opens. Current-equipment/history rows stay fixed until the panel closes. Unchecking on the right removes a part directly; repeating a choice on the left compares against the opening combination. Conflicting selections and locks can prevent restoring an opening part.

Hover preview defaults OFF. When enabled, pause on a mouse/gamepad candidate for about 0.3 seconds to try it temporarily; click/A confirms. Moving outside the left menu restores the confirmed appearance. Moving to the character/live preview keeps the temporary appearance for camera controls.

Right-click a worn equipment row, or press Left within the equipment list, to toggle a lock against same-slot replacement. Explicitly unchecking it on the right is allowed. Locks last only for the edit session.

Left click confirms; right-click goes back from photo selection. Headgear/accessory photo pickers close after about 0.3 seconds outside the upper/lower bounds of the left area, while right-side preview controls remain usable.

| Gamepad | During outfit editing |
|---|---|
| A / B | Confirm / back or cancel |
| Left within the equipment list | Toggle lock on a worn part |
| L/R | Upper controls / photo tabs |
| L2/R2 | Headgear / accessory photos |
| R3 | Toggle hover preview |
| Start | Cycle default, body-part, slot and name sorting |
| Short View/Back tap | Photo thumbnail size, shared with Gallery; existing key bindings take priority |

Pause on a candidate to inspect its world model. Favorite plugins helps find sources; Include wigs and its [...] settings control which slots are included by Same outfit set.

The footer [?] explains these controls. Worn headgear/accessory photos use a blue frame; yellow takes priority under the cursor.

## Outfits, transmog and followers

Normal outfits change actual equipment. Transmog changes visible armor while preserving actual equipment and its stats, for the player and targeted followers. Keep transmog when changing equipment defaults OFF. Enable it to retain the visual look during normal changes; Restore actual appearance clears it.

Models must support the actor's race and sex. Shield slot39 and zero-biped-slot visual overrides are unsupported. Weapon sets change actual equipment; they do not provide weapon transmog.

When follower targeting is enabled, aim at a currently following humanoid before opening Gallery; look away to target yourself. The Target followers count refers to maintained outfits, not all nearby NPCs. Fixed outfit maintenance and conditional automatic outfits are separate options, both OFF for a new follower. Conditional automatic outfits support up to two registered followers. Other follower managers may compete with maintenance.

## Weapon Launcher and ammunition top-up

To register specific ammunition, equip the desired bow/crossbow and arrows/bolts together, then choose Register weapon set. Top-up uses that registered type. Main Gallery and Launcher top-up settings are independent: enable the one for the screen you use.

Open Launcher from the Weapons tab. Click a left-hand photo or drag it into the preview to register it. Drag placed photos to reorder them; right-click or drag back to the left list to remove only the launcher registration. Original presets/photos remain. The catalog has its own column setting and the options section can be collapsed.

Activation keys are initially unbound. Assign an unused keyboard/gamepad input. Gamepad hold duration is configurable; input passes through until the hold completes. The launcher cannot guarantee suppression of another mod using the same long-press binding.

Game time pauses while open; closing releases the pause owned by the launcher. Click a photo or press gamepad A to select. B or a mouse click outside the frame closes it. Close after selecting a weapon is configurable. A selection made during an attack or draw/sheath transition waits for a stable state after closing, with a bounded timeout.

The launcher-specific missing-equipment option defaults ON and is independent of the gallery. Weapon/spell, registered-ammo and shout/power names appear in popups with mouse and gamepad; popups can be disabled. Adjust and save the runtime window position/size in the settings preview.

Replenish ammunition to 20 (normal) and Replenish ammunition to 20 (launcher) default OFF and are saved independently, including independence from weapon/shield generation. Only registered ammunition matching the registered right-hand bow/crossbow is topped up. Seven carried means thirteen added; twenty or more is unchanged. Added ammo is a consumable and is not reclaimed. Toggling off an already equipped set does not top up. The normal option applies to manual weapon sets and manually selected full outfits with linked weapons, not automatic outfits or random try-on.

Launcher settings are saved in WeaponLauncher.json. Preserve generated settings files when updating.

## Pages and subkeys

The main section remains Capture keys. Click current-key buttons to change bindings; primary keys and optional subkeys are shown separately, with detailed help under [?]. Existing Shift/Ctrl/Alt modifiers load unchanged and need no rebinding. Gallery retains its required primary keyboard activation key.

The [?] beside the concise launcher overview opens detailed instructions. Weapon-category tabs below it filter only the left catalog, using clicks or LB/RB (L/R). The page buttons above and placed photos on the right remain independent.

Choose pages beside Back in Launcher settings; Add page creates one. Right-click a page to rename/delete it. Register photos per page and use the in-game heading arrows or LB/RB to cycle. Page changes do not equip; the last page is saved. Limits: 16 pages, 128 photos each. The editor uses the main Gallery background opacity; the preview/runtime launcher retains its independent opacity.

Hold the subkey first, then press the action key. The Gallery activation button can also be another action's prefix. Using a combination suppresses the standalone hold for that press. Primary and subkey labels are displayed separately.

## Same-base dual wield

An exact registered pair is reused when available. If identities are missing and missing-equipment generation is enabled, create two new one-handed weapons, including swords/daggers, even if other copies are owned. Existing possessions are not guessed as replacements. Each hand follows its own saved smithing value and the reproduction option. Generated copies have separate verified identities and are reclaimed individually. Generation OFF retains strict owned-instance selection. Legacy or malformed registrations can still require re-registration. Custom weapon enchantments remain unsupported.

A failed generation proof blocks further additions for that weapon. A verified partial creation may remain; the mod does not guess what to delete or repeatedly generate replacements.

## Spell and shout/power sets

Weapon sets are player-only. Equip the desired weapons, shield and hand spells before registration. Register weapon set records hand spells but excludes the selected shout/power. Register weapons + shout includes that voice selection explicitly; empty hands permit a voice-only set. Unregistered voice selection stays unchanged.

Selection equips learned magic only; it never teaches spells, unlocks shout words, casts or changes cooldowns. Unavailable/unlearned hand spells and voice abilities are skipped while usable parts apply. One notice lists skipped names; if nothing is usable, current equipment is retained. Existing weapon/shield generation and strict identity checks remain in force.

Unequip spells outside the weapon set defaults ON and is shared by normal manual weapon selection and the launcher. Two spells to a right-hand-only weapon clears the unspecified left-hand spell. OFF preserves unspecified hand spells. It does not forget/dispel magic or clear voice abilities. Voice-only sets preserve hands.

Temporary summoned weapons cannot be registered. Equip the original bound-weapon spell and register it before casting. Selecting the set equips that spell; casting remains manual. Switching from a held bound weapon to another weapon set is supported. Temporary summoned equipment is excluded from switch rollback and is never regenerated or recast. Recoverable try-on retains its strict original-equipment checks.

## Weapon sets

Weapon sets are player-only. Equip the desired right/left weapons and shield, open the Weapons tab, and choose Register weapon set. Sets can also record ammunition. By default ammunition must be owned; independent optional settings can top up registered ammo to 20 carried.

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

Repeating a linked normal full-outfit selection to remove it also uses this existing original-weapon return setting.

Return to original weapons for outfits without linked weapons defaults ON. For example: original bow → linked sword outfit → unlinked outfit → original bow. Consecutive linked outfits retain the first baseline.

If current hands differ from the last applied configuration, manual changes take priority. Missing originals are not generated for restoration. This applies only to player manual normal full-outfit changes, not headgear, accessories, partial changes, transmog or automatic outfits.

## Smithing, enchantments and generated items

Owned equipment retains its real properties. Identifiable registered weapons keep their smithing, enchantments and remaining charge. Switching does not overwrite them with saved values.

Missing-item generation uses the existing Add missing base items and reproduction settings:

| Set | Properties reproduced on newly generated items |
|---|---|
| Armor/clothing/jewelry | Supported saved smithing and custom enchantments |
| Weapons/shields in weapon sets | Saved smithing only |
| Ammunition | Optional registered-ammo top-up to 20 carried; OFF by default, not reclaimed |

Armor custom-enchantment reproduction supports validated constant-effect/self-target recipes, up to 32 effects. Per-effect conditions and temporary enchantments are unsupported. Original equipment/effect provider mods remain required.

Custom weapon enchantments, remaining charge, poison and arbitrary instance data are not reproduced. Built-in enchantments remain base-item properties. Saved smithing applies only to newly generated items; an owned unimproved item is not upgraded to match a saved recipe.

Cleanup only removes individually tracked gallery-generated items, never all inventory items sharing a base type. Names, charge or poison alone do not protect generated weapons/shields. Favorites, additional smithing after generation and added custom enchantments are protected, alongside existing quest/worn/identity safeguards. Smithing already reproduced at generation is the baseline, not an additional improvement. Generated shields may remain immediately after weapon switching and be reclaimed at outfit-change cleanup opportunities.

Missing equipment is shown in equipment management. Other entries remain editable when a provider mod is absent, while saved references are retained for its return.

## Organize and random try-on

The organizer supports multiple selection, photo ordering, categories, trash and variation groups. Click a tab to browse; drop photos to register membership. Right-click tabs to create/edit categories. Drag custom tabs within their outfit/accessory/weapon type groups; built-in tabs remain fixed. Save and close commits organizer changes; Cancel discards them.

Users can create weapon categories. The main Weapons tab has independent Normal/Portrait and column settings, defaulting to Normal/four columns for new settings. The organizer can also prioritize outfits with linked weapons.

Random try-on can mix colors/numbers independently per part using Mix colors. This is independent of filling empty slots. Fill empty slots, Mix colors, Randomize head equipment and Include weapons are saved across restarts. Randomize head equipment defaults OFF; ON draws separate headgear together with a 50% inclusion chance, preserving body-integrated parts. Equipment with weapons restricts Draw and try on to that candidate pool; Include weapons is a separate setting. Wear set equips a displayed trial without saving a gallery entry.

## Automatic random outfits from tabs

In automatic-outfit assignment, open a normal tab and drag its first dice card, Random / tab name, to a condition. Selecting it and choosing Assign selected also works with mouse/gamepad. Fixed and random assignments can coexist.

Draws occur only when existing automation accepts a condition transition, from that tab's eligible normal full outfits, independent of the search field. Multiple candidates avoid the last automatic outfit; no candidates preserve equipment. All uses all eligible full outfits. Trash, weapon-only and partial presets are excluded; bathing-only undressed presets are candidates only for the bathing slot.

Random assignments apply clothing only, never their linked weapon set, in normal and transmog modes. Current held weapons/spells and voice selection are preserved. Existing fixed-assignment weapon options, manual priority, delays and follower isolation are retained. Assignments persist; tab membership changes affect the next draw. Draw history is session-only.

## Automatic outfits and bathing

Assign outfits to location, combat, sleeping, swimming and other conditions. Apply linked weapon sets defaults OFF. When enabled, an unlinked automatic outfit keeps current weapons. Combat-base weapons apply once per combat; weapon-specific combat outfits do not repeatedly overwrite hands. Transmog and bathing/sleeping/swimming/work conditions preserve current weapons.

Cold region and Cold exposure use `ccQDRSSE001-SurvivalMode.esl` data without requiring Survival Mode to be ON. Assign either slot. Cold region uses region classification; Cold exposure also considers night, rain and snow.

Bathing in Skyrim - Renewed integration pauses ordinary automatic outfits/transmog during bathing and restores them afterwards. The verified bathing-mod version is 2.7.11. The Bathing appearance slot can show nudity, swimwear or towels, while actual undressing/dressing remains controlled by the bathing mod. Recovery delay ranges 0–5 seconds, default 1.5 seconds.

## Hair and appearance integrations

Includes fixes for duplicated tails on combined skirt/tail pieces and transmog hair visibility. Other appearance mods may compete for the same actor; unrecognized unsafe hook combinations disable transmog with a reason rather than forcing the hook.

The additional native-hair physics bridge is extended in this release to player characters on Skyrim 1.5.97 and 1.6.1170 with the exact measured FSMP 4.1.1 AVX binary (1.5.97 gameplay unverified). Other CPU variants/versions are not covered. It activates only after binary/code checks and does not rewrite global FSMP configuration.

Optional recommendation: [Hair Colour Sync NG](https://www.nexusmods.com/skyrimspecialedition/mods/156414). If wigs do not match native hair color, it can help with compatible hair-tint materials. Check its page for the appropriate game-version file and requirements; do not combine it with the original Hair Colour Sync. This release does not add built-in hair-color synchronization.

## Optional magic icons and Japanese font coverage

For icons, install and enable [SVG and PNG Icon Injector](https://www.nexusmods.com/skyrimspecialedition/mods/196710) separately. Standard 1.0.6 SVGs were checked for all ten supported markers. Matching SVGs under Data/Interface/PNGIconInjector/base/ take priority over PNGs. Neither artwork nor that mod's DLL/settings is bundled. All other features remain usable without it or when artwork is missing.

Left hand appears at lower left; right hand at lower right; voice above the right badge. Fire is red, frost cyan and shock yellow, shared by Gallery, organizer and Launcher. This is direct standard-asset lookup, not PNGII/I4 custom-rule matching. Images are cached; restart after installing/changing assets. Earlier local SkyUI PNG exports under OutfitGallery/Icons are no longer used.

If Japanese characters such as 罠 display as ?, the framework's glyph range may omit them even when the selected font contains them. Consider EnableChinese=true in [Fonts] of your existing SKSE/Plugins/SKSEMenuFramework.ini and restart. It expands Han coverage without changing UI language, requires a suitable font and may increase font memory usage. No replacement SMF settings file is included.

## Diagnostics and license

Leave Record detailed diagnostic log OFF for normal use. When enabled, it records equipment, cleanup and phase timing to OutfitGallery.log; it resets OFF on restart. This release caches link metadata, reduces normal diagnostic work, and coalesces redundant clothing/shield model refreshes. It does not promise a large speedup for every outfit or claim measured superiority over other mods.

An older external report of generated-item retention on 2.2.4 remains a separate unresolved investigation; this release does not claim to fix it.

GPL-3.0. The matching source ZIP, LICENSE, THIRD_PARTY.md and LICENSES are provided. Third-party mod DLLs, outfits, fonts and game assets are not bundled.
