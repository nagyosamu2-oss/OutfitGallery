# World-model preview prototype — 2026-12-01

This seventh trial enables an experimental hover preview. Native engine integration has
not been run in Skyrim. See TEST-world-model-test7.md for limits and test scope.

Pinned CommonLibSSE-NG 10.1.0 supplies Inventory3DManager Begin3D, LoadInventoryItem,
Render and End3D and runtime-aware loaded-model accessors. It also supplies the
inventory-scene frustum and node bounds used by the independently authored crop.

Primary implementation references consulted:
- https://github.com/skypia0147-dev/grid-inventory/blob/main/plugin/src/ui/ItemPreview.cpp
  Describes a save/clear/render/capture/restore pipeline and async teardown issues.
- https://github.com/skypia0147-dev/grid-inventory/blob/main/plugin/src/game/Inv3D.h
- https://github.com/cyfewlp/SosGui/blob/main/src/gui/OutfitEditPanel.cpp
  Shows inventory-model projection into a preview region.

The new module uses project-authored code with the existing pinned API, not raw
RVA hooks, extra shaders, downloaded models, copied meshes or third-party binaries.
Grid Inventory credits Modex (patchulidev) for its earlier Item3DPreview pipeline:
https://github.com/patchulidev/ModExplorerMenu . No additional upstream implementation
files are bundled in this source or runtime archive.

Test6 user confirmation: automatic interface visibility works with compatibility
OFF. Test7 retains that path and the compact viewport. Its new optimization is
not yet verified in Skyrim and no real-time performance result is claimed.

The native 1.6.1170 loader examined in the earlier read-only audit has an existing
model-cache branch: it selects an existing model object, clears its cull flag and
reorders the chosen entry. Test7 uses that public loader unchanged, never patches
its model array or node flags. It retains an owned scene while the editor is open,
tracks at most four input forms, waits for asynchronous work, and performs a
stable complete teardown only at capacity or when editing/ownership ends.

Catalog confirmation inspects at most eight metadata records and schedules one
warm model after an 80ms quiet interval. Foreground hover requests win. Warming
never evicts a full cache. Ordinary requests use a 12ms debounce; tracked cache
hits skip it. A successful native render update plus complete shape/task state
replaces the previous artificial three-tick publication wait. Destruction still
requires stable completion. Foreign scene/model entries are not adopted.

The full-frame diagnostic readback is retained until a successful model image is
seen, then skipped for subsequent selections during the editor session. Regular
GPU capture remains live for rotation. The original resource/scene ownership and
no-inventory-mutation constraints remain.

The right-panel list now snapshots selected rows when the hover panel opens,
keeps locally unchecked rows for restoring during that opening, and clears them
when the panel hides. It no longer uses the editor-wide wearingSeen history as a
visible list. Internal item indices/history remain stable for Undo/Redo.

Scene requests/cleanup run through the existing game-thread Tick; D3D work runs
in the native IMenu PostDisplay callback. No additional hook was installed.
Inventory-scene ownership and shader-mod compatibility still require runtime tests.


Test7 user confirmation: preview is fast and current-equipment list refreshes.
Test8 changes UI only: center the compact viewport vertically, reserve the
scrollbar gutter, and hide status text and the empty viewport before image readiness.
Native rendering, cache, warm-up and equipment logic are unchanged.
Test8 layout has not yet been checked in Skyrim.


Test9 leaves model preview rendering unchanged. Capture commands preserve the editor
transaction and serialize accepted visual clothes, with head/accessory filtering.
Normal-mode commit applies and verifies actual clothes before removing the trial;
failure attempts restoration of the captured original actual clothing. Weapons,
shields and slotless functional equipment remain out of this editor's equip scope.
Appearance-mode commit retains the old appearance-only behavior. During editor
swaps, owned real-node hiding is retained until the normal maintenance reconciles
it; maintenance is also run after staging. No new hook or binary patch. Runtime
photo capture, equip/rollback and flicker reduction remain unverified in Skyrim.


Test9 user confirmation: editor capture, equipment commit and reduced flicker all
work. Test10 changes feedback display only: after successful PNG and preset writes,
load the saved PNG into one privately owned SRV; show for three seconds with a
300ms fade over the right live-preview area. Release on expiry, new capture,
close or session change. The foreground draw list adds no input window or focus.
No additional capture/files, hooks, equip operation or model-preview change.
Feedback loading errors do not roll back or misreport a saved registration.
New photo feedback display has not yet been checked in Skyrim.


Test10 user confirmation: photo feedback displays correctly. Test11 restricts it
to captures requested within the clothing editor, ends on editor exit, and moves
it into a compact area near the upper-right of the left editor pane. Duration
is 2500ms including the existing 300ms fade. The gallery thumbnail layout supplies
card aspect and UV crop for the selected normal/portrait mode and column count.
File/registration contents and the native model preview are unchanged.
New feedback placement and editor-only behavior remain unverified in Skyrim.


Body-slot pause test1 leaves world-model and photo-preview code unchanged.
A default-OFF StudioSettings flag adds EmptyBody to the existing transient
appearance pause mask; bathing and body reasons are reconciled together.
The pinned CommonLibSSE-NG Actor.cpp GetWornArmor implementation reads inventory
IsWorn entries and armor slot coverage, not the styled biped. Loaded registered
actors are checked in the existing 200ms maintenance pass. Trial looks bypass
this reason; committed appearance returns to ordinary pause rules.
Automatic/fixed/crafting outfit work yields while actual body slot32 is empty.
Manual equipment remains available; no body predicate is added inside the
craft transaction mutation callback, which would abort its own unequip/equip.
Runtime behavior and compatibility with specific stripping mods are unverified.


FSMP SE test1 does not change world-model rendering or equipment logic.
The installed FSMP4.1.1 AVX SHA256 exactly matches the previously measured binary.
Fresh PDB lookup confirms Skeleton owner0, Head18, headNode40 and head.isActiveF1,
and the updateAttachedState(const NiNode*,bool) signature. HairVisitor reads the
actual worn entries and tests mask0x802 (31/41); its caller writes head.isActive.
The patch still validates the exact PE/code identity and retains original gates.
Only the game whitelist adds1.5.97.0 beside1.6.1170.0. New diagnostic changes are
logged only when player head/predicate/deactivation state changes. The previous
claim that this local setup necessarily used a different SE binary is corrected.
Runtime symptom resolution on1.5.97 remains unverified.
