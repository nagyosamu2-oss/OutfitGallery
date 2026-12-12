# Outfit Gallery 2.6.6

2.6.6 improves the English studio backdrop row layout. See [RELEASE-NOTES.md](RELEASE-NOTES.md).

## Changes since 2.6.4

Sheathed Motion Matching Locomotion compatibility, photo-based pose presets and persistent combined scene presets. See [RELEASE-NOTES.md](RELEASE-NOTES.md) for controls and supported pose types.

## Changes since 2.6.3

Stone-wall backdrop with cobblestone flooring, custom studio colours and independent coloured backdrop lighting with six named presets. Optional Cinematic DoF preview focus integration is preserved. See [RELEASE-NOTES.md](RELEASE-NOTES.md).

## Changes since 2.6.2

Optional Cinematic DoF 1.0.16 preview focus integration. See RELEASE-NOTES.md.


## Changes since 2.6.1

Eight photo effects, motion presets and a reset button. See RELEASE-NOTES.md.

## Changes since 2.6.0

See [RELEASE-NOTES.md](RELEASE-NOTES.md) for the 2.6.1 backdrop, lighting-panel and editor-preference update.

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

## Requirements

Windows x64, the SKSE version matching your executable, Address Library, and SKSE Menu Framework 3 with its dependencies. Japanese requires a suitable framework font. Disable the framework's Blur Background option for a clear preview. SmoothCam, True Directional Movement and FSMP are optional. VR is not supported.

Accepted targets: Steam 1.5.97 / 1.6.353 / 1.6.640 / 1.6.1130 / 1.6.1170 / 1.7.104; GOG 1.6.1179. The new features were mainly verified in gameplay on 1.6.1170. Acceptance does not mean these changes were tested on every runtime or modlist; GOG remains untested. See [VALIDATION.md](VALIDATION.md).

## Install or update

Existing photos, outfits and weapon sets are retained. When updating from 2.3.2 or earlier, back up WeaponLauncher.json: launcher pages migrate it to a newer schema that older versions do not read. Restore pre-update settings when downgrading. Existing bindings without subkeys remain readable.


Exit Skyrim and install the runtime ZIP with your mod manager. It includes `SKSE/Plugins/OutfitGallery.dll`, a default INI, and original backdrop meshes/textures. Update the entire ZIP. No ESP or Papyrus scripts are required. Give this DLL priority over older/trial copies and the standalone 1.7.104 Transmog Fix. Preserve your customized INI.

Keep generated data under `Data/SKSE/Plugins/OutfitGallery/`: captures, presets, Library.json and settings. With MO2, check the existing mod folder, Overwrite and output mods. No new game or re-registration of existing outfits is required. Register/update an improved item if you want to save a smithing value that was not previously recorded.

Back up paired `.ess` and `.skse` saves together. To downgrade, restore matching pre-update presets, library, settings and saves as well as the older DLL. Older versions may not understand new weapon-smithing or category data.

## Basic controls

F8 opens/closes Gallery. The default controller alternative is holding Back/View for about 0.8 seconds. Inside Gallery, F9 registers an outfit, F10 headgear and F11 accessories. Change bindings in Options; Hotkeys.json overrides INI bindings.

Click a photo to apply it; right-click for equipment management, names and categories. Controller A applies, R3 opens a photo menu and B goes back. While an outfit group is expanded, the first B collapses it; release and press again to close Gallery. Drag in the character view to adjust position/angle, use the wheel for distance, and left-double-click to pause/resume for photography.

## Photo lighting

Click the bulb button after camera presets 1–7 to open the lighting panel. The master switch is Lighting enabled; Main light and Face light retain independent selections. To use only a face light, turn Main light OFF and Face light ON. Turning the master OFF preserves those choices. Opening the panel turns the master ON.

The main light has eight directions, strength 0–3, four colour presets and a custom colour. Its direction is anchored to the camera when first lit. Use the fine-position pad for horizontal/vertical motion and the wheel for depth, or the sliders (each axis ±1 m).

Face-light settings remain visible while selected. Drag their window by its title bar. Colour, strength, range (0.50–2.00 m) and height (−0.50 to +0.50 m) are separate from the main light. Defaults: white, 0.35 strength, 1.20 m range, +0.15 m height. The lighting controls use the mouse.

Closing the panel returns to the outfit list and keeps lighting for changing outfits and taking photos. Closing Gallery or loading a save switches lighting off. Lighting settings are not stored in outfit presets. Screenshot Lighting Assistant is optional; if both tools are lit, their light is additive.

## Photo effects

Open the bulb panel, expand Studio backdrop and click Photo effects at the right of the colour row (wraps on narrow windows). Enable photo effects to choose one of eight effects. The background itself can stay OFF. The non-modal dark window can be moved/resized and leaves controls outside it usable. Its X closes only the controls; uncheck Enable photo effects or close Gallery to stop particles.

Particle size defaults to 1.30x. Common sliders control density, size, spread, opacity and brightness. Motion presets set height, speed, flow, floatiness, sway, randomness, lifetime and orbit; manual motion edits select Custom. Gentle snow has its own downward drift. Reset effect settings preserves type/ON-OFF and restores common sliders plus the selected motion preset; Custom returns to Gentle drift.

New Gallery sessions start OFF, while numerical adjustments remain during the current game process and reset after restarting Skyrim. No effect settings are written to outfit files or saves. After changing type/orbit/lifetime, let new particles appear before capture; resume a paused scene if prompted. Saved photos include the effect. Gallery exit, target/scene invalidation and load cleanup remove owned particles. The standalone Screenshot Lighting Assistant is optional and not required; Gallery-specific assets and notices are included.

## Studio backdrop

Open the bulb panel and enable Show backdrop. Choose Grey, Black, White, Pink, Stone wall or Custom. The custom swatch opens a colour picker/RGB controls. Stone wall uses a game-provided Whiterun wall and an original plane referencing the game's cobblestone texture. Show backdrop floor toggles the floor; size, distance, horizontal position and floor height adjust placement. All surfaces are visual-only, without collision. Close Gallery or change target/scene to remove them. Unsaved values persist during the game process; new Gallery sessions start OFF. Nine numbered scene presets save background and light values/colour across restarts and enable their stored components when recalled.

### Backdrop light

Enable Backdrop light to the right of Face light. Its movable window controls strength (0–6), spread, horizontal position and height, with White/Warm/Blue/Custom colours. Custom starts from the current colour. Preset 1 lights from below (2.30 strength, 2.70m spread, 0.50m height); Preset 2 lights the centre (2.40, 1.80m, 1.20m). Preset slots save colour and all light sliders; recalling one enables the light. Right-click a slot to save or rename; left-click to recall. Reset restores the light's defaults while preserving ON/OFF and the background configuration.

Backdrop and light are independent; the light works on existing scenery with Show backdrop OFF, without loading a background model. Placement still uses the backdrop distance/horizontal/floor-height frame, so toggling the backdrop does not move the light. Closing the light window stops only that light. Closing the main lighting panel hides the controls while keeping the effect active. Gallery exit/load/scene changes remove owned lights and geometry. Broad or nearby lighting can also reach the subject and surroundings.


The lighting panel has a header X and compact layout. Saving while it is open briefly displays the saved photo for about 2.5 seconds.

## Outfit editor

Edit the player or selected current humanoid follower. Preview changes only that target. Wear this outfit confirms actual equipment in normal mode; Apply this appearance confirms transmog. Registering a photo saves the current combination. Cancel/closing restores the opening state.

Switch **Model images** to browse equipment thumbnails or a text list. This ON/OFF preference is saved across game restarts. New/unset preferences use six model columns and two name lines; existing saved values are retained. Adjust columns (3–8), model size and name lines in [...]. Photo and model-image sizes are separate. Orange borders/names and a checkmark show worn equipment; the bottom-right lock icon shows a locked part. Cached images are retained during editing within memory limits; initial rendering and distant jumps may still need time.

Enable **Equipment name search** to search within the current scope; enable All plugins to search across plugins. Commas separate alternative terms. Search does not change equipment. Same outfit sources excludes known unrelated 3BBB SMP helper candidates; equipped parts remain accessible.

The current-equipment panel provides literal ON/OFF and selection history. Explicitly removing an opening item keeps it out of automatic comparison fallback until reset or explicit re-enabling; Undo/Redo also follows that removal. Repeating another candidate compares against the opening outfit for parts that were not explicitly removed. Session locks prevent conflicting replacements, while explicit OFF remains available.

| Gamepad | During outfit editing |
|---|---|
| A / B | Enter/confirm; back/cancel. B closes the equipment panel and clears its checkbox |
| Hold A for 0.6 seconds | Equip and toggle lock; already worn parts toggle lock only |
| L1 | Move to upper controls; use directions between controls |
| R1 | Toggle current-equipment panel; close back to the opening row/control |
| L1/R1 in photo selection | Change photo tabs |
| L2/R2 | Headgear/accessory photo selection |
| R3 / Start | Hover-preview toggle / equipment sort order |
| Short View/Back tap | Model-image columns or photo size, separately; existing bindings take priority |

Hover preview defaults OFF. Pause on a candidate to preview temporarily; click/A confirms. The footer [?] includes the controls. Favorite plugins supports direct directional navigation without an extra list-frame entry.

## Outfits, transmog and followers

Normal outfits change actual equipment. Transmog changes visible armor while preserving actual equipment and its stats, for the player and targeted followers. Keep transmog when changing equipment defaults OFF. Enable it to retain the visual look during normal changes; Restore actual appearance clears it.

Models must support the actor's race and sex. Shield slot39 and zero-biped-slot visual overrides are unsupported. Weapon sets change actual equipment; they do not provide weapon transmog.

When follower targeting is enabled, aim at a currently following humanoid before opening Gallery; look away to target yourself. The Followers ON/OFF button selects targeting mode; maintained-outfit counts are in its tooltip. Fixed outfit maintenance and conditional automatic outfits are separate options, both OFF for a new follower. Saved assignments support up to 256 followers; conditional automatic outfits may be ON for at most two followers. OFF retains assignments; Delete saved settings removes them. Other follower managers may compete with maintenance.


Follower assignments are stored in FollowerAutoAssignments.json. Saved OFF profiles for stable placed followers can be recovered in a new save without recruitment/loading; ON profiles wait until the follower is loaded and accompanying you; existing settings in the loaded save take priority. Spawned/dynamic followers remain save-specific. The file is generated at runtime and is not included in the update. Removing a registration also removes its shared assignment.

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

The additional native-hair physics bridge is extended for player characters on Skyrim 1.5.97 and 1.6.1170 with the exact measured FSMP 4.1.1 AVX binary (1.5.97 gameplay unverified). Other CPU variants/versions are not covered. It activates only after binary/code checks and does not rewrite global FSMP configuration.

Optional recommendation: [Hair Colour Sync NG](https://www.nexusmods.com/skyrimspecialedition/mods/156414). If wigs do not match native hair color, it can help with compatible hair-tint materials. Check its page for the appropriate game-version file and requirements; do not combine it with the original Hair Colour Sync. This release does not add built-in hair-color synchronization.

## Optional magic icons and Japanese font coverage

For icons, install and enable [SVG and PNG Icon Injector](https://www.nexusmods.com/skyrimspecialedition/mods/196710) separately. Standard 1.0.6 SVGs were checked for all ten supported markers. Matching SVGs under Data/Interface/PNGIconInjector/base/ take priority over PNGs. Neither artwork nor that mod's DLL/settings is bundled. All other features remain usable without it or when artwork is missing.

Left hand appears at lower left; right hand at lower right; voice above the right badge. Fire is red, frost cyan and shock yellow, shared by Gallery, organizer and Launcher. This is direct standard-asset lookup, not PNGII/I4 custom-rule matching. Images are cached; restart after installing/changing assets. Earlier local SkyUI PNG exports under OutfitGallery/Icons are no longer used.

If Japanese characters such as 罠 display as ?, the framework's glyph range may omit them even when the selected font contains them. Consider EnableChinese=true in [Fonts] of your existing SKSE/Plugins/SKSEMenuFramework.ini and restart. It expands Han coverage without changing UI language, requires a suitable font and may increase font memory usage. No replacement SMF settings file is included.

## Diagnostics and license

Leave Record detailed diagnostic log OFF for normal use. When enabled, it records equipment, cleanup and phase timing to OutfitGallery.log; it resets OFF on restart. This release caches link metadata, reduces normal diagnostic work, and coalesces redundant clothing/shield model refreshes. It does not promise a large speedup for every outfit or claim measured superiority over other mods.

An older external report of generated-item retention on 2.2.4 remains a separate unresolved investigation; this release does not claim to fix it.

GPL-3.0. The matching source ZIP, LICENSE, THIRD_PARTY.md and LICENSES are provided. Third-party mod DLLs, outfits, fonts and game assets are not bundled.


## Camera compatibility

**Improved Alternate Conversation Camera:** With its SmoothCam compatibility mode enabled, Gallery may stop opening after a conversation (error 4). Disable **SmoothCam compatibility mode in IACC’s MCM**, then **restart Skyrim**. Turning it off after the issue occurs may not release the camera until restarting. Both IACC and SmoothCam can remain installed.

**FreeFlyCam:** In some setups, FreeFlyCam camera input can conflict with Gallery and cause shaking or prevent mouse interaction. Temporarily disable FreeFlyCam and restart Skyrim to compare. This was confirmed in one reported setup; it does not establish a conflict with every camera mod. Gallery’s F8 screen is an ImGui window, with no dedicated native Skyrim menu name for a `bOutfitGallery` whitelist entry.

## Detailed diagnostic logs

Enable **Record detailed diagnostic log** in Gallery’s Options or **SKSE Menu Framework → Outfit Gallery → Photo presets**. Reproduce the issue, then preserve the full **OutfitGallery.log** and **skse64.log** from the same run before restarting; include SmoothCam.log when installed. The Show log location button is beside the option. Logging samples camera/input state; it does not automatically fix or identify every conflict. Individual typed text is not recorded.
