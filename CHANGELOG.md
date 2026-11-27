# Changelog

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
