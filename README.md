# Outfit Gallery 2.3.2

## Changes in 2.3.2

- Added a photo-based Weapon Launcher for registered weapon sets. Game time pauses while it is open, including during combat.
- Choose Launcher from the Weapons tab to add and arrange photos. Right-click a placed photo, or drag it back to the left list, to remove its launcher registration.
- Independent settings cover keyboard/gamepad activation, gamepad hold duration, close after selection, Normal/Portrait layout, columns, background opacity, window position/size and weapon-name popups.
- Added a launcher-specific option for adding missing weapons and shields, independent of the normal gallery setting.
- Added separate ammunition top-up options for the normal gallery and launcher. Both default OFF. Registered arrows/bolts are topped up to 20 carried, adding only the deficit. Added ammunition stays in inventory and is not reclaimed.
- Start / Menu now cycles through weapon tabs in display order.
- Moved the main missing-equipment and ammunition settings directly below Capture keys and improved help text and Japanese localization.
- Fixed generated weapon identity failures caused by reuse of reserved IDs. Detailed identity diagnostics now follow the detailed logging setting.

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

## Weapon Launcher and ammunition top-up

Open Launcher from the Weapons tab. Click a left-hand photo or drag it into the preview to register it. Drag placed photos to reorder them; right-click or drag back to the left list to remove only the launcher registration. Original presets/photos remain. The catalog has its own column setting and the options section can be collapsed.

Activation keys are initially unbound. Assign an unused keyboard/gamepad input. Gamepad hold duration is configurable; input passes through until the hold completes. The launcher cannot guarantee suppression of another mod using the same long-press binding.

Game time pauses while open; closing releases the pause owned by the launcher. Click a photo or press gamepad A to select. B or a mouse click outside the frame closes it. Close after selecting a weapon is configurable. A selection made during an attack or draw/sheath transition waits for a stable state after closing, with a bounded timeout.

The launcher-specific missing-equipment option defaults ON and is independent of the gallery. Weapon-name popups work with mouse and gamepad and can be disabled. Adjust and save the runtime window position/size in the settings preview.

Replenish ammunition to 20 (normal) and Replenish ammunition to 20 (launcher) default OFF and are saved independently, including independence from weapon/shield generation. Only registered ammunition matching the registered right-hand bow/crossbow is topped up. Seven carried means thirteen added; twenty or more is unchanged. Added ammo is a consumable and is not reclaimed. Toggling off an already equipped set does not top up. The normal option applies to manual weapon sets and manually selected full outfits with linked weapons, not automatic outfits or random try-on.

Launcher settings are saved in WeaponLauncher.json. Preserve generated settings files when updating.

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
